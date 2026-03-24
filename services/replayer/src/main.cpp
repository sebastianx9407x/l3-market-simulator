#include <iostream>
#include <ipc_constants.hpp>
#include <messages.hpp>
#include <replayer.hpp>
#include <shared_memory_manager.hpp>
#include <spsc_ring_buffer.hpp>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "File path required for replayer" << '\n';
        return 1;
    }

    ipc::SharedMemoryManager sharedMemoryManager(
        ipc::REPLAYER_MATCHING_ENGINE_SHM,
        sizeof(ipc::SPSCRingBuffer<itch::ItchMessage, replay::RING_BUFFER_CAPACITY>),
        ipc::SharedMemoryMode::Producer
    );

    auto* ringBuffer =
        sharedMemoryManager.construct<ipc::SPSCRingBuffer<itch::ItchMessage, replay::RING_BUFFER_CAPACITY>>();

    replay::Replayer replayer(argv[1], *ringBuffer);
    replayer.run();
}
