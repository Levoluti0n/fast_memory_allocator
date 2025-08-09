add_library(fast_memory_allocator
    MemoryPool.cpp
    # ArenaAllocator.cpp
    # CustomAllocator.cpp
)

target_include_directories(fast_memory_allocator
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)