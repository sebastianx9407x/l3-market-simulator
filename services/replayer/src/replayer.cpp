#include <replayer.hpp>

namespace replay {

Replayer::Replayer(const char* filePath, ipc::SPSCRingBuffer<itch::ItchMessage, RING_BUFFER_CAPACITY>& ring)
    : parser_(filePath), ring_(ring) {}

void Replayer::run() {
    while (auto message = parser_.next()) {
        while (!ring_.push(message.value())) {
            // Spin cycles
        };
    }
}

} // namespace replay
