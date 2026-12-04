#include <HUH/RHI/vulkan/Types/fence.h>

#include <HUH/RHI/vulkan/device.h>
#ifdef HUH_LINUX
#include <unistd.h>
#elifdef HUH_WIN
#endif
#undef max

namespace HUH::RHI {

bool VulkanFence::Wait() {

    return Wait(std::numeric_limits<Uint64>::max());
}

bool VulkanFence::Wait(const Uint64 timeout) {
    CreateFence(VK_FENCE_CREATE_SIGNALED_BIT);
    if (HUH::vkWaitForFences(*m_device, 1, &m_fence, VK_TRUE, timeout) != VK_SUCCESS) {
        HUH::vkResetFences(*m_device, 1, &m_fence);
        return false;
    }
    return true;
}

void VulkanFence::Reset() {
    if (m_fence) {
        HUH::vkResetFences(*m_device, 1, &m_fence);
    }
}
#ifdef HUH_USE_CUDA
PlatformHandle VulkanFence::GetPlatformHandle() {
    CreateSemaphore();
    PlatformHandle handle;
    handle = this;
    handle.Deleter.Bind([](PlatformHandle& Handle) {
#ifdef HUH_LINUX
        HUH_ILOG(LogVulkanRHI, "Destroying Memory Allocation FD: {}", Handle.Fd);
        close(Handle.Fd);
#elifdef HUH_WIN
#endif
    });
#if defined(HUH_LINUX)
    VkSemaphoreGetFdInfoKHR semaphoreGetFdInfo{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR,
        .semaphore = m_semaphore,
        .handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT,
    };
    HUH_VULKAN_ERR(vkGetSemaphoreFdKHR(*m_device, &semaphoreGetFdInfo, &handle.Fd)) {
        HUH_ELOG(LogVulkanRHI, "Error During Initialization of Semaphore FD {}", err)
    }
#elif defined(HUH_WIN)
#endif
    return handle;
}
#endif

VulkanFence::operator VkFence() {
    CreateFence(0);
    return m_fence;
}

VulkanFence::operator VkSemaphore() {
    CreateSemaphore();
    return m_semaphore;
}

void VulkanFence::CreateFence(VkFenceCreateFlags flags) {
    if (m_fence) {
        return;
    }
    VkFenceCreateInfo fenceCreateInfo{.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = flags};
    if (auto err = HUH::vkCreateFence(*m_device, &fenceCreateInfo, nullptr, &m_fence); err != VK_SUCCESS) {
        HUH_ELOG(LogVulkanRHI, "Vulkan Fence Creation Error: {}", err)
    }
    HUH_ILOG(LogVulkanRHI, "Fence Creation Successful")
}

void VulkanFence::CreateSemaphore() {
    if (m_semaphore) {
        return;
    }
    VkSemaphoreCreateInfo semaphoreCreateInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
#ifdef HUH_USE_CUDA
    VkExportSemaphoreCreateInfo exportInfo{.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO};
#if defined(HUH_LINUX)
    exportInfo.handleTypes = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;
#elif defined(HUH_WIN)
#endif
#endif
    semaphoreCreateInfo.pNext = &exportInfo;
    if (auto err = HUH::vkCreateSemaphore(*m_device, &semaphoreCreateInfo, nullptr, &m_semaphore); err != VK_SUCCESS) {
        HUH_ELOG(LogVulkanRHI, "Vulkan Semaphore Creation Error: {}", err)
    }
    HUH_ILOG(LogVulkanRHI, "Vulkan Semaphore Creation Successful")
}

VulkanFence::VulkanFence(class VulkanDevice* device) : Fence(), m_device(device) {
}

VulkanFence::~VulkanFence() {
    if (m_fence) {
        HUH::vkDestroyFence(*m_device, m_fence, nullptr);
    }
    if (m_semaphore) {
        HUH::vkDestroySemaphore(*m_device, m_semaphore, nullptr);
    }
    HUH_ILOG(LogVulkanRHI, "Fence Destroyed")
}

}// namespace HUH::RHI