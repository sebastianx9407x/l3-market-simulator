#include <gtest/gtest.h>
#include <shared_memory_manager.hpp>

#include <cstdint>
#include <sys/mman.h>

constexpr const char* TEST_SHM_NAME = "/test_shm";

// ---- Basic create and destroy ----

TEST(SharedMemoryManager, CreateAndDestroy) {
    ipc::SharedMemoryManager shm(TEST_SHM_NAME, 4096, ipc::SharedMemoryMode::Producer);
    EXPECT_NE(shm.data(), nullptr);
    EXPECT_NE(shm.data(), MAP_FAILED);
}

// ---- Construct and retrieve a trivial type ----

TEST(SharedMemoryManager, ConstructAndGet) {
    ipc::SharedMemoryManager shm(TEST_SHM_NAME, sizeof(uint64_t), ipc::SharedMemoryMode::Producer);

    auto* val = shm.construct<uint64_t>(42);
    EXPECT_EQ(*val, 42u);

    auto* retrieved = shm.get<uint64_t>();
    EXPECT_EQ(*retrieved, 42u);
}

// ---- Producer writes, consumer reads via separate manager ----

TEST(SharedMemoryManager, ProducerConsumerRoundTrip) {
    struct Payload {
        uint64_t seq;
        uint32_t value;
    };

    constexpr std::size_t size = sizeof(Payload) * 4;

    ipc::SharedMemoryManager producer(TEST_SHM_NAME, size, ipc::SharedMemoryMode::Producer);

    auto* arr = static_cast<Payload*>(producer.data());
    arr[0] = {.seq = 0, .value = 100};
    arr[1] = {.seq = 1, .value = 200};
    arr[2] = {.seq = 2, .value = 300};
    arr[3] = {.seq = 3, .value = 400};

    ipc::SharedMemoryManager consumer(TEST_SHM_NAME, size, ipc::SharedMemoryMode::Consumer);

    auto* read = static_cast<Payload*>(consumer.data());
    EXPECT_EQ(read[0].seq, 0u);
    EXPECT_EQ(read[0].value, 100u);
    EXPECT_EQ(read[1].seq, 1u);
    EXPECT_EQ(read[1].value, 200u);
    EXPECT_EQ(read[2].seq, 2u);
    EXPECT_EQ(read[2].value, 300u);
    EXPECT_EQ(read[3].seq, 3u);
    EXPECT_EQ(read[3].value, 400u);
}

// ---- Consumer fails when no shared memory exists ----

TEST(SharedMemoryManager, ConsumerFailsWithoutProducer) {
    shm_unlink(TEST_SHM_NAME);
    EXPECT_THROW(
        ipc::SharedMemoryManager(TEST_SHM_NAME, 4096, ipc::SharedMemoryMode::Consumer),
        std::runtime_error
    );
}
