#include "MemoryPool.hpp"

#include <cstdlib>
#include <iostream>
#include <algorithm>

namespace mempool {
    MemoryPool::MemoryPool(std::size_t chunkSize, std::size_t initialChunkCount, std::size_t alignment)
        : chunkSize_(std::max(chunkSize, sizeof(FreeNode))),
          alignment_(alignment),
          totalChunks_(0),
          freeListHead_(nullptr),
          allocatedCount_(0)
    {
        if(alignment_ < alignof(void*)) {
            alignment_ = alignof(void*);
        }
        expandPool(initialChunkCount);
    }

    MemoryPool::~MemoryPool() {}

    void MemoryPool::expandPool(std::size_t new_chunks) {
        std::size_t block_size = new_chunks * chunkSize_;

        void* mem = nullptr;

        #if defined(_MSC_VER)
            mem = _aligned_malloc(block_size, alignment_);
            if(!mem) throw std::bad_alloc();
        #else
            if(posix_memalign(&mem, alignment_, block_size) != 0) {
                throw std::bad_alloc();
            }
        #endif
        
        blocks_.emplace_back(static_cast<uint8_t*>(mem));

        initializeFreeList(mem, new_chunks);
        totalChunks_ += new_chunks;
    }

    void MemoryPool::initializeFreeList(void* start, std::size_t count) {
        FreeNode* current = static_cast<FreeNode*>(start);

        freeListHead_ = current;
        for(std::size_t i{}; i < count-1; ++i) {
            current->next = reinterpret_cast<FreeNode*>(reinterpret_cast<uint8_t*>(current) + chunkSize_);
            current = current->next;
        }

        current->next = nullptr;
    }

    void* MemoryPool::allocate() {
        std::lock_guard<std::mutex> lock(mutex_);

        if(!freeListHead_) {
            expandPool(totalChunks_);
        }

        void* chunk = freeListHead_;
        freeListHead_ = freeListHead_->next;
        ++allocatedCount_;

        return chunk;
    }

    void MemoryPool::deallocate(void* ptr) {
        if(!ptr) return;

        std::lock_guard<std::mutex> lock(mutex_);
        FreeNode*  node = static_cast<FreeNode*>(ptr);
        node->next = freeListHead_;
        freeListHead_ = node;

        --allocatedCount_;
    }
};