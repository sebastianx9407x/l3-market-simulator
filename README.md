# L3 Market Simulator

Low-latency market matching simulator built in C++23, using real NASDAQ ITCH 5.0 data.

## Architecture

```
                                              ┌───────────────────────────┐
┌──────────────┐        SPSC                  │     MATCHING ENGINE       │
│   REPLAYER   │─────────────────────────────▶│                           │
│              │    (market data feed)         │  ┌─────────────────────┐  │
│ ┌──────────┐ │                              │  │    ORDER BOOK       │  │
│ │ File     │ │                              │  │  (one per symbol)   │  │
│ │ Reader   │ │                              │  │                     │  │
│ └────┬─────┘ │                              │  │  Asks: 150.05 x 200 │  │
│      ▼       │                              │  │       150.04 x 500 │  │
│ ┌──────────┐ │  ┌──────────┐    SPSC        │  │  ───────────────── │  │
│ │ ITCH     │ │  │ TRADER A │───────────────▶│  │  Bids: 150.03 x 300 │  │
│ │ Parser   │ │  └──────────┘ (submit orders)│  │       150.02 x 100 │  │
│ └──────────┘ │                              │  └─────────────────────┘  │
└──────────────┘  ┌──────────┐    SPSC        │                           │
                  │ TRADER B │───────────────▶│  Matches incoming orders  │
                  └──────────┘ (submit orders)│  against resting orders   │
                                              └───────────────────────────┘
```

### Components

| Component           | Responsibility                                                                                    |
| ------------------- | ------------------------------------------------------------------------------------------------- |
| **Replayer**        | Reads NASDAQ ITCH 5.0 binary data, parses each message, publishes to SPSC ring buffer.            |
| **Matching Engine** | Owns the canonical order book. Receives orders, matches against resting orders, sends back fills. |
| **Order Book**      | One per symbol. Maintains all resting bids and asks from all participants.                        |
| **Trader**          | Simulated participant. Tracks its own orders/positions, has read-only view of market data.        |

### IPC

All inter-process communication uses **shared memory SPSC (single-producer, single-consumer) lock-free ring buffers**. No syscalls in the hot path — just atomic index updates over `mmap`'d memory.

### Order Flow

```
Trader submits order (e.g. BUY 100 @ $150.03)
  │
  ▼
Matching Engine checks the order book:
  - Any asks ≤ $150.03?  → Fill (full or partial)
  - No match?            → Order rests on the book as a new bid
  │
  ▼
Matching Engine sends execution report back to trader
```

The replayer feeds real ITCH data into the matching engine to seed the book with realistic orders, simulating thousands of real NASDAQ participants.

## Build Plan

1. **ITCH parser** — parse binary ITCH 5.0 → print to terminal (validate parsing)
2. **Common message types** — shared struct library across all services
3. **SPSC ring buffer** — shared memory transport
4. **Replayer → ring buffer → consumer** — validate transport end-to-end
5. **Order Book** — build L3 book state from ITCH messages
6. **Matching Engine** — accept new orders, match against the book
7. **Gateway + simulated participants** — submit orders into the matching engine

## Tech

- **Language:** C++23
- **Build:** CMake
- **Data:** NASDAQ ITCH 5.0 (TotalView)

## References

- [NASDAQ ITCH 5.0 Specification](NQTVITCHSpecification.pdf) — message formats and field layouts
- [SPSC Ring Buffer Implementation](https://www.youtube.com/watch?v=K3P_Lmq6pw0) — lock-free queue design with cached cursor optimization
