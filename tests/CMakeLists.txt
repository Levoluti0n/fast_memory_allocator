find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

add_executable(all_tests
    main.cpp
    test_MemoryPool.cpp
    test_ArenaAllocator.cpp
)

target_link_libraries(all_tests PRIVATE fast_memory_allocator ${GTEST_LIBRARIES} pthread)

add_test(NAME all_tests COMMAND all_tests)