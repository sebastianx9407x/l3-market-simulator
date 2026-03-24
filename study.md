# Study Sheet

Topics learned while building the L3 market simulator.

## Cache Lines & False Sharing

- CPU caches operate in fixed-size blocks called **cache lines** (typically 64 bytes)
- **False sharing**: when two independent variables land on the same cache line, writes from one core invalidate the other core's copy — even though they don't logically share data
- **Destructive interference**: separate cache lines for variables owned by different threads (`alignas(hardware_destructive_interference_size)`)
- **Constructive interference**: co-locate variables accessed together by the same thread on the same cache line
- Cache coherence protocol (MESI) handles invalidation automatically — alignment just minimizes unnecessary invalidation traffic
- `alignas` doesn't restrict access — both cores can still read both lines. It prevents one thread's writes from evicting another thread's hot data from L1
- **alignas padding:** `alignas(64)` on an 8-byte atomic means the compiler inserts 56 bytes of unused padding so the next variable starts on a new 64-byte boundary. The wasted space is the cost of preventing false sharing
- **Manual `char padding_[]` is redundant when using `alignas`** — `alignas` already forces each variable to its own cache line boundary. Manual padding only matters if you don't have `alignas` and need to push the next field to a new line yourself
- Cache line size: 64 bytes on most x86_64/ARM64, 128 bytes on Apple M-series performance cores

## SPSC (Single-Producer Single-Consumer) Ring Buffer

- Lock-free queue: one thread pushes, one thread pops, no mutexes
- Power-of-2 capacity enables bitwise AND (`index & (N-1)`) instead of modulo for wrapping — single cycle vs ~20-30 cycle division
- **Cursor-difference design:** cursors grow forever (never wrap). `full = (push - pop) == N`, `empty = push == pop`. All N slots are usable — no sentinel slot needed. The mask is only applied when indexing: `ring_[cursor & (N-1)]`
- pushCursor owned by producer, popCursor owned by consumer
- Memory ordering: producer does release-store on pushCursor (data visible before index), consumer does acquire-load on pushCursor then release-store on popCursor
- `std::atomic<size_t>::is_always_lock_free` — compile-time check that atomics use CPU instructions (e.g., `cmpxchg`) not hidden mutexes
- **Cached cursor optimization:** each side keeps a local (non-atomic) copy of the other's cursor. Check the cached value first — if it says "not full/empty", skip the expensive atomic load entirely. Only refresh from the atomic when the cached value says full/empty. Avoids cross-core cache line traffic on most operations
- `std::atomic` must be explicitly initialized (`{}` or `{0}`) — unlike regular integers, it does NOT default to zero
- Designed for shared memory (`shm_open` + `mmap`) so two separate processes communicate without syscalls in the hot path

## mmap (Memory-Mapped I/O)

- `mmap` maps a file directly into your process's virtual address space — you access file contents via a pointer, no `read()` syscalls needed
- **Why used for ITCH parser:** the ITCH file is ~13GB. `read()` copies data from kernel page cache into a user-space buffer (double buffering). `mmap` skips that copy — the pointer goes straight to the page cache
- **Page cache:** the kernel loads file pages into RAM on demand (page faults). Once loaded, subsequent accesses hit RAM directly — no disk I/O, no syscalls
- **Virtual memory:** `mmap` doesn't load the whole file into RAM. It sets up page table entries. Pages are loaded lazily on first access (demand paging)
- **Copy-on-write:** with `MAP_PRIVATE`, the OS shares physical pages until a write happens. On write, the OS copies just that page. Used in `fork()` too — child shares parent's pages until one of them writes
- **Trade-off vs `read()`:** `mmap` avoids the kernel→userspace copy and repeated syscalls. For sequential access of large files, this is significantly faster
- `munmap()` unmaps the region when done. File descriptor can technically be closed after `mmap` but we keep it open for clarity

## std::variant & std::visit

- `std::variant<A, B, C>` is a **type-safe union** — holds exactly one of the listed types at any time, knows which one is active
- Unlike a C `union`, accessing the wrong type throws `std::bad_variant_access` instead of undefined behavior
- **`std::visit`** dispatches to the correct overload based on the active type. Takes a callable (often a generic lambda) and the variant as arguments
- Generic lambda `[](const auto& msg) { ... }` — compiler generates one instantiation per variant alternative. The right one is called at runtime
- `std::visit` uses a jump table internally — O(1) dispatch, not a chain of if/else or dynamic_cast
- Used in the replayer: `ItchMessage` is a variant of all 23 ITCH struct types. `std::visit` with `operator<<` prints whichever message type is active without manual type checking
- Added in **C++17**

