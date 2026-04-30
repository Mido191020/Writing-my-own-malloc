# Full Malloc Implementation Breakdown

This document reflects the **current code after bug fixes** in `main.cpp`. It explains what the allocator now does correctly, what design limits still exist, and how to keep improving it.

---

## 1. Fundamentals: How `malloc` Works in Real Systems

Production allocators solve these concerns together:

1. memory acquisition/release from OS (`mmap`, `brk`/`sbrk`),
2. metadata correctness and corruption resistance,
3. allocation policy (bins/size classes, fit strategy),
4. fragmentation control (split + coalesce),
5. alignment guarantees,
6. concurrency,
7. predictable failure semantics and diagnostics.

This project remains an educational allocator, but now has a substantially safer core implementation.

---

## 2. Project Overview (Current Behavior)

Repository files:

- `main.cpp` — allocator + demo.
- `README.md` — project explanation.
- `FULL_DOC.md` — this deep technical breakdown.

Allocator model:

- Static arena: `char heap[640000]`.
- Metadata containers:
  - `freed_chunks`: sorted free ranges.
  - `alloced_Chunks`: sorted allocated ranges.
- `Chunk` metadata:

```cpp
typedef struct {
    void *start;
    size_t size;
} Chunk;
```

---

## 3. Architecture and Memory Flow

## 3.1 Allocation path (`heap_alloc`)

Current flow:

1. Reject `size == 0` with `NULL`.
2. Align request to `alignof(std::max_align_t)`.
3. Scan free list (first-fit).
4. Remove selected free chunk by exact index.
5. Insert allocated chunk metadata.
6. Reinsert tail fragment using **byte-based pointer arithmetic**.
7. Return block start.

If metadata insertion fails, rollback logic restores prior list state.

## 3.2 Free path (`heap_free`)

Current flow:

1. Ignore `NULL`.
2. Find exact pointer in `alloced_Chunks` using `bsearch`.
3. Remove from allocated list.
4. Insert into free list.
5. Coalesce adjacent free chunks (`heap_collect_locked`).

Invalid pointers currently produce a no-op return (not abort).

## 3.3 Collection path (`heap_collect`)

`heap_collect` is now implemented. It merges adjacent free chunks by iterating sorted free metadata and folding neighbors where:

```cpp
(char*)top_chunk->start + top_chunk->size == chunk.start
```

This is critical to control external fragmentation.

## 3.4 Thread-safety model

A global `std::mutex` guards allocator state (`heap_alloc`, `heap_free`, `heap_collect`), making operations serialized and race-safe for this toy design.

---

## 4. Data Structures and Invariants

## 4.1 `chunk_List`

```cpp
typedef struct {
    size_t count;
    Chunk chunks[chunk_list_CAP];
} chunk_List;
```

This remains fixed-capacity metadata (1024 entries per list).

## 4.2 Required invariants

1. `chunks[0..count-1]` sorted by `start`.
2. no overlaps within each list.
3. allocated and free lists remain disjoint.
4. byte conservation: total allocated + total free == `heap_CAP`.

The code now enforces sorting and correct index operations more reliably than before.

---

## 5. Code Review by File (Updated)

## 5.1 `main.cpp`

### Summary

Single-file educational allocator with first-fit allocation, split, free, and coalescing.

### Fixed issues (resolved)

1. **Wrong index from `bsearch` result**  
   Resolved by returning `result - list->chunks` directly.

2. **`chunk_list_remove` ignored removal index**  
   Resolved by shifting from `index` onward.

3. **Premature return during free-list scan in `heap_alloc`**  
   Resolved by returning only after successful allocation.

4. **Incorrect split pointer arithmetic (`int* + size`)**  
   Resolved with `(char*)chunk.start + size`.

5. **Missing return path for `size == 0`**  
   Resolved with explicit `NULL` return.

6. **Unimplemented `heap_collect`**  
   Resolved; merge path is now active and used in `heap_free`.

7. **Comparator overflow risk from pointer subtraction cast to `int`**  
   Resolved with relational comparator (`-1/0/1`).

8. **No synchronization on global allocator state**  
   Resolved with mutex-guarded critical sections.

### Remaining issues / limitations

1. **Fixed metadata capacity (`chunk_list_CAP`)**
   - **What**: metadata can fill before heap is exhausted.
   - **Impact**: allocations may fail due to metadata pressure.
   - **How to improve**: dynamic metadata or intrusive headers inside heap blocks.

2. **No `realloc`/`calloc`**
   - **Impact**: limited API realism and test coverage.
   - **How to improve**: add zero-init and resize semantics after core invariants are tested.

3. **No defensive corruption checks**
   - **Impact**: silent state damage is possible if caller passes forged pointers.
   - **How to improve**: debug validator for sortedness, overlap, and byte accounting after each mutation.

4. **No OS-backed growth/shrink**
   - **Impact**: fixed 640000-byte arena only.
   - **How to improve**: abstract arena source and add `mmap`-based regions.

5. **Invalid free policy is silent no-op**
   - **Impact**: bugs in caller code may be hidden.
   - **How to improve**: configurable debug diagnostics/logging for invalid frees.

## 5.2 `README.md`

### Summary

Describes conceptual allocator design and learning scope.

### Documentation note

README should remain synchronized with current implementation details (especially alignment, coalescing, and mutex-guarded state), otherwise learners inherit stale assumptions.

---

## 6. Global Assessment (Post-Fix)

### Correctness

Core allocator mechanics are now internally consistent for the demonstrated workload:

- split math is correct,
- list indexing/removal is correct,
- free list coalesces,
- zero-size behavior is defined,
- mutex avoids data races.

### Fragmentation behavior

Now materially improved due to immediate coalescing on free.

### Alignment behavior

Improved via request-size alignment to `max_align_t`.

### Error semantics

Still simplistic (`NULL` or no-op), but no longer relies on aborting assertions for common runtime cases.

---

## 7. Memory Flow Walkthrough (Current Code)

Example request: allocate 18-byte string.

1. Request size aligned to 32 (on typical 16-byte max alignment).
2. First free block `[heap, 640000]` selected.
3. Allocated list gets `[heap, 32]`.
4. Free list gets tail `[heap+32, 639968]`.
5. On `heap_free`, allocated block is moved back and merge restores single full free chunk.

This matches current runtime output.

---

## 8. Debugging Guide

Build with warnings and sanitizers:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -g main.cpp -o malloc_test
```

Test scenarios that should exist next:

1. many small alloc/free cycles to stress metadata count,
2. shuffled frees to verify coalescing correctness,
3. invalid free diagnostics policy,
4. alignment assertion checks for returned pointers,
5. fragmentation stress with alternating block sizes.

---

## 9. Improvements Toward Production Quality

1. add invariant checker (`validate_heap_state`) in debug builds,
2. add `realloc` and `calloc`,
3. replace fixed metadata arrays with scalable structures,
4. support multiple arenas / OS-backed mapping,
5. add explicit diagnostic hooks for invalid frees/double frees,
6. add benchmark and fragmentation metrics.

---

## 10. Final Technical Verdict

Before fixes, this allocator had several core correctness bugs that could corrupt metadata and violate memory ownership. After fixes, it is a much stronger educational implementation: deterministic control flow, correct split math, coalescing, alignment handling, and basic thread safety are now in place. It is still not production allocator-grade, but it is now a credible base for advanced systems programming practice.
