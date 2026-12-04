#pragma once
#include <HUH/RHI/memory_allocator.h>
#include <HUH/enum_metadata.h>
#include "HUH/enum_define.h"
#include "HUH/event.h"
#include "HUH/hash.h"

typedef void* HANDLE;

namespace HUH::RHI {
enum class RenderApi { Vulkan, DX12, Unknown };

enum class Format {
    Unknown,
    R8G8B8A8_UNORM,
    R8G8B8A8_SRGB,
    B8G8R8A8_UNORM,
    B8G8R8A8_SRGB,
    // TODO: better names ?
    D32_FLOAT,
    D32_FLOAT_S8_UINT,
    D24_UNORM_S8_UINT,
};

// TODO what to do with this ??? dx12 no equivalent ??
enum class AccessType {
    Unknown = 0,
    IndexRead = 1 << 0,
    VertexAttributeRead = 1 << 1,
    UniformRead = 1 << 2,
    InputRead = 1 << 3,
    ShaderRead = 1 << 4,
    ShaderWrite = 1 << 5,
    ColorRead = 1 << 6,
    ColorWrite = 1 << 7,
    DepthStencilRead = 1 << 8,
    DepthStencilWrite = 1 << 9,
    TransferRead = 1 << 10,
    TransferWrite = 1 << 11,
    HostRead = 1 << 12,
    HostWrite = 1 << 13,
    MemoryRead = 1 << 14,
    MemoryWrite = 1 << 15,
};

enum class SyncType {
    GpuToGpu,
    GpuToCpu,
};

struct PlatformHandle {
    PlatformHandle() = default;

    PlatformHandle(const PlatformHandle&) = delete;
    PlatformHandle& operator=(const PlatformHandle&) = delete;

    PlatformHandle(PlatformHandle&& other) noexcept : Type(other.Type), Deleter(std::move(other.Deleter)) {
#if defined(_WIN32)
        Handle = other.Handle;
        other.Handle = nullptr;
#else
        Fd = other.Fd;
        other.Fd = -1;
#endif

        switch (Type) {
            case ResourceType::Allocation:
                Allocation = other.Allocation;
                other.Allocation = nullptr;
                break;

            case ResourceType::Fence:
                Fence = other.Fence;
                other.Fence = nullptr;
                break;
        }

        other.Type = ResourceType::Allocation;
        other.Allocation = nullptr;
        other.Deleter = {};
    }

    PlatformHandle& operator=(PlatformHandle&& other) noexcept {
        if (this == &other) {
            return *this;
        }

#if defined(_WIN32)
        Handle = other.Handle;
        other.Handle = nullptr;
#else
        Fd = other.Fd;
        other.Fd = -1;
#endif

        Type = other.Type;

        switch (Type) {
            case ResourceType::Allocation:
                Allocation = other.Allocation;
                other.Allocation = nullptr;
                break;

            case ResourceType::Fence:
                Fence = other.Fence;
                other.Fence = nullptr;
                break;
        }

        Deleter = std::move(other.Deleter);
        other.Deleter = {};

        other.Type = ResourceType::Allocation;
        other.Allocation = nullptr;

        return *this;
    }

    ~PlatformHandle() {
        if (Deleter) {
            Deleter.Execute(*this);
        }
    }
    enum class ResourceType {
        Allocation,
        Fence,
    };

    union {
        int Fd = -1;
        HANDLE Handle;
    };

    ResourceType Type = ResourceType::Allocation;

    union {
        HUH::RHI::MemoryAllocator::Allocation* Allocation = nullptr;
        HUH::RHI::Fence* Fence;
    };

    HUH::Event<void(PlatformHandle&)> Deleter;

    HUH_FORCE_INLINE bool operator==(const HUH::RHI::Fence* fence) const noexcept {
        if (Type == ResourceType::Fence) {
            if (Fence == fence) {
                return true;
            }
        }
        return false;
    }

    HUH_FORCE_INLINE bool operator==(const HUH::RHI::MemoryAllocator::Allocation* allocation) const noexcept {
        if (Type == ResourceType::Allocation) {
            if (Allocation == allocation) {
                return true;
            }
        }
        return false;
    }

    HUH_FORCE_INLINE PlatformHandle& operator=(HUH::RHI::Fence* fence) noexcept {
        if (*this == fence) {
            return *this;
        }
        Type = ResourceType::Fence;
        Fence = fence;
        return *this;
    }

    HUH_FORCE_INLINE PlatformHandle& operator=(HUH::RHI::MemoryAllocator::Allocation* allocation) noexcept {
        if (*this == allocation) {
            return *this;
        }
        Type = ResourceType::Allocation;
        Allocation = allocation;
        return *this;
    }

    HUH_FORCE_INLINE bool operator==(const PlatformHandle& other) const noexcept {
        if (Type != other.Type) {
            return false;
        }

        switch (Type) {
            case ResourceType::Allocation:
                return Allocation == other.Allocation;

            case ResourceType::Fence:
                return Fence == other.Fence;
        }

        return false;
    }

    HUH_FORCE_INLINE bool operator!=(const PlatformHandle& other) const noexcept { return !(*this == other); }

    HUH_NODISCARD HUH_FORCE_INLINE void* GetInternalPointer() const {
        switch (Type) {
            case ResourceType::Allocation:
                return Allocation;

            case ResourceType::Fence:
                return Fence;
            default:
                return nullptr;
        }
    }
};

HUH_CONSTEXPR_FORCE size_t Hash(const PlatformHandle& Handle, const size_t seed = 0) {
    return HUH::Hash(Handle.GetInternalPointer(), seed);
}

}// namespace HUH::RHI

HUH_ENUM_META_FULL(HUH::RHI::Format,
                   Unknown,
                   R8G8B8A8_UNORM,
                   R8G8B8A8_SRGB,
                   B8G8R8A8_UNORM,
                   B8G8R8A8_SRGB,
                   D32_FLOAT,
                   D32_FLOAT_S8_UINT,
                   D24_UNORM_S8_UINT)

HUH_ENUM_META_FULL(HUH::RHI::SyncType, GpuToGpu, GpuToCpu)

HUH_ENUM_META_FULL(HUH::RHI::AccessType,
                   Unknown,
                   IndexRead,
                   VertexAttributeRead,
                   UniformRead,
                   InputRead,
                   ShaderRead,
                   ShaderWrite,
                   ColorRead,
                   ColorWrite,
                   DepthStencilRead,
                   DepthStencilWrite,
                   TransferRead,
                   TransferWrite,
                   HostRead,
                   HostWrite,
                   MemoryRead,
                   MemoryWrite)

HUH_ENUM_META_FULL(HUH::RHI::PlatformHandle::ResourceType, Allocation, Fence)

HUH_ENUM_CLASS_EQUAL_OPERATOR(HUH::RHI::PlatformHandle::ResourceType)
HUH_ENUM_BIT_OPERATORS(HUH::RHI::PlatformHandle::ResourceType)

HUH_ENUM_CLASS_EQUAL_OPERATOR(HUH::RHI::AccessType)
HUH_ENUM_BIT_OPERATORS(HUH::RHI::AccessType)

HUH_ENUM_CLASS_EQUAL_OPERATOR(HUH::RHI::Format)
HUH_ENUM_BIT_OPERATORS(HUH::RHI::Format)
