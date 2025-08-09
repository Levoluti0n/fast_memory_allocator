find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

# Test for MemoryPool
add_executable(test_MemoryPool test_MemoryPool.cpp)
target_link_libraries(test_MemoryPool PRIVATE fast_memory_allocator ${GTEST_LIBRARIES} pthread)
add_test(NAME test_MemoryPool COMMAND test_MemoryPool)

# Test for ArenaAllocator
# add_executable(test_ArenaAllocator test_ArenaAllocator.cpp)
# target_link_libraries(test_ArenaAllocator PRIVATE fast_memory_allocator ${GTEST_LIBRARIES} pthread)
# add_test(NAME test_ArenaAllocator COMMAND test_ArenaAllocator)

# Test for CustomAllocator
# add_executable(test_CustomAllocator test_CustomAllocator.cpp)
# target_link_libraries(test_CustomAllocator PRIVATE fast_memory_allocator ${GTEST_LIBRARIES} pthread)
# add_test(NAME test_CustomAllocator COMMAND test_CustomAllocator)
