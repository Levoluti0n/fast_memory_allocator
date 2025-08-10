#include "ArenaAllocator.hpp"

#include <new>
#include <cstdlib>
#include <cstring>
#include <algorithm>

#if defined(_MSC_VER)
    #include <malloc.h>
#endif

namespace mema {
        ArenaAllocator::ArenaAllocator(std::size_t defaultBlockSize, 
                    std::size_t alignment, bool threadSafe) 
            : defaultBlockSize_(std::max<std::size_t>(64, defaultBlockSize)),
              alignment_(std::max<std::size_t>(alignment, alignof(void*))),
              threadSafe_(threadSafe),
              totalUsed_(0),
              zeroOnAlloc_(false) 
        {
            Block b;
            b.size = defaultBlockSize_;
            b.data = allocate_block(b.size, alignment_);
            b.offset = 0;
            blocks_.push_back(b);
        }
        
        ArenaAllocator::~ArenaAllocator() {
            for(auto &b : blocks_) {
                free_block(b.data);
                b.data = nullptr;
            }
            blocks_.clear();
        }

        uint8_t* ArenaAllocator::allocate_block(std::size_t size, std::size_t alignment) {
            if(!size) return nullptr;
            
            #if defined(_MSC_VER)
                void* p = _aligned_malloc(size, alignment);
                if(!p) throw std::bad_alloc();
                return static_cast<uint8_t*>(p);
            #else
                void* p = nullptr;
                if(alignment < alignof(void*)) alignment = alignof(void*);
                if(posix_memalign(&p, alignment, size) != 0) {
                    throw std::bad_alloc();
                }
                return static_cast<uint8_t*>(p);
            #endif
        }

        void ArenaAllocator::free_block(uint8_t* ptr) {
            if(!ptr) return;
            #if defined(_MSC_VER)
                _aligned_free(ptr);
            #else
                free(ptr);
            #endif
        }

        std::size_t ArenaAllocator::align_up(std::size_t value, std::size_t alignement) {
            assert(alignement && (alignement & (alignement-1)) == 0);
            return (value + alignement - 1) & ~(alignement - 1);
        }

        void ArenaAllocator::ensure_space(std::size_t size, std::size_t alignment) {
            if (blocks_.empty()) {
                Block b;
                b.size = std::max(defaultBlockSize_, size);
                b.data = allocate_block(b.size, alignment);
                b.offset = 0;
                blocks_.push_back(b);
                return;
            } 
            Block& curr = blocks_.back();
            std::size_t curr_ptr = reinterpret_cast<std::size_t>(curr.data) + curr.offset;
            std::size_t aligned_ptr = align_up(curr_ptr, alignment);
            std::size_t spaceAvailable = curr.size - (aligned_ptr - reinterpret_cast<std::size_t>(curr.data));

            if(spaceAvailable >= size) return;

            std::size_t newBlockSize = std::max(defaultBlockSize_, size + alignment);
            // if(size + alignment > newBlockSize) newBlockSize = size + alignment;
            
            Block nb;
            nb.size = newBlockSize;
            nb.data = allocate_block(nb.size, alignment_);
            nb.offset = 0;
            blocks_.push_back(nb);
        }

        void* ArenaAllocator::allocate_in_current_block(std::size_t size, std::size_t alignment) {
            Block &curr = blocks_.back();
            std::size_t base_ptr = reinterpret_cast<std::size_t>(curr.data);
            std::size_t curr_ptr = base_ptr + curr.offset;
            std::size_t aligned_ptr = align_up(curr_ptr, alignment);
            std::size_t padding = aligned_ptr - curr_ptr;
            std::size_t required = padding + size;

            if(curr.offset + required > curr.size) return nullptr;

            void* result = reinterpret_cast<void*>(aligned_ptr);
            curr.offset += required;
            totalUsed_.fetch_add(required, std::memory_order_relaxed);

            if(zeroOnAlloc_) {
                std::memset(result, 0, size);
            }
            return result;
        }
        
