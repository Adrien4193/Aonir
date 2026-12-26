#pragma once

#include <vulkan/vulkan_core.h>

#include <Aonir/Core/Utils/Exception.hpp>

namespace Aonir
{
    class VulkanException : public Exception
    {
    private:
        VkResult m_result;

    public:
        AONIR_VULKAN_API explicit VulkanException(std::string message, VkResult result);

        [[nodiscard]] AONIR_VULKAN_API auto GetResult() const -> VkResult;
    };

    AONIR_VULKAN_API auto ThrowIfVulkanError(const char *message, VkResult result) -> void;
}
