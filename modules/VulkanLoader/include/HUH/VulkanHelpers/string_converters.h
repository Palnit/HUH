#pragma once
#include <HUH/definitions.h>
#include <HUH/enum_define.h>
#include <HUH/vulkan_loader.h>
#include <format>
#include <string>

HUH_VULKANLOADER_API std::string ToString(VkResult inEnum);

HUH_VULKANLOADER_API std::string ToString(VkFormat inEnum);

HUH_VULKANLOADER_API std::string ToString(VkShaderStageFlagBits inEnum);

#if defined(VK_KHR_surface)
HUH_VULKANLOADER_API std::string ToString(VkColorSpaceKHR inEnum);
HUH_VULKANLOADER_API std::string ToString(VkPresentModeKHR inEnum);
#endif

#if defined(VK_KHR_surface)

#endif
