#include <gtest/gtest.h>
#include <spsc_ring_buffer.hpp>

#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

// Trivially copyable test payload
struct Payload {
    uint64_t seq;
    uint32_t value;
};

// Alias for a small buffer used in most tests
using SmallRing = ipc::SPSCRingBuffer<Payload, 4>;

// ---- Capacity ----

TEST(SPSCRingBuffer, CapacityMatchesTemplate) {
    SmallRing ring;
    EXPECT_EQ(ring.capacity(), 4u);
}

// ---- Empty / Full on fresh buffer ----

TEST(SPSCRingBuffer, NewBufferIsEmpty) {
    SmallRing ring;
    EXPECT_TRUE(ring.empty());
    EXPECT_FALSE(ring.full());
}

// ---- Single push then pop ----

TEST(SPSCRingBuffer, PushThenPop) {
    SmallRing ring;
    Payload in{.seq = 1, .value = 42};

    ASSERT_TRUE(ring.push(in));
    EXPECT_FALSE(ring.empty());

    Payload out{};
    ASSERT_TRUE(ring.pop(out));
    EXPECT_EQ(out.seq, 1u);
    EXPECT_EQ(out.value, 42u);
    EXPECT_TRUE(ring.empty());
}

// ---- Pop on empty returns false ----

TEST(SPSCRingBuffer, PopOnEmptyReturnsFalse) {
    SmallRing ring;
    Payload out{};
    EXPECT_FALSE(ring.pop(out));
}

// ---- Fill to capacity ----
// Cursors grow forever so full = (push - pop) == N.
// All N slots are usable.

TEST(SPSCRingBuffer, FillToCapacity) {
    SmallRing ring;

    for (size_t i = 0; i < 4; ++i) {
        ASSERT_TRUE(ring.push({.seq = i, .value = 0}));
    }

    EXPECT_TRUE(ring.full());
}

// ---- Push on full returns false ----

TEST(SPSCRingBuffer, PushOnFullReturnsFalse) {
    SmallRing ring;

    for (size_t i = 0; i < 4; ++i) {
        ring.push({.seq = i, .value = 0});
    }

    EXPECT_FALSE(ring.push({.seq = 99, .value = 0}));
}

// ---- FIFO ordering ----

TEST(SPSCRingBuffer, FIFOOrdering) {
    ipc::SPSCRingBuffer<Payload, 8> ring;

    for (size_t i = 0; i < 8; ++i) {
        ASSERT_TRUE(ring.push({.seq = i, .value = static_cast<uint32_t>(i * 10)}));
    }

    for (size_t i = 0; i < 8; ++i) {
        Payload out{};
        ASSERT_TRUE(ring.pop(out));
        EXPECT_EQ(out.seq, i);
        EXPECT_EQ(out.value, static_cast<uint32_t>(i * 10));
    }
}

// ---- Wraparound ----
// Push and pop past the buffer boundary to verify index wrapping works.

TEST(SPSCRingBuffer, Wraparound) {
    SmallRing ring; // capacity 4

    for (size_t round = 0; round < 10; ++round) {
        Payload in{.seq = round, .value = static_cast<uint32_t>(round)};
        ASSERT_TRUE(ring.push(in));

        Payload out{};
        ASSERT_TRUE(ring.pop(out));
        EXPECT_EQ(out.seq, round);
    }
}

// ---- Burst wraparound ----
// Fill, drain, repeat — exercises the wrap boundary under load.

TEST(SPSCRingBuffer, BurstWraparound) {
    SmallRing ring;
    constexpr size_t kUsable = 4; // all N slots usable with cursor-difference design

    for (size_t round = 0; round < 5; ++round) {
        for (size_t i = 0; i < kUsable; ++i) {
            size_t seq = round * kUsable + i;
            ASSERT_TRUE(ring.push({.seq = seq, .value = 0}));
        }
        EXPECT_TRUE(ring.full());

        for (size_t i = 0; i < kUsable; ++i) {
            size_t expected_seq = round * kUsable + i;
            Payload out{};
            ASSERT_TRUE(ring.pop(out));
            EXPECT_EQ(out.seq, expected_seq);
        }
        EXPECT_TRUE(ring.empty());
    }
}

// ---- Concurrent producer/consumer ----
// The real test: one thread pushes, another pops, verify no data loss and FIFO order.

TEST(SPSCRingBuffer, ConcurrentProducerConsumer) {
    constexpr size_t kCount = 100'000;
    ipc::SPSCRingBuffer<uint64_t, 1024> ring;

    std::vector<uint64_t> received;
    received.reserve(kCount);

    // Consumer thread
    std::thread consumer([&] {
        uint64_t val{};
        while (received.size() < kCount) {
            if (ring.pop(val)) {
                received.push_back(val);
            }
        }
    });

    // Producer (this thread)
    for (uint64_t i = 0; i < kCount; ++i) {
        while (!ring.push(i)) {
            // spin until slot available
        }
    }

    consumer.join();

    // Verify count and ordering
    ASSERT_EQ(received.size(), kCount);
    for (size_t i = 0; i < kCount; ++i) {
        EXPECT_EQ(received[i], static_cast<uint64_t>(i)) << "Mismatch at index " << i;
    }
}

// ---- Concurrent with large payloads ----
// Ensures larger structs are copied correctly (no torn reads).

TEST(SPSCRingBuffer, ConcurrentLargePayload) {
    struct BigPayload {
        uint64_t a;
        uint64_t b;
        uint64_t c;
        uint64_t d;
    };

    constexpr size_t kCount = 50'000;
    ipc::SPSCRingBuffer<BigPayload, 512> ring;

    std::vector<BigPayload> received;
    received.reserve(kCount);

    std::thread consumer([&] {
        BigPayload val{};
        while (received.size() < kCount) {
            if (ring.pop(val)) {
                received.push_back(val);
            }
        }
    });

    for (uint64_t i = 0; i < kCount; ++i) {
        BigPayload p{.a = i, .b = i * 2, .c = i * 3, .d = i * 4};
        while (!ring.push(p)) {
        }
    }

    consumer.join();

    ASSERT_EQ(received.size(), kCount);
    for (size_t i = 0; i < kCount; ++i) {
        uint64_t expected = static_cast<uint64_t>(i);
        EXPECT_EQ(received[i].a, expected);
        EXPECT_EQ(received[i].b, expected * 2);
        EXPECT_EQ(received[i].c, expected * 3);
        EXPECT_EQ(received[i].d, expected * 4);
    }
}
