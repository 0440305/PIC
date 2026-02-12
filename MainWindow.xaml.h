#pragma once

#include "MainWindow.g.h"
#include <chrono>
#include<ctime>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include<string>
#include<algorithm>
#include<sstream>
#include <stdexcept>
#include "MSVS.h"
#include "json.hpp"
#pragma comment(lib, "Bcrypt.lib")

//#define _ALPHA_

using json = nlohmann::json;

#ifndef __IWindowNative_INTERFACE_DEFINED__
#define __IWindowNative_INTERFACE_DEFINED__


#include <Unknwn.h>
#include <MainWindow.g.h>
struct __declspec(uuid("6d5140c1-7436-11ce-8034-00aa006009fa")) IWindowNative : ::IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE get_WindowHandle(
        HWND* hwnd) = 0;
};
#endif

inline HWND GetMainWindowHwnd(winrt::Microsoft::UI::Xaml::Window const& window)
{
    HWND hwnd = nullptr;
    winrt::check_hresult(window.as<::IWindowNative>()->get_WindowHandle(&hwnd));
    return hwnd;
}

namespace winrt::PIC::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        Microsoft::UI::Xaml::DispatcherTimer startSpalashStoryboardTimer;
        inline void debugtextinit();
        inline void betatextinit();
        MainWindow()
        {
            // Xaml objects should not call InitializeComponent during construction.
            // See https://github.com/microsoft/cppwinrt/tree/master/nuget#initializecomponent
            InitializeComponent();
            debugtextinit();
            betatextinit();
        }

        int32_t MyProperty();
        void MyProperty(int32_t value);
        void startStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e);
        void Grid_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void checkPasswordButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        std::vector<uint8_t> GenerateRandomBytes(size_t byteCount)
        {
            if (byteCount == 0)
            {
                throw std::invalid_argument("随机字节长度不能为 0");
            }

            // 初始化缓冲区
            std::vector<uint8_t> randomBytes(byteCount);

            // 调用 BCryptGenRandom 生成随机数
            // BCRYPT_USE_SYSTEM_PREFERRED_RNG：优先使用系统推荐的随机数生成器（硬件/系统熵池）
            NTSTATUS status = BCryptGenRandom(
                nullptr,                          // 无需算法句柄（系统默认）
                randomBytes.data(),               // 存储随机数的缓冲区
                static_cast<ULONG>(byteCount),    // 缓冲区长度（字节）
                BCRYPT_USE_SYSTEM_PREFERRED_RNG   // 核心标志：使用系统首选的安全随机数生成器
            );

            // 错误处理：检查是否生成成功
            if (!BCRYPT_SUCCESS(status))
            {
                throw std::runtime_error("BCryptGenRandom 生成随机数失败，错误码：" + std::to_string(status));
            }

            return randomBytes;
        }
        std::wstring GeneratePassword(size_t length, bool includeSymbols = true)
        {
            if (length == 0)
            {
                throw std::invalid_argument("密码长度不能为 0");
            }

            // 密码字符集（可根据需求调整）
            std::wstring charset = L"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
            if (includeSymbols)
            {
                charset += L"!@#$%^&*()_+-=[]{}|;:,.<>?";
            }

            std::wstring password;
            password.reserve(length);

            // 生成随机字符
            std::vector<uint8_t> randomBytes = GenerateRandomBytes(length);
            for (uint8_t byte : randomBytes)
            {
                // 取模映射到字符集范围（字节值 0~255，字符集长度通常小于 256）
                size_t index = byte % charset.size();
                password += charset[index];
            }

            return password;
        }
        void WriteClipboardText(const std::wstring& textToWrite)
        {
            HWND hwnd = nullptr;
            try
            {
                // 尝试获取 HWND，失败时保持 hwnd == nullptr
                winrt::com_ptr<::IWindowNative> native;
                if (auto unknown = winrt::get_unknown(*this))
                {
                    unknown->QueryInterface(__uuidof(::IWindowNative), reinterpret_cast<void**>(native.put()));
                    if (native) { native->get_WindowHandle(&hwnd); }
                }
            }
            catch (...) { hwnd = nullptr; }

            if (!OpenClipboard(hwnd)) { throw std::runtime_error("打开剪贴板失败"); }

            // 2. 打开剪贴板（独占访问，直到CloseClipboard）
            if (!OpenClipboard(hwnd))
            {
                throw std::runtime_error("打开剪贴板失败，错误码：" + std::to_string(GetLastError()));
            }

            try
            {
                // 3. 清空剪贴板原有内容（写入新内容前必须执行）
                if (!EmptyClipboard())
                {
                    throw std::runtime_error("清空剪贴板失败，错误码：" + std::to_string(GetLastError()));
                }

                // 空文本直接返回（无需分配内存）
                if (textToWrite.empty())
                {
                    CloseClipboard();
                    return;
                }

                // 4. 分配全局可移动内存（GMEM_MOVEABLE：剪贴板必须用此标志）
                // 内存大小 = 文本长度（含\0终止符） * 每个宽字符字节数
                size_t bufferSize = (textToWrite.length() + 1) * sizeof(wchar_t);
                HANDLE hGlobal = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, bufferSize);
                if (!hGlobal)
                {
                    throw std::runtime_error("分配全局内存失败，错误码：" + std::to_string(GetLastError()));
                }

                // 5. 锁定内存并写入文本
                wchar_t* pBuffer = static_cast<wchar_t*>(GlobalLock(hGlobal));
                if (pBuffer)
                {
                    // 复制wstring内容到内存（自动包含\0终止符）
                    wcscpy_s(pBuffer, textToWrite.length() + 1, textToWrite.c_str());
                    GlobalUnlock(hGlobal); // 解锁内存
                }
                else
                {
                    GlobalFree(hGlobal); // 锁定失败，释放内存
                    throw std::runtime_error("锁定全局内存失败");
                }

                // 6. 将内存句柄设置到剪贴板（CF_UNICODETEXT：Unicode文本格式）
                if (!SetClipboardData(CF_UNICODETEXT, hGlobal))
                {
                    GlobalFree(hGlobal); // 设置失败，释放内存
                    throw std::runtime_error("设置剪贴板数据失败，错误码：" + std::to_string(GetLastError()));
                }
                // 注意：SetClipboardData后，内存所有权转移给剪贴板，无需手动释放！
            }
            catch (...)
            {
                CloseClipboard(); // 异常时必须关闭剪贴板
                throw;
            }

            // 7. 关闭剪贴板（核心！否则其他程序无法访问剪贴板）
            CloseClipboard();
        }

        void getPasswordButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void getPasswordCopyButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MakePassword1Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void MakePassword1CopyButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void IconImageButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void ShowAboutSpalashGridStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e);
        void CloseAboutTextStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e);
        void AboutTextTitleButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void TextBox_Tapped(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::TappedRoutedEventArgs const& e);
        void ShowAboutTextStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e);
        void DoubleAnimation_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e);
};
}

namespace winrt::PIC::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}

#if defined(NDEBUG)&&(defined(_ALPHA_)||defined(_INTERNAL_TEST_))
#error 请使用Debug模式编译
#endif

#ifdef _DEBUG
inline void winrt::PIC::implementation::MainWindow::debugtextinit() {
    DebugText().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
	DebugText().Opacity(1);
}
#else
inline void winrt::PIC::implementation::MainWindow::debugtextinit() {
    return;
}
#endif

#if defined(_BETA_)||defined(_PREVIEW_)||defined(_SNAPSHOT_)||defined(_INTERNAL_TEST_)
inline void winrt::PIC::implementation::MainWindow::betatextinit() {
    BetaText().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
    BetaText().Opacity(1);
}
#else
inline void winrt::PIC::implementation::MainWindow::betatextinit() {
    return;
}
#endif