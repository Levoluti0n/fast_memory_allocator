cmake_minimum_required(VERSION 3.15)

project(fast_memory_allocator
    VERSION 1.0
    DESCRIPTION "A fast memory allocator library"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include_directories(${PROJECT_SOURCE_DIR}/include)

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)

add_subdirectory(examples)
