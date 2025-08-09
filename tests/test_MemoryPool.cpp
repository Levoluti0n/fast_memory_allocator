#include <gtest/gtest.h>
#include "MemoryPool.hpp"

using namespace mempool;

TEST(MemoryPoolTest, AllocateDeallocate) {
    MemoryPool pool(64, 10, 8);

    EXPECT_EQ(pool.getTotalChunks(), 10);
    EXPECT_EQ(pool.getAllocatedCount(), 0);

    void* chunks[10];
    for (int i = 0; i < 10; ++i) {
        chunks[i] = pool.allocate();
        ASSERT_NE(chunks[i], nullptr);
    }

    EXPECT_EQ(pool.getAllocatedCount(), 10);
    EXPECT_EQ(pool.getTotalChunks(), 10);

    void* extra = pool.allocate();
    ASSERT_NE(extra, nullptr);

    EXPECT_EQ(pool.getTotalChunks(), 20) 
        << "Expected MemoryPool to double in capacity upon expansion";

    EXPECT_EQ(pool.getAllocatedCount(), 11);

    pool.deallocate(extra);
    for (int i = 0; i < 10; ++i) {
        pool.deallocate(chunks[i]);
    }
    EXPECT_EQ(pool.getAllocatedCount(), 0);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
