#pragma once

#include <cstddef>
#include <itch_parser.hpp>
#include <spsc_ring_buffer.hpp>

namespace replay {

inline constexpr std::size_t RING_BUFFER_CAPACITY = 1 << 16;

class Replayer {
  private:
    itch::ITCHParser                                              parser_;
    ipc::SPSCRingBuffer<itch::ItchMessage, RING_BUFFER_CAPACITY>& ring_;

  public:
    Replayer(const char* filePath, ipc::SPSCRingBuffer<itch::ItchMessage, RING_BUFFER_CAPACITY>& ring);
    ~Replayer() = default;

    Replayer(const Replayer&)            = delete;
    Replayer& operator=(const Replayer&) = delete;
    Replayer(Replayer&&)                 = delete;
    Replayer& operator=(Replayer&&)      = delete;

    void run();
};

} // namespace replay
