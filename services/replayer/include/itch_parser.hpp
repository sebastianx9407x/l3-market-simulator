#pragma once

#include <cstddef>
#include <cstdint>
#include <messages.hpp>
#include <optional>

namespace itch {

class ITCHParser {
  private:
    int            fileDescriptor_;
    size_t         fileSize_;
    const uint8_t* itchData_;
    size_t         itchOffset_;

  public:
    ITCHParser(const char* filePath);
    ~ITCHParser();

    ITCHParser(const ITCHParser&)            = delete;
    ITCHParser& operator=(const ITCHParser&) = delete;
    ITCHParser(ITCHParser&&)                 = delete;
    ITCHParser& operator=(ITCHParser&&)      = delete;

    std::optional<ItchMessage> next();
};

} // namespace itch
