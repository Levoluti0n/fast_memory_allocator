#include "ArenaAllocator.hpp"
#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <cstring>
#include <atomic>

using namespace mema;

// ---------- Basic allocation tests ----------

TEST(ArenaAllocatorTest, BasicAllocation) {
    ArenaAllocator arena(1024, 8, false);
    EXPECT_EQ(arena.used(), 0u);
    EXPECT_EQ(arena.block_count(), 1u);

    void* p1 = arena.allocate(16);
    EXPECT_NE(p1, nullptr);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(p1) % 8, 0u);

    EXPECT_GE(arena.used(), 16u);
    EXPECT_EQ(arena.block_count(), 1u);

    void* p2 = arena.allocate(32);
    EXPECT_NE(p2, nullptr);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(p2) % 8, 0u);
    EXPECT_GT(arena.used(), 16u);
}

// ---------- Alignment tests ----------

TEST(ArenaAllocatorTest, AlignedAllocation) {
    ArenaAllocator arena(1024, 8, false);
    for (size_t align = 8; align <= 256; align *= 2) {
        void* p = arena.allocate_aligned(64, align);
        EXPECT_NE(p, nullptr);
        EXPECT_EQ(reinterpret_cast<uintptr_t>(p) % align, 0u) << "Failed alignment " << align;
    }
}

TEST(ArenaAllocatorTest, InvalidAlignmentThrows) {
    ArenaAllocator arena;
    EXPECT_THROW(arena.allocate_aligned(10, 3), std::invalid_argument); // not power of two
}

// ---------- Mark / release tests ----------

TEST(ArenaAllocatorTest, MarkRelease) {
    ArenaAllocator arena(256, 8, false);

    auto m1 = arena.mark();
    void* p1 = arena.allocate(64);
    auto m2 = arena.mark();
    void* p2 = arena.allocate(64);

    EXPECT_GT(arena.used(), 0u);

    arena.release(m2);
    EXPECT_LT(arena.used(), 256u); // Freed p2's space

    arena.release(m1);
    EXPECT_EQ(arena.used(), 0u); // Freed p1 and p2
}

// ---------- Reset tests ----------

TEST(ArenaAllocatorTest, ResetKeepsFirstBlock) {
    ArenaAllocator arena(256, 8, false);
    arena.allocate(128);
    arena.allocate(256); // force new block
    EXPECT_GT(arena.block_count(), 1u);

    arena.reset();
    EXPECT_EQ(arena.block_count(), 1u); // Keeps only first block
    EXPECT_EQ(arena.used(), 0u);
}

// ---------- Automatic growth ----------

TEST(ArenaAllocatorTest, AutoBlockGrowth) {
    ArenaAllocator arena(128, 8, false);
    size_t initialBlocks = arena.block_count();

    // Fill current block
    arena.allocate(128);
    // Trigger new block
    arena.allocate(200);

    EXPECT_GT(arena.block_count(), initialBlocks);
    EXPECT_GE(arena.capacity(), 128u + 200u);
}

// ---------- ZeroOnAllocate ----------

TEST(ArenaAllocatorTest, ZeroOnAllocate) {
    ArenaAllocator arena(256, 8, false);
    arena.setZeroOnAllocate(true);
    uint8_t* p = static_cast<uint8_t*>(arena.allocate(64));
    bool allZero = true;
    for (size_t i = 0; i < 64; ++i) {
        if (p[i] != 0) { allZero = false; break; }
    }
    EXPECT_TRUE(allZero);
}

// ---------- Stats ----------

TEST(ArenaAllocatorTest, StatsCheck) {
    ArenaAllocator arena(256, 8, false);
    EXPECT_EQ(arena.used(), 0u);
    EXPECT_EQ(arena.capacity(), 256u);

    arena.allocate(32);
    EXPECT_GE(arena.used(), 32u);
    EXPECT_EQ(arena.block_count(), 1u);

    arena.allocate(512); // triggers growth
    EXPECT_GT(arena.capacity(), 256u);
    EXPECT_GE(arena.block_count(), 2u);
}

// ---------- Thread safety test ----------

TEST(ArenaAllocatorTest, ThreadSafeAllocations) {
    ArenaAllocator arena(1024, 8, true);
    std::atomic<size_t> allocCount{0};

    auto task = [&]() {
        for (int i = 0; i < 100; ++i) {
            void* p = arena.allocate(64);
            ASSERT_NE(p, nullptr);
            allocCount.fetch_add(1, std::memory_order_relaxed);
        }
    };

    std::thread t1(task);
    std::thread t2(task);
    t1.join();
    t2.join();

    EXPECT_EQ(allocCount, 200u);
    EXPECT_GE(arena.used(), 200u * 64u);
}

