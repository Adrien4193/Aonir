#include "Swapchain.hpp"

#include <vulkan/vulkan_core.h>

namespace Aonir
{
    VulkanSwapchain::VulkanSwapchain(VkDevice device, VkSwapchainKHR swapchain):
        m_handle(swapchain, Deleter{device})
    {
    }

    auto VulkanSwapchain::GetHandle() const -> VkSwapchainKHR
    {
        return m_handle.get();
    }
}
