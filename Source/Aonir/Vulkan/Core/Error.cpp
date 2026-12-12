#include "Error.hpp"

#include <format>
#include <string>
#include <string_view>
#include <utility>

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan_core.h>

#include <Aonir/Core/Utils/Exception.hpp>

namespace Aonir
{
    VulkanException::VulkanException(std::string message, VkResult result):
        Exception(std::move(message)),
        m_result(result)
    {
    }

    auto VulkanException::GetResult() const -> VkResult
    {
        return m_result;
    }

    auto ThrowIfVulkanError(std::string_view message, VkResult result) -> void
    {
        if (result == VK_SUCCESS)
        {
            return;
        }

        auto error = std::format("Vulkan error: {} ({})", message, string_VkResult(result));
        throw VulkanException(std::move(error), result);
    }
}
