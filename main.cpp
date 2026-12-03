#include <stdio.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <mutex>
#define heap_CAP 640000
#define chunk_list_CAP 1024

#define UNIMPLEMENTED \
    do { \
        fprintf(stderr, "%s:%d: TODO: %s is not implemented yet\n", \
                __FILE__, __LINE__, __func__); \
        abort(); \
    } while (0)

typedef struct {
    void *start;
    size_t size;
} Chunk;

// Separate data structure for chunk operations
typedef struct {
    size_t count;
    Chunk chunks[chunk_list_CAP];
} chunk_List;

constexpr size_t kAlignment = alignof(std::max_align_t);

size_t align_up(size_t value, size_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return 0;
    }
    if (value > SIZE_MAX - (alignment - 1)) {
        return 0;
    }
    return (value + alignment - 1) & ~(alignment - 1);
}

int chunk_start_comper(const void *a, const void *b) {
    const Chunk *a_chunk = static_cast<const Chunk *>(a);
    const Chunk *b_chunk = static_cast<const Chunk *>(b);

    if (a_chunk->start < b_chunk->start) {
        return -1;
    }
    if (a_chunk->start > b_chunk->start) {
        return 1;
    }
    return 0;
}

int chunk_list_find(const chunk_List *list, void *ptr) {
    Chunk key = {ptr, 0};
    Chunk *result = static_cast<Chunk *>(bsearch(&key,
                                                 list->chunks,
                                                 list->count,
                                                 sizeof(list->chunks[0]),
                                                 chunk_start_comper));
    if (result != nullptr) {
        assert(list->chunks <= result);
        return static_cast<int>(result - list->chunks);
    } else {
        return -1;
    }
}

int chunk_list_insert(chunk_List *list, void *start, size_t size) {
    if (list->count >= chunk_list_CAP) {
        return -1;
    }

    list->chunks[list->count].start = start;
    list->chunks[list->count].size = size;

    for (size_t i = list->count; i > 0
                                && list->chunks[i].start < list->chunks[i - 1].start;
         --i) {
        //swap them for sorting purpose
        Chunk temp = list->chunks[i];
        list->chunks[i] = list->chunks[i - 1];
        list->chunks[i - 1] = temp;
    }

    list->count++;
    return 0;
}

int chunk_list_remove(chunk_List *list, size_t index) {
    if (index >= list->count) {
        return -1;
    }

    for (size_t i = index; i + 1 < list->count; ++i) {
        list->chunks[i] = list->chunks[i + 1];
    }
    list->count -= 1;
    return 0;
}

void chunk_list_dump(const chunk_List *list) {
    printf("Chunks (%zu):\n", list->count);
    for (size_t i = 0; i < list->count; ++i) {
        printf("    Start: %p, Size: %zu\n",
               list->chunks[i].start,
               list->chunks[i].size);
    }
}

char heap[heap_CAP] = {0};

chunk_List alloced_Chunks = {};
chunk_List freed_chunks = {1, {{heap, sizeof(heap)}}};
std::mutex heap_mutex;

void chunk_list_merge(chunk_List *dst, const chunk_List *src) {
    dst->count = 0;

    for (size_t i = 0; i < src->count; ++i) {
        const Chunk chunk = src->chunks[i];

        if (dst->count > 0) {
            Chunk *top_chunk = &dst->chunks[dst->count - 1];

            if ((char *)top_chunk->start + top_chunk->size == chunk.start) {
                top_chunk->size += chunk.size;
            } else {
                assert(chunk_list_insert(dst, chunk.start, chunk.size) == 0);
            }
        } else {
            assert(chunk_list_insert(dst, chunk.start, chunk.size) == 0);
        }
    }
}

void heap_collect_locked() {
    chunk_List merged = {};
    chunk_list_merge(&merged, &freed_chunks);
    freed_chunks = merged;
}

void *heap_alloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (size > SIZE_MAX - (kAlignment - 1)) {
        return NULL;
    }
    size = align_up(size, kAlignment);

    std::lock_guard<std::mutex> guard(heap_mutex);
    for (size_t i = 0; i < freed_chunks.count; ++i) {
        const Chunk chunk = freed_chunks.chunks[i];
        if (chunk.size >= size) {
            if (chunk_list_remove(&freed_chunks, i) != 0) {
                return NULL;
            }

            if (chunk_list_insert(&alloced_Chunks, chunk.start, size) != 0) {
                chunk_list_insert(&freed_chunks, chunk.start, chunk.size);
                return NULL;
            }

            const size_t tail_size = chunk.size - size;
            if (tail_size > 0) {
                void *tail_start = (char *)chunk.start + size;
                if (chunk_list_insert(&freed_chunks, tail_start, tail_size) != 0) {
                    const int alloc_index = chunk_list_find(&alloced_Chunks, chunk.start);
                    if (alloc_index >= 0) {
                        chunk_list_remove(&alloced_Chunks, (size_t)alloc_index);
                    }
                    chunk_list_insert(&freed_chunks, chunk.start, chunk.size);
                    return NULL;
                }
            }
            return chunk.start;
        }
    }
    return NULL;
}

void heap_free(void *ptr) {
    if (ptr != NULL) {
        std::lock_guard<std::mutex> guard(heap_mutex);
        const int index = chunk_list_find(&alloced_Chunks, ptr);
        if (index < 0) {
            return;
        }

        const Chunk chunk = alloced_Chunks.chunks[index];
        if (chunk_list_remove(&alloced_Chunks, (size_t)index) != 0) {
            return;
        }

        if (chunk_list_insert(&freed_chunks, chunk.start, chunk.size) != 0) {
            chunk_list_insert(&alloced_Chunks, chunk.start, chunk.size);
            return;
        }
        heap_collect_locked();
    }
}

void heap_collect() {
    std::lock_guard<std::mutex> guard(heap_mutex);
    heap_collect_locked();
}
int main() {
    // Dump the initial state of allocated and freed chunks
    chunk_list_dump(&alloced_Chunks);
    chunk_list_dump(&freed_chunks);

    // Allocate memory for the string
    char *s = (char *)heap_alloc(strlen("MIDO LOVES MALOKY") + 1);
    if (s != NULL) {
        // Copy the string into the allocated memory
        strcpy(s, "MIDO LOVES MALOKY");
        printf("Allocated string: %s\n", s);

        // Dump the state after allocation
        chunk_list_dump(&alloced_Chunks);
        chunk_list_dump(&freed_chunks);

        // Free the allocated memory
        heap_free(s);

        // Dump the state after freeing
        chunk_list_dump(&alloced_Chunks);
        chunk_list_dump(&freed_chunks);
    } else {
        printf("Allocation failed.\n");
    }

    return 0;
}
