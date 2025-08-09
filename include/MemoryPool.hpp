#pragma once

#include <new>
#include <mutex>
#include <vector>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace mempool {
    class MemoryPool {
        public:
            MemoryPool(std::size_t chunkSize, std::size_t initialChunkCount, std::size_t alignment = alignof(std::max_align_t));
            ~MemoryPool();

            MemoryPool(const MemoryPool&) = delete;
            MemoryPool& operator=(const MemoryPool&) = delete;

            void* allocate();
            void deallocate(void* ptr);

            std::size_t getChunkSize() const noexcept { return chunkSize_; }
            std::size_t getTotalChunks() const noexcept { return totalChunks_; }
            std::size_t getAllocatedCount() const noexcept { return allocatedCount_.load(); }

        private:
            struct FreeNode {
                FreeNode* next;
            };

            struct AlignedDeleter {
                void operator()(uint8_t* p) const {
                    #if defined(_MSC_VER)
                            _aligned_free(p);
                    #else
                            free(p);
                    #endif
                }
            };


            void initializeFreeList(void* start, std::size_t count);
            void expandPool(std::size_t new_chunks);

            std::size_t chunkSize_;
            std::size_t alignment_;
            std::size_t totalChunks_;

            std::vector<std::unique_ptr<uint8_t, AlignedDeleter>> blocks_;
            FreeNode* freeListHead_;

            std::mutex mutex_;
            std::atomic<std::size_t> allocatedCount_;
            
    };    
};