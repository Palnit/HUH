#pragma once

#include "HUH/RHI/Types/buffer.h"
#include "HUH/RHI/types.h"

#include <HUH/RHI/memory_allocator.h>
#include <HUH/RHI/vulkan/fwd.h>
#include <HUH/RHI/vulkan/vulkan_defines.h>
#include <map>

#include <HUH/types.h>

#include <HUH/Types/array.h>

namespace HUH::RHI {
class VulkanMemoryAllocator : public MemoryAllocator {
public:
    friend class VulkanDevice;
    void Destroy() override;
    bool Allocate(Buffer* buffer, Type type) override;
    bool Allocate(Image* buffer, Type type) override;
    bool Free(Buffer* buffer) override;
    bool Free(Image* buffer) override;

    struct Allocation : public MemoryAllocator::Allocation {
        friend class VulkanBuffer;
        VkDeviceMemory Memory = nullptr;

        MemoryBlock Allocate(Uint32 size, Uint32 alignment) override;
        ~Allocation() override;
        bool Free(MemoryBlock block) override;

        PlatformHandle GetPlatformHandle() override;

        std::vector<MemoryBlock> FreeBlocks;
        Uint32 FullSize = 0;
        VulkanMemoryAllocator* m_parent = nullptr;
    };

protected:
    explicit VulkanMemoryAllocator(VulkanDevice* m_device);
    ~VulkanMemoryAllocator() override;

    static VkMemoryPropertyFlags ConvertMemoryType(MemoryAllocator::Type type);
    HUH_NODISCARD Uint32 FindMemoryType(VkMemoryRequirements requirements, VkMemoryPropertyFlags properties) const;
    VulkanMemoryAllocator::Allocation* AddAllocation(Uint32 memoryTypeIndex, Uint32 size);
    VulkanDevice* m_device;
    std::map<Uint32, HUH::Array<Allocation*>> m_deviceMemoryTypeMap;
};
}// namespace HUH::RHI
