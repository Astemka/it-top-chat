import socket

HOST, PORT = "127.0.0.1", 49500

PAYLOADS = [
    b"",
    b"no_itop_here",
    b"ITTOP|1|MSG|1205",
    b"ITTOP|1|MSG|1205|Ivan|no newline",
]

s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
for p in PAYLOADS:
    s.sendto(p, (HOST, PORT))
s.close()

for p in PAYLOADS:
    try:
        with socket.create_connection((HOST, PORT), timeout=1) as c:
            c.sendall(p)
    except OSError:
        pass

print("fuzz sent")
