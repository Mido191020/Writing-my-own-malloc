# Writing Your Own Malloc (Deep Explanation)

## Introduction

This project is a teaching allocator, not a drop-in replacement for system `malloc`. It demonstrates how allocation metadata can be tracked and moved between "free" and "allocated" sets using a fixed in-process buffer (`char heap[640000]` in `main.cpp`).

Why this matters: small allocators expose core systems ideas (chunk metadata, search strategy, fragmentation, and free-list integrity) in a way that is easier to inspect than libc internals.

## How `malloc` Works (Conceptual)

Real allocators usually:

1. Request virtual memory from the OS (`mmap`, `brk`/`sbrk`, or both).
2. Store metadata (size, flags, links) near or separate from user payload.
3. Satisfy allocation requests from free structures (bins/lists/trees).
4. Split large free blocks and coalesce adjacent free blocks.
5. Preserve alignment guarantees (`malloc` must return suitably aligned pointers).
6. Handle concurrency, edge cases (`malloc(0)`, `free(NULL)`), and corruption defense.

This repository intentionally implements only a subset of that model.

## Project Design (This Implementation)

The allocator state lives in globals in `main.cpp`:

- `heap`: fixed 640000-byte byte-array acting as the only memory arena.
- `freed_chunks`: sorted array of free chunks.
- `alloced_Chunks`: sorted array of allocated chunks.

Each chunk is:

```cpp
typedef struct {
    void *start;
    size_t size;
} Chunk;
```

Allocation flow (`heap_alloc`):

1. Linear-scan `freed_chunks` for the first chunk with `chunk.size >= size`.
2. Remove that free chunk from the free list.
3. Insert allocated part into `alloced_Chunks`.
4. Insert remainder (tail) back into `freed_chunks`.

Deallocation flow (`heap_free`):

1. Binary-search allocated list for exact starting pointer.
2. Move that chunk to `freed_chunks`.
3. Remove it from `alloced_Chunks`.

There is a `chunk_list_merge` helper for coalescing adjacent free chunks, but it is not integrated into `heap_free`.

## Features

- Fixed-size educational heap.
- First-fit allocation over a sorted free list.
- Separate allocated/free chunk tracking.
- List dump utility (`chunk_list_dump`) for observing allocator state.

## Limitations (Important)

This code is useful for learning, but still intentionally limited compared to a real allocator:

- Fixed-size heap only (`640000` bytes), no `mmap`/`sbrk`.
- Fixed-capacity metadata arrays (`chunk_list_CAP = 1024`).
- No `realloc`/`calloc`.
- Invalid frees currently return without diagnostics.
- No hardened corruption checks or guard mechanisms.

See `FULL_DOC.md` for line-by-line review and remediation.

## How to Run

### Build

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o malloc_test
```

### Execute

```bash
./malloc_test
```

The demo allocates and frees one string, then prints chunk lists before/after.

## Learning Value

You can use this project to practice:

- Reasoning about allocator invariants (sortedness, non-overlap, conservation of bytes).
- Diagnosing fragmentation and metadata bugs.
- Understanding why pointer arithmetic and alignment are allocator-critical.
- Evolving a toy allocator toward production ideas (coalescing, bins, thread safety, hardening).
