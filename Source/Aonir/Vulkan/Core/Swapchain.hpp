#pragma once

#include <memory>
#include <type_traits>

#include <vulkan/vulkan_core.h>

namespace Aonir
{
    class VulkanSwapchain
    {
    private:
        struct Deleter
        {
            VkDevice device;

            auto operator()(VkSwapchainKHR swapchain) const
            {
                vkDestroySwapchainKHR(device, swapchain, nullptr);
            }
        };

        std::unique_ptr<std::remove_pointer_t<VkSwapchainKHR>, Deleter> m_handle;

    public:
        AONIR_VULKAN_API explicit VulkanSwapchain(VkDevice device, VkSwapchainKHR swapchain);

        [[nodiscard]] AONIR_VULKAN_API auto GetHandle() const -> VkSwapchainKHR;
    };
}
