#pragma once

#include <HUH/RHI/device.h>
#include <HUH/Types/map.h>
#include <cuda_runtime.h>
#include <driver_types.h>

namespace HUH::Cuda {

template<typename T>
class UniquePtr {
public:
    UniquePtr() : m_ptr(nullptr) {}
    UniquePtr(T* ptr) : m_ptr(ptr) {}
    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;
    UniquePtr(UniquePtr&& other) noexcept {
        m_ptr = other.m_ptr;
        other.m_ptr = nullptr;
    }
    UniquePtr& operator=(UniquePtr&& other) noexcept {
        m_ptr = other.m_ptr;
        other.m_ptr = nullptr;
        return *this;
    }

    operator T*() const { return m_ptr; }
    T* Get() { return m_ptr; }
    T operator*() { return *m_ptr; }

    T* operator->() { return m_ptr; }
    T const* operator->() const { return m_ptr; }

    T** operator&() { return &m_ptr; }

    void Reset(T* ptr) {
        if (m_ptr) {
            cudaFree(m_ptr);
        }
        m_ptr = ptr;
    }

    T* Release() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }

    ~UniquePtr() {
        if (m_ptr) {
            cudaFree(m_ptr);
        }
    }

private:
    T* m_ptr = nullptr;
};

class HUH_CUDA_API MemoryAllocator {
public:
    HUH_NODISCARD void* MapRHIBuffer(HUH::RHI::Buffer* Buffer);

    struct Allocation {
        cudaExternalMemory_t ExternalMemory = nullptr;

        HUH_NODISCARD void* MapMemory(const HUH::RHI::Buffer::SharedMemoryInfo& Shm) const;
    };
    ~MemoryAllocator();

protected:
    HUH::Map<HUH::RHI::PlatformHandle, Allocation> m_allocations;
};

}// namespace HUH::Cuda
