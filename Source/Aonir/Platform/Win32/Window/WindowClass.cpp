#include "WindowClass.hpp"

#include <cassert>
#include <memory>
#include <utility>

#include <Windows.h> // NOLINT(misc-include-cleaner)

#include <WinUser.h>
#include <basetsd.h>
#include <minwindef.h>
#include <windef.h>
#include <winnt.h>

#include <Aonir/Core/Window/WindowEvent.hpp>

#include <Aonir/Platform/Win32/Utils/LastError.hpp>

#include "Window.hpp"
#include "WindowListener.hpp"

namespace
{
    using namespace Aonir;

    auto GetListener(HWND window) -> const WindowListener &
    {
        const auto data = GetWindowLongPtrW(window, GWLP_USERDATA);
        return *reinterpret_cast<const WindowListener *>(data); // NOLINT(performance-no-int-to-ptr)
    }

    auto SetListener(HWND window, LPARAM lparam) -> const WindowListener &
    {
        const auto &settings = *reinterpret_cast<CREATESTRUCT *>(lparam); // NOLINT(performance-no-int-to-ptr)

        const auto *data = settings.lpCreateParams;
        const auto ptr = reinterpret_cast<LONG_PTR>(data);

        SetWindowLongPtrW(window, GWLP_USERDATA, ptr);

        return *static_cast<const WindowListener *>(data);
    }

    auto CALLBACK ProcessMessage(HWND window, UINT type, WPARAM wparam, LPARAM lparam) -> LRESULT
    {
        const auto &listener = type == WM_CREATE ? SetListener(window, lparam) : GetListener(window);
        return ProcessWindowMessage(listener, window, type, wparam, lparam);
    }
}

namespace Aonir
{
    auto Win32WindowClass::Deleter::operator()(LPCWSTR className) const -> void
    {
        [[maybe_unused]] const auto success = UnregisterClassW(className, instance);
        assert(success == TRUE);
    }

    Win32WindowClass::Win32WindowClass(HINSTANCE instance, LPCWSTR className):
        m_className(className, Deleter{instance})
    {
    }

    auto Win32WindowClass::Instanciate(const Win32WindowSettings &settings, WindowListener listener) -> Win32Window
    {
        const auto x = static_cast<int>(settings.position.x);
        const auto y = static_cast<int>(settings.position.y);
        const auto width = static_cast<int>(settings.size.width);
        const auto height = static_cast<int>(settings.size.height);

        auto ptr = std::make_unique<WindowListener>(std::move(listener));

        auto *window = CreateWindowExW(
            settings.options,
            m_className.get(),
            settings.title,
            settings.style,
            x,
            y,
            width,
            height,
            settings.parent,
            settings.menu,
            m_className.get_deleter().instance,
            ptr.get());

        if (window == nullptr)
        {
            throw Win32LastError("Cannot create window");
        }

        return Win32Window(window, std::move(ptr));
    }

    auto CreateWin32WindowClass(const Win32WindowClassSettings &settings) -> Win32WindowClass
    {
        const auto success = SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        if (success != TRUE)
        {
            throw Win32LastError("Cannot set process DPI awareness");
        }

        auto *defaultCursor = LoadCursorW(nullptr, IDC_ARROW);

        if (defaultCursor == nullptr)
        {
            throw Win32LastError("Cannot create default cursor for window class");
        }

        const auto windowClass = WNDCLASSEXW{
            .cbSize = sizeof(WNDCLASSEXW),
            .style = 0,
            .lpfnWndProc = &ProcessMessage,
            .cbClsExtra = 0,
            .cbWndExtra = 0,
            .hInstance = settings.instance,
            .hIcon = nullptr,
            .hCursor = defaultCursor,
            .hbrBackground = nullptr,
            .lpszMenuName = nullptr,
            .lpszClassName = settings.name,
            .hIconSm = nullptr,
        };

        const auto atom = RegisterClassExW(&windowClass);

        if (atom == 0)
        {
            throw Win32LastError("Cannot create window class");
        }

        const auto *className = reinterpret_cast<const wchar_t *>(atom); // NOLINT(performance-no-int-to-ptr)

        return Win32WindowClass(settings.instance, className);
    }
}
