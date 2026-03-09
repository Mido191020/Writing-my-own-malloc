# Writing My Own Malloc

A custom, bare-metal dynamic memory allocator designed as an educational exercise to reproduce the underlying mechanics of `malloc` and `free` in C/C++. It leverages a static memory pool and manages chunk metadata to allocate and free memory blocks.

## Project Overview

This project replaces standard standard-library memory management by providing `heap_alloc` and `heap_free`. It operates on a fixed 640KB static array acting as the "heap", and uses a First-Fit algorithmic approach to carve out chunks.

## Architecture

The allocator relies on three main components:

- **The Memory Pool**: A static byte array serving as the simulated heap.
- **Chunk Metadata**: Two sorted arrays (`alloced_Chunks` and `freed_chunks`) track the location and size of active and available memory blocks. Array shifting and binary searching are used to maintain order and perform lookups.
- **The Allocator Logic**: Algorithms that slice chunks dynamically upon requests and migrate metadata between the `freed` and `alloced` lists.

```text
      Global Scope
+-----------------------+
|   char heap[640000]   | (The Memory Pool)
+-----------------------+
            ^
            | (Pointers into heap)
+-----------------------+       +-----------------------+
|     freed_chunks      |       |    alloced_Chunks     |
|  (Lists free chunks)  |       | (Lists in-use chunks) |
+-----------------------+       +-----------------------+
            ^                               ^
            |                               |
        heap_alloc()                    heap_free()
```

## Features

- **First-Fit Allocation Strategy**: Scans free chunks and immediately slices the first one that is adequately sized.
- **Binary Search Fast Lookups (`bsearch`)**: Locates allocations quickly during the `free` operation.
- **Heap Dumping**: Features a `chunk_list_dump` utility to inspect memory states, fragmentation, and memory leaks.

## Technologies Used

- **Language**: C / C++

## How It Works

1. When `heap_alloc(size)` is called, the system scans the `freed_chunks` list for a block large enough to fulfill the request.
2. The system calculates the leftover "tail" of the chunk.
3. The chunk is moved to `alloced_Chunks`, and the smaller "tail" is mapped back into `freed_chunks` to prevent immediate memory waste.
4. Calling `heap_free(ptr)` triggers a binary search in `alloced_Chunks`. Once located, the chunk's metadata is migrated back into the `freed_chunks` array.

## Installation

Just clone the repository and compile using any compiler such as GCC or Clang. No external dependencies are required.

```bash
git clone https://github.com/Mido191020/Writing-my-own-malloc.git
cd Writing-my-own-malloc
```

## Usage

Compile and run the main entry point to see a demonstration of string allocation and deallocation within the custom heap.

```bash
g++ main.cpp -o malloc_test
./malloc_test
```
