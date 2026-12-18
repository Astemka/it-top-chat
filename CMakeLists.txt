cmake_minimum_required(VERSION 3.20)
project(ittop_chat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(WARNING "Собираете не clang. Для clang: -DCMAKE_CXX_COMPILER=clang++")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
add_executable(ittop_chat ${SOURCES})

target_include_directories(ittop_chat PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_compile_options(ittop_chat PRIVATE
    $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall -Wextra -Wpedantic -Wshadow>
)

find_package(Threads REQUIRED)
target_link_libraries(ittop_chat PRIVATE Threads::Threads)
