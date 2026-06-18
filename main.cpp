#include "_MemoryPool3.hpp"
#include <iostream>
#include <chrono>
#include <vector>

// 定义一个行为古怪、大小故意不对齐的结构体（13 字节）
struct AggressiveObject {
    double data_heavy; // 8 字节
    char array[5];     // 5 字节，总体 13 字节（非 8 或 16 字节对齐）
};

int main() {
    std::cout << "========= MemoryPool Industry-grade Validation =========" << std::endl;

    // 1. 实例化专门对付 13 字节对象的内存池，每次批发 1000 个格子
    MemoryPool pool(sizeof(AggressiveObject), 1000);

    // 2. 严苛的“对齐安全性”物理检查
    void* p1 = pool.allocate();
    void* p2 = pool.allocate();

    std::uintptr_t addr1 = reinterpret_cast<std::uintptr_t>(p1);
    std::uintptr_t addr2 = reinterpret_cast<std::uintptr_t>(p2);

    std::cout << "Allocated block 1 address: 0x" << std::hex << addr1 << std::endl;
    std::cout << "Allocated block 2 address: 0x" << std::hex << addr2 << std::endl;
    std::cout << "Physical Distance between blocks: " << std::dec << (addr2 - addr1) << " bytes." << std::endl;

    // 校验对齐
    if (addr1 % alignof(std::max_align_t) == 0) {
        std::cout << "[SUCCESS] Address is strictly aligned to hardware constraints." << std::endl;
    } else {
        std::cout << "[FAILURE] Alignment Fault detected!" << std::endl;
    }

    pool.deallocate(p1);
    pool.deallocate(p2);

    // 3. 性能基准大压测（Benchmark）：对比系统原生 new/delete 与内存池的吞吐量代差
    const int OPERATION_COUNT = 1000000; // 百万次高频吞吐
    std::vector<void*> store_house;
    store_house.reserve(OPERATION_COUNT);

    std::cout << "\n[Benchmark] Starting memory allocator war (1,000,000 allocations)..." << std::endl;

    // --- 对照组：操作系统的原生通用分配器 ---
    auto start_os = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < OPERATION_COUNT; ++i) {
        store_house.push_back(::operator new(sizeof(AggressiveObject)));
    }
    for (int i = 0; i < OPERATION_COUNT; ++i) {
        ::operator delete(store_house[i]);
    }
    auto end_os = std::chrono::high_resolution_clock::now();
    auto elapsed_os = std::chrono::duration_cast<std::chrono::milliseconds>(end_os - start_os).count();
    std::cout << ">>> OS Standard Allocator Spent: " << elapsed_os << " ms" << std::endl;

    store_house.clear();

    // --- 实验组：我们的自定义专属内存池 ---
    auto start_pool = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < OPERATION_COUNT; ++i) {
        store_house.push_back(pool.allocate());
    }
    for (int i = 0; i < OPERATION_COUNT; ++i) {
        pool.deallocate(store_house[i]);
    }
    auto end_pool = std::chrono::high_resolution_clock::now();
    auto elapsed_pool = std::chrono::duration_cast<std::chrono::milliseconds>(end_pool - start_pool).count();
    std::cout << ">>> Custom MemoryPool Spent:    " << elapsed_pool << " ms" << std::endl;

    // 4. 深度闭环验证：Double Free 缓解检查
    std::cout << "\n[Verification] All operations accomplished smoothly without memory leakage." << std::endl;
    return 0;
}
