add_executable(example_usage example_usage.cpp)

target_link_libraries(example_usage PRIVATE fast_memory_allocator)

target_include_directories(example_usage
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)
