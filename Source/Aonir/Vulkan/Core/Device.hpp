#pragma once

#include <memory>
#include <span>
#include <type_traits>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace Aonir
{
    constexpr const auto *khronosSwapchainExtensionName = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

    struct VulkanQueueSettings
    {
        std::uint32_t family;
        std::span<const float> priorities;
    };

    struct VulkanDeviceSettings
    {
        std::span<const char *const> extensions;
        std::span<const VulkanQueueSettings> queues;
        VkPhysicalDeviceFeatures features;
    };

    struct VulkanSwapchainSettings
    {
        VkSurfaceKHR surface;
        std::uint32_t minImageCount;
        VkSurfaceFormatKHR imageFormat;
        VkExtent2D imageExtent;
        std::uint32_t imageLayersCount;
        VkImageUsageFlags imageUsage;
        VkSharingMode imageSharingMode;
        std::span<const std::uint32_t> queueFamilies;
        VkSurfaceTransformFlagBitsKHR transform;
        VkCompositeAlphaFlagBitsKHR compositeAlpha;
        VkPresentModeKHR presentMode;
        bool clipped;
        VkSwapchainKHR oldSwapchain;
    };

    struct VulkanSwapchainDeleter
    {
        VkDevice device;

        auto operator()(VkSwapchainKHR swapchain) const
        {
            vkDestroySwapchainKHR(device, swapchain, nullptr);
        }
    };

    using VulkanSwapchain = std::unique_ptr<std::remove_pointer_t<VkSwapchainKHR>, VulkanSwapchainDeleter>;

    struct VulkanImageViewSettings
    {
        VkImage image;
        VkImageViewType type;
        VkFormat format;
        VkComponentMapping components;
        VkImageSubresourceRange subresource;
    };

    struct VulkanImageViewDeleter
    {
        VkDevice device;

        auto operator()(VkImageView view) const
        {
            vkDestroyImageView(device, view, nullptr);
        }
    };

    using VulkanImageView = std::unique_ptr<std::remove_pointer_t<VkImageView>, VulkanImageViewDeleter>;

    class VulkanDevice
    {
    private:
        std::unique_ptr<std::remove_pointer_t<VkDevice>, decltype([](VkDevice device) { vkDestroyDevice(device, nullptr); })> m_handle;

    public:
        AONIR_VULKAN_API explicit VulkanDevice(VkDevice handle);

        [[nodiscard]] AONIR_VULKAN_API auto GetHandle() const -> VkDevice;
        [[nodiscard]] AONIR_VULKAN_API auto GetQueue(std::uint32_t family, std::uint32_t index) const -> VkQueue;
        [[nodiscard]] AONIR_VULKAN_API auto CreateSwapchain(const VulkanSwapchainSettings &settings) -> VulkanSwapchain;
        [[nodiscard]] AONIR_VULKAN_API auto GetImages(VkSwapchainKHR swapchain) -> std::vector<VkImage>;
        [[nodiscard]] AONIR_VULKAN_API auto CreateImageView(const VulkanImageViewSettings &settings) -> VulkanImageView;
    };

    struct VulkanPhysicalDeviceProperties
    {
        std::vector<VkExtensionProperties> availableExtensions;
        VkPhysicalDeviceProperties properties;
        std::vector<VkQueueFamilyProperties> queueFamilies;
    };

    struct VulkanSurfaceProperties
    {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    struct VulkanSurfaceDeleter
    {
        VkInstance instance;

        auto operator()(VkSurfaceKHR surface) const
        {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
    };

    using VulkanSurface = std::unique_ptr<std::remove_pointer_t<VkSurfaceKHR>, VulkanSurfaceDeleter>;

    class VulkanPhysicalDevice
    {
    private:
        VkPhysicalDevice m_handle;

    public:
        AONIR_VULKAN_API explicit VulkanPhysicalDevice(VkPhysicalDevice handle);

        [[nodiscard]] AONIR_VULKAN_API auto GetHandle() const -> VkPhysicalDevice;
        [[nodiscard]] AONIR_VULKAN_API auto GetProperties() const -> VulkanPhysicalDeviceProperties;
        [[nodiscard]] AONIR_VULKAN_API auto IsSupported(std::uint32_t queueFamily, VkSurfaceKHR surface) const -> bool;
        [[nodiscard]] AONIR_VULKAN_API auto GetSurfaceProperties(VkSurfaceKHR surface) const -> VulkanSurfaceProperties;
        [[nodiscard]] AONIR_VULKAN_API auto CreateDevice(const VulkanDeviceSettings &settings) -> VulkanDevice;
    };
}
