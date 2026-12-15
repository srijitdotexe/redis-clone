
cmake_minimum_required(VERSION 3.20)

project(RedisClone LANGUAGES CXX)

find_package(Threads REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(redis-server
    src/main.cpp
    src/resp_parser.cpp
    src/storage.cpp
)

target_include_directories(redis-server PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(redis-server PRIVATE Threads::Threads)

target_compile_options(redis-server PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
