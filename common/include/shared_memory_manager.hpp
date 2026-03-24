#pragma once

#include <cstddef>
#include <fcntl.h>
#include <new>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

namespace ipc {

enum class SharedMemoryMode {
    Producer, // Producer: shm_open with O_CREAT, ftruncate, placement new
    Consumer, // Consumer: shm_open existing region, no construction
};

class SharedMemoryManager {
  private:
    int         fileDescriptor_;
    void*       mappedPtr_;
    std::size_t size_;
    std::string name_;
    bool        owner_;

  public:
    SharedMemoryManager(const std::string& name, std::size_t size, SharedMemoryMode mode)
        : size_(size), name_(name), owner_(mode == SharedMemoryMode::Producer) {
        if (owner_) {
            shm_unlink(name_.c_str());
            fileDescriptor_ = shm_open(name_.c_str(), O_CREAT | O_RDWR, 0666);
        } else {
            fileDescriptor_ = shm_open(name_.c_str(), O_RDWR, 0);
        }
        if (fileDescriptor_ == -1) {
            throw std::runtime_error("SharedMemoryManager: shm_open failed");
        }

        if (owner_ && ftruncate(fileDescriptor_, static_cast<off_t>(size)) == -1) {
            close(fileDescriptor_);
            throw std::runtime_error("SharedMemoryManager: ftruncate failed");
        }

        mappedPtr_ = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fileDescriptor_, 0);
        if (mappedPtr_ == MAP_FAILED) {
            close(fileDescriptor_);
            throw std::runtime_error("SharedMemoryManager: mmap failed");
        }
    }
    ~SharedMemoryManager() {
        if (mappedPtr_ != MAP_FAILED) {
            munmap(mappedPtr_, size_);
        }
        if (fileDescriptor_ != -1) {
            close(fileDescriptor_);
        }
        if (owner_) {
            shm_unlink(name_.c_str());
        }
    }

    SharedMemoryManager(const SharedMemoryManager&)            = delete;
    SharedMemoryManager& operator=(const SharedMemoryManager&) = delete;
    SharedMemoryManager(SharedMemoryManager&&)                 = delete;
    SharedMemoryManager& operator=(SharedMemoryManager&&)      = delete;

    void* data() { return mappedPtr_; };

    template <typename T, typename... Args>
    T* construct(Args&&... args) {
        return new (mappedPtr_) T(std::forward<Args>(args)...);
    }

    template <typename T>
    T* get() {
        return static_cast<T*>(mappedPtr_);
    }

};

} // namespace ipc
