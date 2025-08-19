#ifndef size_t
#define size_t unsigned int 
#endif


#ifndef _FIXEDSIZEMP_
#define _FIXEDSIZEMP_


class FixedSizeMp {
public:
    FixedSizeMp() {
        freeLists[64] = { nullptr };
        pool_ = nullptr;
        pool_size = 0;
        total_mem = 0;
    }

    size_t get_pool_size() const { return pool_size; }
    size_t get_total_memory_size() const { return total_mem; }

    void* alloc(size_t);
    void dealloc(void*, size_t);
private:
    struct obj 
    {
        struct obj* next; // emmbeded pointer
    };
    /*
    // 小项目不必达到 TCmalloc 的实际需求
        动态步长:
           小尺寸： 步长为 8， 	[0, 31] ， 共32桶   max 256B
           中尺寸： 步长为 16,  [32, 47],  共16桶   max 512B
           大尺寸： 步长为 32， [48, 62]， 共16桶    max 1024B
    */
    obj* freeLists[64]; 

    const int maxsize = 1024;
    const int list_max = 20;
    char* pool_;
    size_t pool_size;
    size_t total_mem;
    size_t round_up(size_t) const;
    size_t index(size_t) const;

    void* list_alloc(size_t, obj*&);
    void pool_alloc(size_t, obj*&);
    void* system_alloc(size_t size) { return ::operator new(size); };
};

void* FixedSizeMp::alloc(size_t size) {
    // 不分配超大内存
    if(size > maxsize || size == 0) return nullptr;

    size = round_up(size);

    return list_alloc(size, freeLists[index(size)]);
}

void FixedSizeMp::dealloc(void* p, size_t size) {
    if(size > maxsize || size == 0) return;

    size = round_up(size);

    obj*& freelist = freeLists[index(size)];
    obj* to_release = static_cast<obj*>(p);
    to_release->next = freelist;
    freelist = to_release;
}


void* FixedSizeMp::list_alloc(size_t size, obj*& freelist) {
    // 足够
    if(freelist) {
        obj* to_alloc = freelist;
        freelist = freelist->next;
        return static_cast<void*>(to_alloc);
    }
    // 不够向内存池要
    else {
        while (!freelist) {
            pool_alloc(size, freelist);
        }
        return list_alloc(size, freelist);
    }
}

void FixedSizeMp::pool_alloc(size_t size, obj*& freelist) {
    // 足够分配
    if(pool_size > size) {
        obj* block = nullptr;
        size_t cnt = 0;
        for (; pool_size < size || cnt < list_max; pool_size -= size, ++cnt)
        {
            obj* block = reinterpret_cast<obj*>(pool_);
            block->next = freelist;
            freelist = block;
            pool_ += size;
        }
         
    } else {
        // 清理碎片
        ::delete pool_;
        pool_ = nullptr;
        pool_size = 0;

        // 向下一层要内存
        size_t to_malloc_size = 2*size*list_max + round_up(total_mem >> 4);

        pool_ = static_cast<char*>(system_alloc(to_malloc_size));

        pool_size = to_malloc_size;
        total_mem += to_malloc_size;


        obj* block = nullptr;
        size_t cnt = 0;
        for (; pool_size < size || cnt < list_max; pool_size -= size, ++cnt)
        {
            obj* block = reinterpret_cast<obj*>(pool_);
            block->next = freelist;
            freelist = block;
            pool_ += size;
        }
    }
}

size_t FixedSizeMp::round_up(size_t size) const {
    if (size <= 256) return (size + 7) & ~7;    // 8B对齐
    else if (size <= 512) return (size + 15) & ~15; // 16B对齐
    else return (size + 31) & ~31; // 32B对齐
}

size_t FixedSizeMp::index(size_t size) const {
    // size 已对齐
    return  
        (size <= 256) ? (size / 8) -1:          // 0~31
        (size <= 512) ? (31 + (size-256) / 16): // 32~47
        (47 + (size-512) / 48);                 // 48~63

}


// static thread_local FixedSizeMp tls_cache; // 线程独享实例
#endif