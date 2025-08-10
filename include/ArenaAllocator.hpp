#pragma once

#include <mutex>
#include <vector>
#include <memory>
#include <atomic>
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <stdexcept>

namespace mema {
    class ArenaAllocator {
        public:
            struct Mark {
                std::size_t blockIndex;
                std::size_t offset;
            };

            ArenaAllocator(std::size_t defaultBlockSize = 1024*1024, std::size_t alignment = alignof(std::max_align_t), bool threadSafe = false);
            ~ArenaAllocator();

            ArenaAllocator(const ArenaAllocator&) = delete;
            ArenaAllocator& operator=(const ArenaAllocator&) = delete;

            void* allocate(std::size_t);
            void* allocate_aligned(std::size_t, std::size_t);

            void reset();
            Mark mark() const;
            void release(const Mark&);

            std::size_t used() const noexcept;
            std::size_t capacity() const noexcept;
            std::size_t block_count() const noexcept;
            
            void setZeroOnAllocate(bool z) noexcept { zeroOnAlloc_ = z; }

        private:
            struct Block {
                uint8_t* data;
                std::size_t size;
                std::size_t offset;
            };

            static void free_block(uint8_t* ptr);
            static std::size_t align_up(std::size_t value, std::size_t alignment);
            static uint8_t* allocate_block(std::size_t size, std::size_t alignment);

            void ensure_space(std::size_t size, std::size_t alignment);
            void* allocate_in_current_block(std::size_t size, std::size_t alignment);
        
        private:
            std::vector<Block> blocks_;
            std::size_t defaultBlockSize_;
            std::size_t alignment_;
            bool threadSafe_;
            mutable std::mutex mutex_;
            std::atomic<std::size_t> totalUsed_;
            bool zeroOnAlloc_;
    };
};