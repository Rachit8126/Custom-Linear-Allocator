# arena: a linear allocator for C++20

[![ci](https://github.com/Rachit8126/Custom-Linear-Allocator/actions/workflows/ci.yml/badge.svg)](https://github.com/Rachit8126/Custom-Linear-Allocator/actions/workflows/ci.yml)

A small header-only library. It takes one buffer up front, hands out memory by moving an offset forward, and frees everything together. It suits short-lived data such as a game's per-frame scratch memory.

```
[ A A A A | B B B B B B | C C |            free            ]
                              ^ offset: the next allocation starts here
```

- `allocate` (throws) and `try_allocate` (returns `nullptr`), with any power-of-two alignment
- `make` and `make_array` for trivially destructible types, checked at compile time
- `make_tracked` for types with destructors
- `save` / `restore` markers and the `ScopedMarker` RAII guard
- `PmrArena`, so that `std::pmr` containers can use the arena
- Debug builds fill freed memory with `0xCD` and record the high-water mark
- Tested in CI with MSVC, GCC and Clang, plus AddressSanitizer and UndefinedBehaviorSanitizer

## Install

Requires C++20 and CMake 3.21 or later.

**With `FetchContent`:**

```cmake
include(FetchContent)
FetchContent_Declare(
    arena
    GIT_REPOSITORY https://github.com/Rachit8126/Custom-Linear-Allocator.git
    GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(arena)

target_link_libraries(your_app PRIVATE arena::arena)
```

**From a [release](https://github.com/Rachit8126/Custom-Linear-Allocator/releases):** unpack the archive, then

```cmake
find_package(arena 1.0 CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE arena::arena)
```

and configure with `-DCMAKE_PREFIX_PATH=<path to the unpacked folder>`.

## Usage

### Per-frame scratch memory

```cpp
#include <arena/LinearAllocator.hpp>
#include <cstddef>

struct Particle { float x, y, vx, vy; };

int main()
{
    constexpr std::size_t count = 10'000;
    arena::LinearAllocator frameArena(count * sizeof(Particle));

    for (int frame = 0; frame < 3; ++frame)
    {
        Particle* particles = frameArena.make_array<Particle>(count);

        // fill, update and draw the particles

        frameArena.reset();   // every pointer from this frame is now invalid
    }
}
```

### Markers, destructors and `std::pmr`

```cpp
#include <arena/LinearAllocator.hpp>
#include <arena/PmrArena.hpp>
#include <arena/ScopedMarker.hpp>
#include <string>
#include <vector>

int main()
{
    arena::LinearAllocator allocator(64 * 1024);

    // No exceptions: check the pointer
    if (void* memory = allocator.try_allocate(128, 64))
    {
        // use the 64-byte aligned memory
    }

    // Everything allocated inside this scope is released at its end
    {
        arena::ScopedMarker marker(allocator);
        float* scratch = allocator.make_array<float>(256);
        std::string* name = allocator.make_tracked<std::string>("player");
    }   // ~string runs here, then the offset rewinds

    // Standard containers
    {
        arena::PmrArena resource(allocator);
        std::pmr::vector<int> ids(&resource);
        ids.reserve(100);   // reserve: the arena cannot reuse outgrown blocks
        ids.push_back(7);
    }   // destroy containers before rewinding or resetting the arena

    allocator.reset();
}
```

## API

| `LinearAllocator` | |
|---|---|
| `allocate(size, alignment)` | Raw memory; throws `std::bad_alloc` when full |
| `try_allocate(size, alignment)` | Raw memory; `nullptr` when full |
| `make<T>(args...)` | Construct a trivially destructible `T` |
| `make_array<T>(count)` | Construct `count` elements with `T()` |
| `make_tracked<T>(args...)` | Construct any `T` and remember its destructor |
| `save()` / `restore(marker)` | Take a marker and rewind to it |
| `reset()` | Release everything |
| `used()` / `remaining()` / `capacity()` | Byte counts |
| `peak()` | High-water mark, **Debug builds only** |

In Release builds, `reset()` and `restore()` take constant time unless there are tracked objects to destroy, in which case the time grows with their number. Debug builds also fill the freed bytes.

## Benchmarks

Ryzen 7 9700X, 32 GB RAM, Windows 11, MSVC 19.52, Release, Google Benchmark 1.10.0. Medians of 10 repetitions. One machine and one compiler, so treat the numbers as a guide.

**Allocate and release 1,000 objects** (16, 64, 256 bytes and mixed)

| Method | Time per batch |
|---|---|
| `arena` (`allocate` + one `reset`) | 1.09 to 1.10 µs |
| `std::pmr::monotonic_buffer_resource` | 2.35 to 2.39 µs |
| `new` / `delete` | 20.5 to 23.0 µs |
| `malloc` / `free` | 20.4 to 22.5 µs |

About 19 to 21 times faster than the heap.

**Walking a linked list**, time per node

| Nodes | Arena | Heap, allocated back to back | Heap, linked in shuffled order |
|---|---|---|---|
| 1,000 | 0.72 ns | 0.73 ns | 0.73 ns |
| 10,000 | 0.72 ns | 1.09 ns | 2.41 ns |
| 100,000 | 0.73 ns | 1.51 ns | 8.79 ns |
| 1,000,000 | 0.73 ns | 2.79 ns | 32.7 ns |

The likely reason is that arena nodes sit next to each other in walking order, which suits cache lines and the hardware prefetcher. Cache misses were not measured.

**A frame that creates, updates and frees 10,000 particles**, over 10,000 frames

| | p50 | p99 | worst |
|---|---|---|---|
| Arena | 30.8 µs | 34 µs | 210 µs |
| Heap | 212 µs | 361 µs | 596 µs |

About 7 times faster at p50 and 10 times at p99. The arena still had an occasional slow frame; its cause was not investigated. A CPU profile of the heap version puts about 88% of its time in allocating and freeing.

## Limitations

- Fixed capacity: the arena never grows.
- Single objects cannot be freed.
- Not thread safe.
- A non power-of-two alignment, or an invalid marker, is caught only by `assert`.
- AddressSanitizer cannot see an overflow from one arena object into the next, because both are in the same buffer.

## Build the tests and benchmarks

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Add `-DARENA_BUILD_BENCHMARKS=ON` to the first command to build `arena_bench`. A frame-loop example is in [`examples/frame_arena.cpp`](examples/frame_arena.cpp).

## License

[MIT](LICENSE)
