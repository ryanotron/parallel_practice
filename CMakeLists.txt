cmake_minimum_required(VERSION 3.12)
project(parallel_practice)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_CXX_FLAGS_DEBUG "-g")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

include_directories(
    include
)

add_executable(demo
    src/demo.cpp
    src/threadpool.cpp
    src/latch.cpp
)

target_link_libraries(demo
    pthread
)