#pragma once

#include <HUH/RHI/fwd.h>
#include <HUH/enum_define.h>

namespace HUH::RHI {
class HUH_RHI_API MemoryAllocator {
public:
    friend class Device;
    enum Type {
        UNKNOWN = 0,
        Device = 1 << 0,
        Host = 1 << 1,
        TransferSrc = 1 << 2,
        TransferDst = 1 << 3,
    };
    virtual bool Allocate(Buffer* buffer, Type type) = 0;
    virtual bool Allocate(Image* buffer, Type type) = 0;
    virtual bool Free(Buffer* buffer) = 0;
    virtual bool Free(Image* buffer) = 0;
    virtual void Destroy() = 0;

    struct MemoryBlock {
        Uint32 Offset = 0;
        Uint32 Size = 0;
    };

    struct Allocation {
        virtual MemoryBlock Allocate(Uint32 size, Uint32 alignment) = 0;
        virtual bool Free(MemoryBlock block) = 0;
        virtual ~Allocation() = default;

        virtual PlatformHandle GetPlatformHandle() = 0;
    };

protected:
    MemoryAllocator() = default;
    virtual ~MemoryAllocator() = default;
};

std::string HUH_RHI_API ToString(RHI::MemoryAllocator::Type);
}// namespace HUH::RHI

HUH_ENUM_BIT_OPERATORS(HUH::RHI::MemoryAllocator::Type);
