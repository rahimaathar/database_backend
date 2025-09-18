cmake_minimum_required(VERSION 3.15)
project(MiniPostgres LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(GTest QUIET)

include_directories(include)

set(LIB_SOURCES
    src/storage/disk_manager.cpp
    src/storage/serializer.cpp
    src/btree/btree.cpp
    src/btree/node.cpp
    src/query/parser.cpp
    src/query/executor.cpp
    src/transaction/wal.cpp
    src/transaction/transaction_manager.cpp
    src/api/simple_http_server.cpp
)

add_library(mini_postgres_lib STATIC ${LIB_SOURCES})
target_link_libraries(mini_postgres_lib Threads::Threads)

add_executable(mini_postgres src/main.cpp)
target_link_libraries(mini_postgres mini_postgres_lib)

target_compile_options(mini_postgres_lib PRIVATE -Wall -Wextra -O2)

add_custom_command(TARGET mini_postgres POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/data
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/logs
)

if(GTest_FOUND)
    enable_testing()
    add_subdirectory(tests)
endif()
