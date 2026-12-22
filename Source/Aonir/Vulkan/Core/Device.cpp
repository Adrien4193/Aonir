#include "Device.hpp"

#include <cstdint>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

#include <vulkan/vulkan_core.h>

#include <Aonir/Core/Renderer/GpuDevice.hpp>

#include "Error.hpp"

namespace
{
    using namespace Aonir;

    auto GetAdapterType(VkPhysicalDeviceType type) -> std::optional<GpuAdapterType>
    {
        switch (type)
        {
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            return GpuAdapterType::IntegratedGpu;
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            return GpuAdapterType::DiscreteGpu;
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
            return GpuAdapterType::VirtualGpu;
        case VK_PHYSICAL_DEVICE_TYPE_CPU:
            return GpuAdapterType::Cpu;
        default:
            return std::nullopt;
        }
    }
}

namespace Aonir
{
    VulkanDevice::VulkanDevice(VkDevice handle):
        m_handle(handle)
    {
    }

    auto VulkanDevice::GetHandle() const -> VkDevice
    {
        return m_handle.get();
    }

    auto VulkanDevice::GetQueue(std::uint32_t family, std::uint32_t index) const -> VkQueue
    {
        auto *queue = VkQueue();
        vkGetDeviceQueue(m_handle.get(), family, index, &queue);
        return queue;
    }

    auto VulkanDevice::CreateSwapchain(const VulkanSwapchainSettings &settings) -> VulkanSwapchain
    {
        const auto createInfo = VkSwapchainCreateInfoKHR{
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .pNext = nullptr,
            .flags = 0,
            .surface = settings.surface,
            .minImageCount = settings.minImageCount,
            .imageFormat = settings.imageFormat.format,
            .imageColorSpace = settings.imageFormat.colorSpace,
            .imageExtent = settings.imageExtent,
            .imageArrayLayers = settings.imageLayersCount,
            .imageUsage = settings.imageUsage,
            .imageSharingMode = settings.imageSharingMode,
            .queueFamilyIndexCount = static_cast<std::uint32_t>(settings.queueFamilies.size()),
            .pQueueFamilyIndices = settings.queueFamilies.data(),
            .preTransform = settings.transform,
            .compositeAlpha = settings.compositeAlpha,
            .presentMode = settings.presentMode,
            .clipped = settings.clipped ? VK_TRUE : VK_FALSE,
            .oldSwapchain = settings.oldSwapchain,
        };

        auto *swapchain = VkSwapchainKHR();
        const auto result = vkCreateSwapchainKHR(m_handle.get(), &createInfo, nullptr, &swapchain);
        ThrowIfVulkanError("Cannot create swapchain", result);

        return VulkanSwapchain(swapchain, {m_handle.get()});
    }

    auto VulkanDevice::GetImages(VkSwapchainKHR swapchain) -> std::vector<VkImage>
    {
        auto imageCount = std::uint32_t();
        auto result = vkGetSwapchainImagesKHR(m_handle.get(), swapchain, &imageCount, nullptr);
        ThrowIfVulkanError("Cannot get number of swapchain images", result);

        auto images = std::vector<VkImage>(imageCount);
        result = vkGetSwapchainImagesKHR(m_handle.get(), swapchain, &imageCount, images.data());
        ThrowIfVulkanError("Cannot get swapchain images", result);

        return images;
    }

    auto VulkanDevice::CreateImageView(const VulkanImageViewSettings &settings) -> VulkanImageView
    {
        const auto createInfo = VkImageViewCreateInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = settings.image,
            .viewType = settings.type,
            .format = settings.format,
            .components = settings.components,
            .subresourceRange = settings.subresource,
        };

        auto *view = VkImageView();
        const auto result = vkCreateImageView(m_handle.get(), &createInfo, nullptr, &view);
        ThrowIfVulkanError("Cannot create image view", result);

