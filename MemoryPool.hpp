#ifndef MEMORY_POOL_HPP
#define MEMORY_POOL_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <new>

class MemoryPool {
private:
    // 核心武器一：内嵌指针联合体（实现 0 开销追踪空闲块）
    union Node {
        Node* next;             // 在池子里闲置时，作为指针串联自由链表
        char client_data[1];    // 分配出去时，作为用户数据的内存起点
    };

    // 核心武器二：大块追踪结构（Chunk），避免高频向系统 malloc 零散内存
    struct Chunk {
        char* memory_start;     // 这块大领地的起始物理地址
        Chunk* next_chunk;      // 指向下一个大领地的指针
    };

    size_t m_object_size;       // 用户期望的单个对象大小
    size_t m_block_size;        // 经过物理对齐、天坑防线后的“实际格子大小”
    size_t m_blocks_per_chunk;  // 每一个大 Chunk 内部包含的小格子数量

    Node* m_free_list_head;     // 自由链表的头指针（指向当前最顶层可用的空闲格子）
    Chunk* m_chunk_list_head;   // 追踪所有大块内存的链表头

    // 微观对齐函数：将任意 size 向上提升到 alignment 的整数倍（必须是2的幂）
    static inline size_t align(size_t size, size_t alignment = alignof(std::max_align_t)) {
        return (size + alignment - 1) & ~(alignment - 1);
    }

    // 批发土地：向系统申请一个庞大的全新 Chunk，并将其内部切分成对齐的格子
    void allocate_new_chunk() {
        size_t total_memory_to_alloc = m_block_size * m_blocks_per_chunk;

        // 1. 物理向系统申请一大块连续堆内存
        char* raw_memory = static_cast<char*>(::operator new(total_memory_to_alloc));

        // 2. 创建一个 Chunk 记账节点，用以追踪这块大土地的生命周期
        Chunk* new_chunk = new Chunk{ raw_memory, m_chunk_list_head };
        m_chunk_list_head = new_chunk;

        // 3. 施展内嵌指针魔法：在纯物理内存上，手工切分格子并串联成自由链表
        for (size_t i = 0; i < m_blocks_per_chunk; ++i) {
            // 计算第 i 个格子的起始物理地址
            char* block_addr = raw_memory + (i * m_block_size);
            Node* current_node = reinterpret_cast<Node*>(block_addr);

            // 头插法：让当前格子的 next 指针指向上一阶段的链表头
            current_node->next = m_free_list_head;
            m_free_list_head = current_node;
        }
    }

public:
    // 构造函数：传入对象大小，以及每次批发时包含的格子数
    explicit MemoryPool(size_t object_size, size_t blocks_per_chunk = 64)
        : m_object_size(object_size),
          m_blocks_per_chunk(blocks_per_chunk),
          m_free_list_head(nullptr),
          m_chunk_list_head(nullptr) {

        // 防御天坑一与二：格子大小绝对不能小于指针大小（8字节），且必须严格内存对齐
        size_t minimal_size = std::max(object_size, sizeof(Node));
        m_block_size = align(minimal_size);
    }

    // 禁止拷贝构造与赋值（内存池具有唯一的排他性所有权）
    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

    // 支持移动语义
    MemoryPool(MemoryPool&& other) noexcept
        : m_object_size(other.m_object_size),
          m_block_size(other.m_block_size),
          m_blocks_per_chunk(other.m_blocks_per_chunk),
          m_free_list_head(other.m_free_list_head),
          m_chunk_list_head(other.m_chunk_list_head) {
        other.m_free_list_head = nullptr;
        other.m_chunk_list_head = nullptr;
    }

    // 分配动作：极致的 O(1) 指针移动
    void* allocate() {
        // 如果池子空了（或者第一次使用），立刻向系统批发全新的重型 Chunk
        if (m_free_list_head == nullptr) {
            allocate_new_chunk();
        }

        // 斩首行动：弹起当前的头节点，递交回用户
        Node* allocated_node = m_free_list_head;
        m_free_list_head = m_free_list_head->next; // 头指针向后移一步

        return static_cast<void*>(allocated_node->client_data);
    }

    // 回收动作：极致的 O(1) 头插法还回链表
    void deallocate(void* p) noexcept {
        if (p == nullptr) return;

        // 将用户还回来的荒地，强行重新解释为我们的自由链表节点
        Node* dead_node = reinterpret_cast<Node*>(static_cast<char*>(p));

        // 让这个刚刚死去的节点，指向当前的自由链表头
        dead_node->next = m_free_list_head;
        m_free_list_head = dead_node; // 链表头更新为当前节点
    }

    // 析构函数：连根拔起，彻底归还给操作系统，防止外碎片与泄漏
    ~MemoryPool() {
        Chunk* current = m_chunk_list_head;
        while (current != nullptr) {
            Chunk* next = current->next_chunk;
            // 物理销毁整条大 Chunk
            ::operator delete(current->memory_start);
            delete current; // 销毁记账节点
            current = next;
        }
    }
};

#endif
