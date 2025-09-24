# netsockettest

A simple C TCP server that listens on a specified port, prints received messages with a timestamp and sender IP/port, and terminates if it receives the message `EXIT`.

## Features
- Listens on a TCP port (default: 8888, or specify as command-line argument)
- Prints incoming data to stdout with timestamp and sender's IP/port
- Terminates gracefully if the message `EXIT` (case-insensitive) is received
- Shows full socket information for each connection

## Build Instructions

### Using CMake (Recommended)
```sh
cmake -S . -B build
cmake --build build
```

### Using Makefile
```sh
make
```

## Run
```sh
./build/server [port]
# or if built with make
./server [port]
```
If no port is given, defaults to 8888.

## Example Output
```
Listening on port 8888...
[2025-09-24 12:34:56] Received from 192.168.1.10:54321: Hello, world!
[2025-09-24 12:35:01] Received from 192.168.1.10:54321: EXIT
Termination command received. Exiting.
```

## Container Build
A `Containerfile` is provided. To build and run in a container:
```sh
podman build -t netsockettest .
# or
docker build -t netsockettest .

podman run -p 8888:8888 netsockettest
# or
docker run -p 8888:8888 netsockettest
```

## VS Code Integration
- `.vscode/tasks.json` and `.vscode/launch.json` are provided for build/run/debug.

---
This project is for demonstration and educational purposes.