        return VulkanImageView(view, {m_handle.get()});
    }

    VulkanPhysicalDevice::VulkanPhysicalDevice(VkPhysicalDevice handle):
        m_handle(handle)
    {
    }

    auto VulkanPhysicalDevice::GetHandle() const -> VkPhysicalDevice
    {
        return m_handle;
    }

    auto VulkanPhysicalDevice::GetProperties() const -> VulkanPhysicalDeviceProperties
    {
        auto extensionCount = std::uint32_t();
        auto result = vkEnumerateDeviceExtensionProperties(m_handle, nullptr, &extensionCount, nullptr);
        ThrowIfVulkanError("Cannot get number of available physical device extensions", result);

        auto availableExtensions = std::vector<VkExtensionProperties>(extensionCount);
        result = vkEnumerateDeviceExtensionProperties(m_handle, nullptr, &extensionCount, availableExtensions.data());
        ThrowIfVulkanError("Cannot enumerate available physical device extensions", result);

        auto properties = VkPhysicalDeviceProperties();
        vkGetPhysicalDeviceProperties(m_handle, &properties);

        auto queueFamilyCount = std::uint32_t();
        vkGetPhysicalDeviceQueueFamilyProperties(m_handle, &queueFamilyCount, nullptr);

        auto queueFamilies = std::vector<VkQueueFamilyProperties>(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(m_handle, &queueFamilyCount, queueFamilies.data());

        return {
            .availableExtensions = availableExtensions,
            .properties = properties,
            .queueFamilies = std::move(queueFamilies),
        };
    }

    auto VulkanPhysicalDevice::IsSupported(std::uint32_t queueFamily, VkSurfaceKHR surface) const -> bool
    {
        auto supported = VkBool32();

        const auto result = vkGetPhysicalDeviceSurfaceSupportKHR(m_handle, queueFamily, surface, &supported);
        ThrowIfVulkanError("Cannot get surface support", result);

        return supported == VK_TRUE;
    }

    auto VulkanPhysicalDevice::GetSurfaceProperties(VkSurfaceKHR surface) const -> VulkanSurfaceProperties
    {
        auto capabilities = VkSurfaceCapabilitiesKHR();
        auto result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_handle, surface, &capabilities);
        ThrowIfVulkanError("Cannot get surface capabilities", result);

        auto formatCount = std::uint32_t();
        result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_handle, surface, &formatCount, nullptr);
        ThrowIfVulkanError("Cannot get number of surface formats", result);

        auto formats = std::vector<VkSurfaceFormatKHR>(formatCount);
        result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_handle, surface, &formatCount, formats.data());
        ThrowIfVulkanError("Cannot get available surface formats", result);

        auto presentModeCount = std::uint32_t();
        result = vkGetPhysicalDeviceSurfacePresentModesKHR(m_handle, surface, &presentModeCount, nullptr);
        ThrowIfVulkanError("Cannot get number of surface present modes", result);

        auto presentModes = std::vector<VkPresentModeKHR>(presentModeCount);
        result = vkGetPhysicalDeviceSurfacePresentModesKHR(m_handle, surface, &presentModeCount, presentModes.data());
        ThrowIfVulkanError("Cannot get available surface present mode", result);

        return {
            .capabilities = capabilities,
            .formats = std::move(formats),
            .presentModes = std::move(presentModes),
        };
    }

    auto VulkanPhysicalDevice::CreateDevice(const VulkanDeviceSettings &settings) -> VulkanDevice
    {
        const auto toCreateInfo = [](const auto &x)
        {
            return VkDeviceQueueCreateInfo{
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .queueFamilyIndex = x.family,
                .queueCount = static_cast<std::uint32_t>(x.priorities.size()),
                .pQueuePriorities = x.priorities.data(),
            };
        };

        const auto queues = settings.queues | std::views::transform(toCreateInfo) | std::ranges::to<std::vector>();

        const auto deviceInfo = VkDeviceCreateInfo{
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .queueCreateInfoCount = static_cast<std::uint32_t>(queues.size()),
            .pQueueCreateInfos = queues.data(),
            .enabledLayerCount = 0,
            .ppEnabledLayerNames = nullptr,
            .enabledExtensionCount = static_cast<std::uint32_t>(settings.extensions.size()),
            .ppEnabledExtensionNames = settings.extensions.data(),
            .pEnabledFeatures = &settings.features,
        };

        auto *device = VkDevice();
        const auto result = vkCreateDevice(m_handle, &deviceInfo, nullptr, &device);
        ThrowIfVulkanError("Cannot create logical device", result);

        return VulkanDevice{device};
    }
}