        void* ArenaAllocator::allocate(std::size_t size) {
            if(!size) return nullptr;
            
            if(threadSafe_) {
                std::lock_guard<std::mutex> lock(mutex_);
                ensure_space(size, alignment_);
                void* p = allocate_in_current_block(size, alignment_);
                if(!p) throw std::bad_alloc();
                return p;
            } else {
                ensure_space(size, alignment_);
                void* p = allocate_in_current_block(size, alignment_);
                if(!p) throw std::bad_alloc();
                return p;
            }
        }

        void* ArenaAllocator::allocate_aligned(std::size_t size, std::size_t alignment) {
            if(!size) return nullptr;
            
            if((alignment & (alignment - 1)) != 0) throw std::invalid_argument("alignment must be power of two");

            if(threadSafe_) {
                std::lock_guard<std::mutex> lock(mutex_);
                ensure_space(size, alignment);
                void* p = allocate_in_current_block(size, alignment);
                if(!p) throw std::bad_alloc();
                return p;
            } else {
                ensure_space(size, alignment);
                void* p = allocate_in_current_block(size, alignment);
                if(!p) throw std::bad_alloc();
                return p;
            }
        }

        ArenaAllocator::Mark ArenaAllocator::mark() const {
            if(threadSafe_) {
                std::lock_guard<std::mutex> lock(mutex_);
                const Block& curr = blocks_.back();
                return { blocks_.size() - 1, curr.offset };
            }
            const Block& curr = blocks_.back();
            return { blocks_.size() - 1, curr.offset };
        }

        void ArenaAllocator::release(const Mark& mark) {
            if(threadSafe_) {
                std::lock_guard<std::mutex> lock(mutex_);
                while(mark.blockIndex+1 < blocks_.size()) {
                    free_block(blocks_.back().data);
                    blocks_.pop_back();
                }

                if(blocks_.empty()) throw std::runtime_error("invalid mark");
                std::size_t reclaimed = blocks_.back().offset - mark.offset;
                blocks_.back().offset = mark.offset;
                totalUsed_.fetch_sub(reclaimed, std::memory_order_relaxed);
            } else {
                while(mark.blockIndex+1 < blocks_.size()) {
                    free_block(blocks_.back().data);
                    blocks_.pop_back();
                }

                if(blocks_.empty()) throw std::runtime_error("invalid mark");
                std::size_t reclaimed = blocks_.back().offset - mark.offset;
                blocks_.back().offset = mark.offset;
                totalUsed_.fetch_sub(reclaimed, std::memory_order_relaxed);
            }
        }
        
        void ArenaAllocator::reset() {
            if(threadSafe_) {
                std::lock_guard<std::mutex> lock(mutex_);

                for(std::size_t i = 1; i < blocks_.size(); ++i) {
                    free_block(blocks_[i].data);
                }
                if(!blocks_.empty()) {
                    blocks_.resize(1);
                    blocks_[0].offset = 0;
                    totalUsed_.store(0, std::memory_order_relaxed);
                } else {
                    Block b;
                    b.size = defaultBlockSize_;
                    b.data = allocate_block(b.size, alignment_);
                    b.offset = 0;
                    blocks_.push_back(b);
                    totalUsed_.store(0, std::memory_order_relaxed);
                }
            } else {
                for(std::size_t i = 1; i < blocks_.size(); ++i) {
                    free_block(blocks_[i].data);
                }
                if(!blocks_.empty()) {
                    blocks_.resize(1);
                    blocks_[0].offset = 0;
                    totalUsed_.store(0, std::memory_order_relaxed);
                } else {
                    Block b;
                    b.size = defaultBlockSize_;
                    b.data = allocate_block(b.size, alignment_);
                    b.offset = 0;
                    blocks_.push_back(b);
                    totalUsed_.store(0, std::memory_order_relaxed);
                }
            }
        }

        std::size_t ArenaAllocator::used() const noexcept {
            return totalUsed_.load(std::memory_order_relaxed);
        }

        std::size_t ArenaAllocator::capacity() const noexcept {
            std::size_t cap = 0;
            for(const auto& b : blocks_) cap += b.size;
            return cap;
        }

        std::size_t ArenaAllocator::block_count() const noexcept {
            return blocks_.size();
        }
};