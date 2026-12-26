#include "Compiler.hpp"

#include <cstdint>
#include <format>
#include <memory>
#include <utility>
#include <vector>

#include <shaderc/env.h>
#include <shaderc/shaderc.h>
#include <shaderc/status.h>

namespace
{
    using namespace Aonir;

    constexpr const auto *entrypoint = "main";

    using ShadercResult = std::unique_ptr<shaderc_compilation_result, decltype([](shaderc_compilation_result *x) { shaderc_result_release(x); })>;

    auto GetShaderKind(ShaderType type) -> shaderc_shader_kind
    {
        switch (type)
        {
        case ShaderType::Vertex:
            return shaderc_vertex_shader;
        case ShaderType::Fragment:
            return shaderc_fragment_shader;
        default:
            throw ShadercException(std::format("Unknown shader type: {}", std::to_underlying(type)));
        }
    }
}

namespace Aonir
{
    auto ShadercCompilerDeleter::operator()(void *compiler) const -> void
    {
        shaderc_compiler_release(static_cast<shaderc_compiler *>(compiler));
    }

    auto ShadercOptionsDeleter::operator()(void *options) const -> void
    {
        shaderc_compile_options_release(static_cast<shaderc_compile_options *>(options));
    }

    VulkanCompiler::VulkanCompiler(ShadercCompiler compiler, ShadercOptions options):
        m_compiler(std::move(compiler)),
        m_options(std::move(options))
    {
    }

    auto VulkanCompiler::CompileGlslToSpirv(const GlslShader &shader) -> std::vector<std::uint32_t>
    {
        const auto result = ShadercResult(shaderc_compile_into_spv(
            static_cast<shaderc_compiler *>(m_compiler.get()),
            shader.code.data(),
            shader.code.size(),
            GetShaderKind(shader.type),
            shader.name,
            entrypoint,
            static_cast<shaderc_compile_options *>(m_options.get())));

        if (shaderc_result_get_compilation_status(result.get()) != shaderc_compilation_status_success)
        {
            const auto *message = shaderc_result_get_error_message(result.get());
            throw ShadercException(std::format("Cannot compile shader '{}': {}", shader.name, message));
        }

        const auto *data = reinterpret_cast<const std::uint32_t *>(shaderc_result_get_bytes(result.get()));
        const auto size = shaderc_result_get_length(result.get()) / 4;

        return {data, data + size};
    }

    auto CreateVulkanCompiler(const VulkanCompilerSettings &settings) -> VulkanCompiler
    {
        auto *compiler = shaderc_compiler_initialize();
        auto compilerHolder = ShadercCompiler(compiler);

        if (compiler == nullptr)
        {
            throw ShadercException("Cannot create shaderc compiler");
        }

        auto *options = shaderc_compile_options_initialize();
        auto optionsHolder = ShadercOptions(options);

        if (options == nullptr)
        {
            throw ShadercException("Cannot create shaderc options");
        }

        shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
        shaderc_compile_options_set_warnings_as_errors(options);

        if (settings.debug)
        {
            shaderc_compile_options_set_generate_debug_info(options);
            shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_zero);
        }
        else
        {
            shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);
        }

        return VulkanCompiler{std::move(compilerHolder), std::move(optionsHolder)};
    }
}