## Endianness (Byte Order)

- **Big-endian:** most significant byte first (network byte order, ITCH protocol)
- **Little-endian:** least significant byte first (x86_64, ARM64 — what your CPU uses)
- Example: value `0x0102` → big-endian stores `[01][02]`, little-endian stores `[02][01]`
- **When reading ITCH data:** each byte is read individually and shifted into position manually (`pointer[0] << 8 | pointer[1]`). This builds the correct value regardless of host endianness — no byteswap function needed
- Byteswap (`__builtin_bswap16`, etc.) is only needed when you `reinterpret_cast` multi-byte values directly from memory, because the cast preserves the raw byte layout
- A single byte has no endianness — endianness only matters for multi-byte values (uint16, uint32, uint64)
- The ITCH type byte (first byte of each message) doesn't need swapping — it's one byte

## Rule of Five

- If a class manages a resource (file descriptor, heap memory, mmap region), you must explicitly define or delete **all five** special member functions:
  1. **Destructor** — releases the resource
  2. **Copy constructor** — what does copying mean for this resource?
  3. **Copy assignment operator** — same question, but for an already-constructed object
  4. **Move constructor** — transfer ownership efficiently
  5. **Move assignment operator** — same, for an already-constructed object
- **Why:** if you define any one of these, the compiler-generated defaults for the others are likely wrong. A default copy of a file descriptor gives two objects that both call `close()` on the same fd — double-close bug
- **Common pattern for non-copyable resources:** delete copy, delete move (what `ITCHParser` and `SPSCRingBuffer` do). Simpler than implementing move semantics when you don't need them
- If you don't manage any resource (POD structs like the ITCH messages), you don't need to define any of the five — the compiler defaults are correct

## Memory Ordering (std::memory_order)

- Atomics default to `seq_cst` (sequentially consistent) — the strongest and slowest ordering. In a hot path you pick weaker orderings that are just strong enough for correctness
- **`relaxed`** — no ordering guarantees. The atomic operation itself is atomic, but surrounding reads/writes can be reordered freely. Use when you only need the value, not synchronization (e.g., loading your own cursor that no other thread writes)
- **`acquire`** (on loads) — nothing after this load can be reordered before it. "Acquire the right to see the other thread's prior writes." Pairs with a `release` store on the other thread to form a synchronizes-with relationship
- **`release`** (on stores) — nothing before this store can be reordered after it. "Release my writes so the other thread can see them." Ensures all prior writes (including non-atomic buffer writes) are visible to any thread that does an acquire-load on this variable
- **`seq_cst`** — acquire + release + a single global total order. Strongest guarantee, most expensive. Rarely needed in SPSC

### How they pair in the SPSC ring buffer

**Producer (push):**
1. `pushCursor_.load(relaxed)` — own cursor, only this thread writes it, no sync needed
2. `popCursor_.load(acquire)` — pairs with consumer's release-store. Guarantees the consumer finished reading from the slot before the producer overwrites it
3. Write to `ring_[i]` — regular (non-atomic) store
4. `pushCursor_.store(release)` — makes the buffer write (step 3) visible before the cursor update signals the new item

**Consumer (pop):**
1. `popCursor_.load(relaxed)` — own cursor, only this thread writes it
2. `pushCursor_.load(acquire)` — pairs with producer's release-store. Guarantees the producer's buffer write is visible before the consumer reads the slot
3. Read from `ring_[i]` — regular (non-atomic) load
4. `popCursor_.store(release)` — makes the buffer read (step 3) complete before the cursor update frees the slot for the producer

### The key rule
- `release` on one thread + `acquire` on another = **synchronizes-with** = formal happens-before guarantee
- `release` + `relaxed` = NO synchronizes-with = no guarantee the other thread's prior operations are visible. Could cause data races on the buffer slots

## Shared Memory (shm_open + mmap)

