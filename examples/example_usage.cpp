#include <iostream>
#include "MemoryPool.hpp"
#include "ArenaAllocator.hpp"

using namespace mempool;
using namespace mema;
int main() {
    MemoryPool pool(128, 5, 16);

    void* p1 = pool.allocate();
    if (p1 == nullptr) {
        std::cerr << "Failed to allocate memory block 1\n";
        return 1;
    }

    void* p2 = pool.allocate();
    if (p2 == nullptr) {
        std::cerr << "Failed to allocate memory block 2\n";
        return 1;
    }

    std::cout << "Allocated two blocks from MemoryPool\n";

    int* intPtr = static_cast<int*>(p1);
    *intPtr = 42;
    std::cout << "Stored value in first block: " << *intPtr << "\n";

    pool.deallocate(p1);
    pool.deallocate(p2);

    std::cout << "Deallocated blocks\n";

    return 0;
}
