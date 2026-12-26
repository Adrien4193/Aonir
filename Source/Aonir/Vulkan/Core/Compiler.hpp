#pragma once

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include <Aonir/Core/Utils/Exception.hpp>

namespace Aonir
{
    class ShadercException : public Exception
    {
    public:
        using Exception::Exception;
    };

    enum class ShaderType : std::uint8_t
    {
        Vertex,
        Fragment,
    };

    struct GlslShader
    {
        ShaderType type;
        const char *name;
        std::string_view code;
    };

    struct ShadercCompilerDeleter
    {
        AONIR_VULKAN_API auto operator()(void *compiler) const -> void;
    };

    using ShadercCompiler = std::unique_ptr<void, ShadercCompilerDeleter>;

    struct ShadercOptionsDeleter
    {
        AONIR_VULKAN_API auto operator()(void *options) const -> void;
    };

    using ShadercOptions = std::unique_ptr<void, ShadercOptionsDeleter>;

    class VulkanCompiler
    {
    private:
        ShadercCompiler m_compiler;
        ShadercOptions m_options;

    public:
        AONIR_VULKAN_API explicit VulkanCompiler(ShadercCompiler compiler, ShadercOptions options);

        [[nodiscard]] AONIR_VULKAN_API auto CompileGlslToSpirv(const GlslShader &shader) -> std::vector<std::uint32_t>;
    };

    struct VulkanCompilerSettings
    {
        bool debug;
    };

    [[nodiscard]] AONIR_VULKAN_API auto CreateVulkanCompiler(const VulkanCompilerSettings &settings) -> VulkanCompiler;
}
