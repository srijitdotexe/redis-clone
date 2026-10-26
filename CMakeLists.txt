cmake_minimum_required(VERSION 3.20)

project(RedisClone LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(redis-server src/main.cpp)

target_compile_options(redis-server PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)