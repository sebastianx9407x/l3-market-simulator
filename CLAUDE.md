# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

```bash
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
```

The compile_commands.json export enables clangd LSP support.

To run the replayer:
```bash
./build/replayer
```

Tests use Google Test (fetched via CMake FetchContent). Run with `ctest --test-dir build --output-on-failure`.
Tests live in `common/tests/` for shared components and `services/<service>/tests/` for service-specific tests.

## Architecture

L3 market simulator using real NASDAQ ITCH 5.0 data. All services communicate via shared memory SPSC (single-producer, single-consumer) lock-free ring buffers — no syscalls in the hot path.

**Services:**
- **Replayer** (`services/replayer/`) — reads ITCH 5.0 binary, parses messages, publishes to ring buffer. Acts as the market data feed, simulating thousands of real NASDAQ participants.
- **Matching Engine** (planned) — owns the canonical order book (one per symbol). Receives orders, matches against resting orders, sends execution reports.
- **Traders** (planned) — simulated participants that submit orders to the matching engine.

**Data flow:** Replayer → SPSC → Matching Engine ← SPSC ← Traders

**Data:** Real NASDAQ ITCH 5.0 TotalView file lives in `services/replayer/data/itch/` (gitignored).

## Claude Code Rules

- Skeleton code (struct/class declarations, empty bodies, TODOs) is allowed — no logical implementations.
- Struct field layouts, method signatures, and member fields may be added.
- Use existing type aliases for fields when one exists.
- Constructing ItchMessage structs from raw bytes (designated initializers in parser switch cases) is allowed.
- **Test cases:** Claude implements full test logic (assertions, setup, teardown). Tests are the exception to the "no implementations" rule.
- **Error checks:** Claude may implement error-checking logic (syscall return value checks, throwing on failure, cleanup on error paths).

## C++ Conventions

- **Standard:** C++23 — use modern features (std::expected, std::span, constexpr, concepts, etc.)
- **Format:** LLVM-based, 4-space indent, no tabs (`.clang-format`)
- **Layout per service:** headers in `include/`, implementations in `src/`, tests in `tests/`
- **Build:** CMake 3.24+, root CMakeLists.txt adds each service as a subdirectory

## Build Plan (current phase: 5)

1. ~~ITCH parser — parse binary → print to terminal~~ ✅
2. ~~Common message types — shared struct library~~ ✅
3. ~~SPSC ring buffer — shared memory transport~~ ✅
4. ~~Replayer → shared memory ring buffer (producer side)~~ ✅
5. Matching Engine — consumer of replayer ring buffer, order matching logic
6. Order Book — L3 book state from ITCH messages (owned by matching engine)
7. Gateway + simulated participants
