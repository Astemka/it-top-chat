# Архитектура программы «Сетевой чат ITTOP»

Децентрализованный локальный радар и мессенджер (UDP Discovery + TCP P2P).
Стек: C++17, стандартная библиотека (`std::thread`, `std::mutex`, `std::chrono`, `std::atomic`), системные сокеты POSIX/BSD (`<sys/socket.h>`, `<netinet/in.h>`, `<arpa/inet.h>`, `<unistd.h>`).
Сторонние сетевые библиотеки и макросы выравнивания структур не используются.

---

## 1. Инструкция по сборке и запуску

### Поддерживаемые ОС и компилятор
- ОС: Linux (POSIX / BSD Sockets). Код написан на стандартных системных сокетах POSIX, совместимых с Linux и macOS.
- Компилятор: Clang++ (стандарт C++17), система сборки CMake 3.20+ с генератором Ninja.

### Сборка
```bash
cmake -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### Запуск
```bash
./build/ittop_chat <SENDER_ID> <NICKNAME> [BROADCAST_ADDR]
```
Аргументы:
- `SENDER_ID` — персональный идентификатор студента (например, `1205`);
- `NICKNAME` — имя отправителя (запрещён символ `|`);
- `BROADCAST_ADDR` — широковещательный адрес подсети (по умолчанию `255.255.255.255`, для локального теста допускается `127.0.0.1` или `192.168.1.255`).

Пример:
```bash
./build/ittop_chat 1205 Ivan 192.168.1.255
```

### Консольные команды
- `/list` — показать список онлайн-пользователей (`sender_id`, `nickname`, `ip`);
- `/msg <SENDER_ID> <текст>` — открыть TCP-соединение с выбранным пользователем и отправить личное сообщение;
- `/exit` — завершить работу программы (также работает Ctrl+D / EOF).

---

## 2. Описание архитектуры и классов

### `net::UdpSocket` (`include/ittop/net/udp_socket.hpp`, `src/net/udp_socket.cpp`)
RAII-обёртка над UDP-сокетом.
- Поле: `int fd_ = -1;` — дескриптор сокета (`-1` означает «закрыт»).
- Методы:
  - `open()` — создаёт сокет `AF_INET / SOCK_DGRAM / IPPROTO_UDP`;
  - `bind(uint16_t port)` — привязывает к `INADDR_ANY:port`;
  - `set_broadcast(bool)` — включает/выключает `SO_BROADCAST` (разрешение broadcast);
  - `set_reuse_addr(bool)` — включает/выключает `SO_REUSEADDR`;
  - `set_receive_timeout(ms)` — устанавливает `SO_RCVTIMEO` (таймаут приёма);
  - `send_to(data, ip, port)` — отправляет UDP-дейтаграмму через `::sendto`;
  - `recv_from(max_bytes)` — принимает дейтаграмму через `::recvfrom`, извлекает IP отправителя из `sockaddr_in` (через `inet_ntop` / `sockaddr_to_ip`), возвращает `std::optional<RecvResult>` (`RecvResult{data, sender_ip}`); при таймауте возвращает `std::nullopt`;
  - `close()`, `is_open()`; деструктор вызывает `close()`. Копирование запрещено (`= delete`), поддерживается перемещение (`move`).

### `net::TcpClient` (`include/ittop/net/tcp_client.hpp`, `src/net/tcp_client.cpp`)
RAII-обёртка над TCP-сокетом со стороны клиента.
- Поле: `int fd_ = -1;`.
- Методы:
  - `open()` — создаёт `SOCK_STREAM / IPPROTO_TCP`;
  - `connect(ip, port, timeout)` — неблокирующий `::connect` + `select` с таймаутом и проверкой `SO_ERROR`;
  - `send_all(data)` — отправляет все байты в цикле `::send` (учитывает частичную отправку);
  - `recv_line()` — читает байты по одному до `\n`, возвращает `std::optional<std::string>`;
  - `set_receive_timeout(ms)`, `close()`, `is_open()`.
- Приватный конструктор `explicit TcpClient(int fd)` и `friend class TcpServer` используются для передачи принятого дескриптора из `TcpServer::accept()` без ручного закрытия.

### `net::TcpServer` (`include/ittop/net/tcp_server.hpp`, `src/net/tcp_server.cpp`)
RAII-обёртка над слушающим TCP-сокетом.
- Поля: `int fd_ = -1;`, `std::chrono::milliseconds accept_timeout_{500};`.
- Методы:
  - `open()`, `set_reuse_addr(bool)`, `bind(uint16_t)`, `listen(int backlog = 8)`;
  - `set_accept_timeout(ms)` — задаёт таймаут ожидания `accept`;
  - `accept()` — использует `select` с таймаутом; при готовности клиента вызывает `::accept` и возвращает `std::optional<TcpClient>` (RAII-объект), при таймауте — `std::nullopt`;
  - `close()`, `is_open()`.

### `protocol` (`include/ittop/protocol.hpp`, `src/protocol.cpp`)
Работа с текстовым протоколом `ITTOP|1|<TYPE>|<SENDER_ID>|<NICKNAME>|<PAYLOAD>`.
- Константы: `kSignature = "ITTOP"`, `kVersion = "1"`, `kUdpPort = 49500`, `kTcpPort = 49500`, `kDelimiter = '|'`, `kBroadcastInterval = 3s`, `kPeerTimeout = 10s`, `kBroadcastAddress = "255.255.255.255"`.
- `enum class PacketType { HELLO, BYE, MSG, ACK }`.
- `struct Packet { std::string type, sender_id, nickname, payload; }`.
- `type_to_string(PacketType)` — преобразует тип в строку;
- `to_string(const Packet&)` — собирает строку протокола;
- `parse(const std::string&)` — валидирует и разбирает строку, возвращает `std::optional<Packet>`.

### `PeerManager` (`include/ittop/peer_manager.hpp`, `src/peer_manager.cpp`)
Потокобезопасная таблица активных пользователей.
- `struct PeerInfo { sender_id, nickname, ip, last_seen (steady_clock::time_point) }`.
- Поля: `mutable std::mutex mutex_;`, `std::unordered_map<std::string, PeerInfo> peers_;`.
- Методы:
  - `update(const PeerInfo&)` — добавить/обновить запись;
  - `remove(sender_id)` — удалить по `BYE`;
  - `snapshot()` — вернуть копию всех записей (`std::vector<PeerInfo>`);
  - `find(sender_id)` — найти запись (`std::optional<PeerInfo>`);
  - `purge_stale(timeout)` — удалить пиров, у которых `now - last_seen > timeout`.

### Потоки в `ittop::app`
- `UdpBroadcaster` — поток 1: каждые 3 с отправляет broadcast `HELLO` на `broadcast_addr:49500`, при завершении — `BYE`.
- `UdpListener` — поток 2: слушает 49500/UDP, отбрасывает свой `sender_id`, обновляет `PeerManager` по `HELLO`/`BYE`, раз в ~2 с вызывает `purge_stale(10s)`.
- `TcpServerThread` — поток 3: цикл `accept` → `recv_line` → `parse` → проверка `MSG` → вывод в консоль под `console_mutex` → отправка `ACK + "\n"`.
- `ConsoleUI` — поток 4 (выполняется в главном потоке `main`): читает stdin, обрабатывает `/list`, `/msg`, `/exit`.

---

## 3. Приёмы программирования

### 3.1. RAII для сокетов
Все три сетевых класса (`UdpSocket`, `TcpClient`, `TcpServer`) хранят `int fd_ = -1`.
- Захват ресурса — в `open()` (системный вызов `::socket`).
- Освобождение — в деструкторе (`::~...() { close(); }`), который вызывает `::close(fd_)` и сбрасывает `fd_ = -1`.
- Копирование запрещено (`= delete`), чтобы исключить двойное закрытие одного дескриптора.
- Перемещение (`move`) переносит `fd_` в новый объект и обнуляет источник (`other.fd_ = -1`).
- В `main()` нет прямых вызовов `::socket`, `::bind`, `::sendto`, `::recvfrom`, `::close` — всё инкапсулировано в методы классов.

### 3.2. Синхронизация потоков через `std::mutex`
- `PeerManager` защищает `unordered_map` полем `mutable std::mutex mutex_`; каждый метод (`update`, `remove`, `snapshot`, `find`, `purge_stale`) захватывает `std::lock_guard<std::mutex>`, гарантируя освобождение при любом выходе из функции.
- Вывод в консоль из `TcpServerThread` и `ConsoleUI` защищён общим `std::mutex console_mutex`, переданным по ссылке из `main`.
- Флаг завершения `std::atomic<bool> running` читается/пишется из разных потоков без гонок; `stop()` выставляет `running = false`.

### 3.3. Парсинг и валидация входящих строк
В `protocol::parse`:
1. Снимаются завершающие `\n` и `\r`.
2. Проверяется отсутствие внутреннего `\n` (защита TCP-фрейминга).
3. Строка разбивается по `|` на 6 частей (`split`).
4. Проверяется: `parts.size() == 6`, `parts[0] == "ITTOP"`, `parts[1] == "1"`, тип входит в `{HELLO, BYE, MSG, ACK}`.
5. При любом несоответствии возвращается `std::nullopt` — «мусор» безопасно отбрасывается.
Дополнительно в `main.cpp` проверяется отсутствие `|` в `NICKNAME`.

### 3.4. Разблокировка `recvfrom` и `accept` при выходе
- Для UDP-приёма установлен `SO_RCVTIMEO = 200 мс` (`UdpSocket::set_receive_timeout`). При `/exit` `recvfrom` завершается по таймауту, возвращает `std::nullopt`, цикл проверяет `running_.load()` и завершается.
- Для TCP-сервера перед `::accept` вызывается `select` с таймаутом `500 мс` (`TcpServer::set_accept_timeout`). При отсутствии клиентов `select` возвращает `0`, `accept()` возвращает `std::nullopt`, поток проверяет `running`.
- В `UdpBroadcaster` сон разбит на 30 интервалов по 100 мс с проверкой `running_`, поэтому выход происходит ≤ 100 мс.
- В `main` после `ui.run()` выставляется `running = false`, затем `stop()` и `join()` всех потоков — программа завершается менее чем за 1 секунду.

---

## 4. Схема взаимодействия потоков и протоколов

### Жизненный цикл (от UDP-маяка до TCP-сообщения)
1. **Старт:** `main` создаёт `UdpSocket` (bind 49500/UDP), `TcpServer` (bind/listen 49500/TCP), `PeerManager`, `atomic<bool> running`, `mutex console_mutex`. Запускаются `UdpBroadcaster`, `UdpListener`, `TcpServerThread`; главный поток входит в `ConsoleUI::run()`.
2. **Обнаружение (UDP):** `UdpBroadcaster` каждые 3 с вызывает `udp.send_to("ITTOP|1|HELLO|<ID>|<NICK>|", broadcast:49500)`.
3. **Приём HELLO:** на других узлах `UdpListener` получает пакет через `recv_from`, извлекает IP отправителя из `sockaddr_in`, вызывает `parse`, отбрасывает свой `sender_id`, при `HELLO` → `peers.update(...)`, при `BYE` → `peers.remove(...)`. Раз в ~2 с — `purge_stale(10s)`.
4. **Просмотр списка:** `/list` → `ConsoleUI::cmd_list` → `peers.snapshot()` → вывод под `console_mutex`.
5. **Личное сообщение (TCP):** `/msg <ID> <текст>` → `peers.find(ID)` → `TcpClient::connect(ip, 49500, 3000ms)` (SYN → SYN-ACK → ACK) → `send_all("ITTOP|1|MSG|...|" + "\n")`.
6. **Приём MSG:** на узле-получателе `TcpServerThread::accept()` возвращает `TcpClient` (RAII) → `recv_line()` до `\n` → `parse` → если `MSG`, печать `[MSG]` под `console_mutex` → `send_all("ITTOP|1|ACK|<ID>|<NICK>|\n")` → сокет клиента закрывается деструктором `TcpClient`.
7. **Выход:** `/exit` → `ConsoleUI` выставляет `running = false` → `main` вызывает `stop()` и `join()` для всех потоков → сокеты закрываются деструкторами `UdpSocket`/`TcpServer`.

### Диаграмма потоков
```
[main]
 ├─ ConsoleUI::run() ── stdin (/list, /msg, /exit) ──► ConsoleUI ──► PeerManager / TcpClient
 ├─ UdpBroadcaster ──► UdpSocket::send_to (HELLO 3s / BYE)
 ├─ UdpListener ─────► UdpSocket::recv_from ──► parse ──► PeerManager (+ purge_stale)
 └─ TcpServerThread ─► TcpServer::accept ──► TcpClient::recv_line ──► parse ──► cout / send ACK
```