- **`shm_open`** creates a named shared memory object (like a file backed by RAM, not disk). Both processes open the same name to get the same region
- **`ftruncate`** sets the size — `shm_open` creates the region with size 0, so the creator must size it before mapping
- **`mmap` with `MAP_SHARED`** maps the region into the process's address space. Writes from one process are visible to the other — this is what makes IPC work
- **Difference from file-backed mmap:** the ITCH parser uses `MAP_PRIVATE` (read-only, file-backed). Shared memory uses `MAP_SHARED` (read-write, RAM-backed)
- **Placement `new`** constructs a C++ object (e.g., the SPSC ring buffer) at the mmap'd pointer. The memory is already allocated — placement `new` just runs the constructor at that address
- **Consumer side** skips `ftruncate` and placement `new` — just opens the same name and casts the pointer, since the object was already constructed by the producer
- **Crash cleanup:** if a process crashes, the kernel automatically unmaps its `mmap` regions, but the **named object** from `shm_open` persists until `shm_unlink` is called
- **Unlink-on-startup pattern:** call `shm_unlink` before `shm_open(O_CREAT)` to clean up any stale region from a previous crash. If nothing was stale, `shm_unlink` just returns an error (which you ignore)
- **Early unlink pattern:** call `shm_unlink` right after all processes have mapped. The mapped memory stays alive as long as any process holds a mapping. Once all exit (or crash), the kernel reclaims it — no stale names left
- `shm_open` with the same name always refers to the same object — crashing 10 times doesn't create 10 regions, just one stale one

## Trivially Copyable Types

- A type is **trivially copyable** if it can be safely copied by just copying its raw bytes (`memcpy`)
- No custom copy constructors, destructors, or hidden internal state — just flat data
- **Why it matters for SPSC:** the ring buffer does `ring_[i] = item` (plain assignment). For trivially copyable types this is equivalent to `memcpy` — no constructors or destructors needed
- **`std::variant` is NOT trivially copyable** — it has a non-trivial destructor (needs to know which alternative is active to destroy it). Can't be used directly in the ring buffer
- **Plain `union` + POD structs IS trivially copyable** — no constructors, no destructors, just flat bytes. This is why `ItchMessage` uses a tagged union instead of `std::variant`
- **Placement `new`** could support non-trivial types in the ring buffer, but then you'd need manual destructor calls (`ring_[i].~T()`) and lifetime tracking — unnecessary complexity when flat types work
- `static_assert(std::is_trivially_copyable_v<T>)` catches violations at compile time

## Placement `new`

- Normal `new` does two things: allocates memory, then constructs an object. **Placement `new`** skips allocation — it constructs an object at a specific address you provide
- Syntax: `new (ptr) T(args...)` — `ptr` is where to construct, `T(args...)` is the constructor call
- Used when memory comes from somewhere else (mmap, shared memory, a pre-allocated pool)
- `#include <new>` is required for placement `new`
- Does NOT call `delete` to destroy — you must call the destructor manually (`ptr->~T()`) or let the memory owner handle it

## Variadic Templates & Perfect Forwarding

- **Parameter pack** (`typename... Args`): a template that accepts zero or more type arguments. `Args` is the pack of types, `args` is the pack of values
- **Pack expansion** (`args...`): expands the pack into individual arguments. `f(args...)` with a pack of `(a, b, c)` becomes `f(a, b, c)`
- **`std::forward<Args>(args)...`**: preserves whether each argument is an lvalue or rvalue as it passes through. Called **perfect forwarding**
- **Why forwarding matters:** without `std::forward`, rvalue arguments become lvalues inside the function (because they have a name). `std::forward` restores the original value category so move constructors fire when they should
- **Common pattern** for factory/construct functions:
  ```cpp
  template <typename T, typename... Args>
  T* construct(Args&&... args) {
      return new (ptr) T(std::forward<Args>(args)...);
  }
  ```
- `Args&&...` is a **forwarding reference** (not an rvalue reference) because `Args` is a template parameter — it can bind to both lvalues and rvalues
- `#include <utility>` is required for `std::forward`

## std::string_view vs const char*

- `std::string_view` is a non-owning view into a string — it stores a pointer and a length
- **Not null-terminated** — unlike `const char*` and `std::string`, there's no guarantee of a `\0` at the end
- **Cannot pass `.data()` to C APIs** (like `shm_open`, `open`, `fopen`) that expect null-terminated `const char*` — the C function won't know where the string ends
- To convert: construct a `std::string` from it and call `.c_str()`, or just use `const std::string&` / `const char*` as the parameter type when interfacing with C APIs

## Spin-Waiting in Low-Latency Systems

- **Spin-waiting** (busy-waiting): looping until a condition is met (`while (!ring.push(item)) {}`)
- Standard practice in low-latency systems — the moment a slot opens, you push immediately with zero delay
- Alternatives like `std::this_thread::yield()`, `sleep`, or condition variables add microseconds from context switches and kernel involvement
- Trade-off: burns 100% CPU on the spinning core. In production HFT, threads are pinned to dedicated cores so this is acceptable
- The spin should be rare if the ring buffer is sized correctly — it only happens when the buffer is genuinely full
