#ifndef MEMORY_POOL_HPP
#define MEMORY_POOL_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>

class MemoryPool {
   private:
    union Block {
        Block*    next;
        std::byte data[1];
    };

    struct alignas(16) Chunk {
        Chunk*    next;
        uint64_t  padding_;
        std::byte raw_memory[];
    };

    Block* block_start_;
    Chunk* chunk_start_;
    size_t object_size_;
    size_t block_size_;
    size_t block_num_;

    static inline size_t Align(size_t size, size_t alignment = alignof(std::max_align_t)) {
        return (size + alignment - 1) & ~(alignment - 1);
    }

    void CreateChunk() {
        size_t raw_memory_size = block_num_ * block_size_;
        size_t total_size      = sizeof(Chunk) + raw_memory_size;
        Chunk* new_chunk       = reinterpret_cast<Chunk*>(::operator new(total_size));
        new_chunk->next        = chunk_start_;
        chunk_start_           = new_chunk;
        for (int i = 0; i < block_num_; ++i) {
            Block* block = reinterpret_cast<Block*>(new_chunk->raw_memory + i * block_size_);
            block->next  = block_start_;
            block_start_ = block;
        }
    }

   public:
    MemoryPool(size_t object_size, size_t block_num)
        : object_size_(object_size),
          block_num_(block_num),
          chunk_start_(nullptr),
          block_start_(nullptr) {
        block_size_ = Align(std::max(object_size_, sizeof(Block)));
    }

    MemoryPool(const MemoryPool& other)            = delete;
    MemoryPool& operator=(const MemoryPool& other) = delete;

    MemoryPool(MemoryPool&& other) noexcept
        : block_size_(other.block_size_),
          block_num_(other.block_num_),
          object_size_(other.object_size_),
          chunk_start_(other.chunk_start_),
          block_start_(other.block_start_) {
        other.block_size_  = 0;
        other.block_num_   = 0;
        other.object_size_ = 0;
        other.chunk_start_ = nullptr;
        other.block_start_ = nullptr;
    }

    MemoryPool& operator=(MemoryPool&& other) noexcept {
        if (this != &other) {
            clear();
            block_size_        = other.block_size_;
            block_num_         = other.block_num_;
            object_size_       = other.object_size_;
            chunk_start_       = other.chunk_start_;
            block_start_       = other.block_start_;
            other.block_size_  = 0;
            other.block_num_   = 0;
            other.object_size_ = 0;
            other.chunk_start_ = nullptr;
            other.block_start_ = nullptr;
        }
        return *this;
    }

    void* allocate() {
        if (block_start_ == nullptr) CreateChunk();
        void* allocate_memory = static_cast<void*>(block_start_);
        block_start_          = block_start_->next;
        return allocate_memory;
    }

    void deallocate(void* deallocate_memory) {
        if (deallocate_memory == nullptr) return;
        Block* deallocate_block = reinterpret_cast<Block*>(deallocate_memory);
        deallocate_block->next  = block_start_;
        block_start_            = deallocate_block;
    }

    void clear() {
        while (chunk_start_ != nullptr) {
            Chunk* next = chunk_start_->next;
            ::operator delete(chunk_start_);
            chunk_start_ = next;
        }
    }

    ~MemoryPool() { clear(); }
};

#endif
