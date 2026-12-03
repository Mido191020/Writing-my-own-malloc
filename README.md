# Fixed-Arena Allocator

An educational C++ allocator that manages allocations inside a fixed 640,000-byte in-process buffer. It demonstrates alignment, first-fit allocation, splitting, free-chunk tracking, and adjacent-chunk coalescing.

## Design

- The arena is a static byte array; this project does not request memory from the operating system.
- Allocated and free chunks are tracked in fixed-capacity arrays of 1,024 entries.
- `heap_alloc` aligns request sizes to `std::max_align_t`, selects the first sufficiently large free chunk, and splits any remainder.
- `heap_free` accepts the exact starting pointer of a tracked allocation, returns its chunk to the free set, and coalesces adjacent free chunks.
- A mutex guards allocator metadata operations.

Invalid, interior, and duplicate frees are ignored. The allocator is a learning example, not a replacement for the C or C++ runtime allocator.

## Build and run

Requires a C++17 compiler.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o allocator-demo
./allocator-demo
```

The executable demonstrates allocating and freeing a string and prints the chunk tables. There is no automated test suite.
