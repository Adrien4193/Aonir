#include <array>
#include <format>
#include <print>
#include <utility>
#include <variant>

#include <Windows.h> // NOLINT(misc-include-cleaner)

#include <libloaderapi.h>
#include <windef.h>

#include <vulkan/vulkan_core.h>

#include <Aonir/Core/Utils/Exception.hpp>
#include <Aonir/Core/Utils/Logger.hpp>
#include <Aonir/Core/Utils/Overload.hpp>
#include <Aonir/Core/Window/Window.hpp>
#include <Aonir/Core/Window/WindowEvent.hpp>
#include <Aonir/Core/Window/WindowManager.hpp>

#include <Aonir/Platform/Win32/Utils/StringConversion.hpp>
#include <Aonir/Platform/Win32/Window/WindowFactory.hpp>

#include <Aonir/Vulkan/Core/Compiler.hpp>
#include <Aonir/Vulkan/Core/Device.hpp>
#include <Aonir/Vulkan/Core/Instance.hpp>

#include <Aonir/Vulkan/Platform/Win32/Surface.hpp>

using namespace Aonir;

// NOLINTBEGIN(readability-identifier-naming)

namespace std
{
    template<>
    struct formatter<Aonir::Key>
    {
        static constexpr auto parse(std::format_parse_context &ctx)
        {
            return ctx.begin();
        }

        static auto format(const Aonir::Key &key, std::format_context &ctx)
        {
            auto virtualKey = key.virtualKey.transform([](auto x) { return std::to_underlying(x); }).value_or(255);
            auto physicalKey = std::to_underlying(key.physicalKey);
            return std::format_to(ctx.out(), "({}, {})", virtualKey, physicalKey);
        }
    };
}

// NOLINTEND(readability-identifier-naming)

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main(int argc, const char **argv) -> int
{
    auto logger = Logger("Sandbox", LogLevel::Debug, [](const auto &x) { std::println("{}", FormatLogEntry(x)); });

    logger.Info("argc: {}", argc);

    for (auto i = 0; i < argc; ++i)
    {
        logger.Info("argv [{}]: {}", i, argv[i]);
    }

    auto *win32Instance = GetModuleHandleW(nullptr);
    const auto className = ToUtf16("Aonir");

    auto windowFactory = CreateWin32WindowFactory({
        .instance = win32Instance,
        .name = className.c_str(),
    });

    auto windows = WindowManager(std::move(windowFactory));

    auto window = windows.Add({
        .title = "Sandbox",
        .position = {.x = 1'000, .y = 500},
        .size = {.width = 1'000, .height = 500},
    });

    window.Show();

    const auto availableExtensions = GetAvailableVulkanExtensions();
    const auto availableLayers = GetAvailableVulkanValidationLayers();

    const auto extensions = std::array{
        vulkanDebugExtensionName,
        khronosSurfaceExtensionName,
        khronosWin32ExtensionName,
    };

    const auto layers = std::array{
        khronosValidationLayer,
    };

    auto instance = CreateVulkanInstance({
        .applicationName = "Sandbox",
        .applicationVersion = {.major = 1, .minor = 0, .patch = 0},
        .engineName = "Aonir",
        .engineVersion = {.major = 1, .minor = 0, .patch = 0},
        .extensions = extensions,
        .validationLayers = layers,
        .logger = &logger,
    });

    auto physicalDevices = instance.GetAvailablePhysicalDevices();
    auto physicalDevice = physicalDevices[0];

    const auto physicalDeviceProperties = physicalDevice.GetProperties();
    (void)physicalDeviceProperties;

    const auto queuePriority = 1.0F;

    const auto queue = VulkanQueueSettings{
        .family = 0,
        .priorities = {&queuePriority, 1},
    };

    const auto deviceExtensions = std::array{
        khronosSwapchainExtensionName,
    };

    auto device = physicalDevice.CreateDevice({
        .extensions = deviceExtensions,
        .queues = {&queue, 1},
        .features = VkPhysicalDeviceFeatures(),
    });

    const auto surface = CreateWin32VulkanSurface({
        .vulkanInstance = instance.GetHandle(),
        .win32Instance = win32Instance,
        .window = static_cast<HWND>(window.GetNativeWindow().ptr),
    });

    const auto supported = physicalDevice.IsSupported(queue.family, surface.get());

    if (!supported)
    {
        throw Exception("Surface not supported");
    }

    const auto surfaceProperties = physicalDevice.GetSurfaceProperties(surface.get());

    const auto swapchain = device.CreateSwapchain({
        .surface = surface.get(),
        .minImageCount = surfaceProperties.capabilities.minImageCount + 1,
        .imageFormat = surfaceProperties.formats[0],
        .imageExtent = surfaceProperties.capabilities.currentExtent,
        .imageLayersCount = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilies = {},
        .transform = surfaceProperties.capabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_MAILBOX_KHR,
        .clipped = true,
        .oldSwapchain = nullptr,
    });

    (void)swapchain;

    constexpr std::string_view code = R"(#version 450

layout(location = 0) out vec4 outColor;

void main() {
    outColor = vec4(1.0, 0.0, 0.0, 1.0);
})";

    auto compiler = CreateVulkanCompiler({.debug = false});

    const auto bytecode = compiler.CompileGlslToSpirv({
        .type = ShaderType::Fragment,
        .name = "test.frag",
        .code = code,
    });

    (void)bytecode;

    auto closed = false;

    while (!closed)
    {
        logger.Trace("Update");

        windows.Poll();

        auto handler = Overload{
            [&](const WindowError &) { logger.Error("WindowError"); },
            [&](const WindowRename &e) { logger.Info("WindowRename: {}", e.title); },
            [&](const WindowMove &e) { logger.Info("WindowMove: {} {}", e.position.x, e.position.y); },
            [&](const WindowResize &e) { logger.Info("WindowResize: {} {}", e.size.width, e.size.height); },
            [&](const WindowClose &) { closed = true; },
            [&](const KeyPress &e) { logger.Info("KeyPress: {}", e.key); },
            [&](const KeyRelease &e) { logger.Info("KeyRelease: {}", e.key); },
            [&](const KeyText &e) { logger.Info("Text input: {}", e.codepoint); },
            [&](const MouseButtonPress &e) { logger.Info("MouseButtonPress: {}", static_cast<int>(e.button)); },
            [&](const MouseButtonRelease &e) { logger.Info("MouseButtonRelease: {}", static_cast<int>(e.button)); },
            [&](const MouseMove &e) { logger.Info("MouseMove: {} {}", e.position.x, e.position.y); },
            [&](const MouseScroll &e) { logger.Info("MouseScroll: {} {}", e.delta.x, e.delta.y); },
        };

        for (const auto &e : window.GetEvents())
        {
            std::visit(handler, e);
        }
    }

    logger.Info("Window closed");
}
