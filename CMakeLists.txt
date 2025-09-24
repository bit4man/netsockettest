cmake_minimum_required(VERSION 3.10)
project(netsockettest C)

set(CMAKE_C_STANDARD 99)

add_executable(server src/server.c)
