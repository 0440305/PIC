#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#ifndef _WINDOWS_
#include<Windows.h>
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::PIC::implementation
{
    int32_t MainWindow::MyProperty()
    {
        throw hresult_not_implemented();
    }

    void MainWindow::MyProperty(int32_t /* value */)
    {
        throw hresult_not_implemented();
    }
}

void winrt::PIC::implementation::MainWindow::startStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e)
{
    startSpalashGrid().Visibility(Visibility::Collapsed);
}

void winrt::PIC::implementation::MainWindow::Grid_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    this->Title(L"PIC:新型密码工具箱");
    // 1. 创建定时器实例

    // 2. 设置间隔（500ms，0.5秒）
    startSpalashStoryboardTimer.Interval(std::chrono::milliseconds(1000));

    // 3. 绑定 Tick 事件处理函数
    startSpalashStoryboardTimer.Tick([this](IInspectable const& sender, IInspectable const& e)
        {
            startStoryboard().Begin();
            this->startSpalashStoryboardTimer.Stop();
        });

    // 6. 启动定时器
    startSpalashStoryboardTimer.Start();
}

void winrt::PIC::implementation::MainWindow::checkPasswordButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    int ans = 0;
	std::string password = to_string(inputPasswordTextBox().Text());
    if (password.size() < 4) {
        MessageTextBox().Text(L"密码过短！\n");
        return;
    }
    {
        bool b1 = false, b2 = false, b3 = false, b4 = false;
        for (int i = 0; i < password.size(); i++) {
            char ch = password[i];
            if (ch >= 'a' && ch <= 'z') b1 = true;
            else if (ch >= 'A' && ch <= 'Z') b2 = true;
            else if (ch >= '0' && ch <= '9') b3 = true;
            else b4 = true;
        }
        ans += b1 + b2 + b3 + b4;
    }
    {
		ans += (password.size() / 4 <= 3 ? password.size() / 4 : 3);
    }
    MessageTextBox().Text(L"密码强度评分: " + winrt::to_hstring(ans) + L" / 7" + (ans == 7 ? L"   STRONG!" : L"") + L"\n");
}

void winrt::PIC::implementation::MainWindow::getPasswordButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    std::string t=to_string(getPasswordLengthTextBox().Text());
    std::stringstream sin{};
    sin << t;
    int length;
    sin >> length;
    if (length < 1||length>1000) {
        getPasswordTextBox().Text(L"无效的密码长度");
        return;
    }
    std::wstring passwd = GeneratePassword(length);
    getPasswordTextBox().Text(passwd);
    getPasswordCopyButton().IsEnabled(true);
}

// 修复 std::to_wstring(getPasswordTextBox().Text()) 的类型不匹配问题
// getPasswordTextBox().Text() 返回 winrt::hstring，不能直接用 std::to_wstring
// 应改为：std::wstring passwd = getPasswordTextBox().Text().c_str();

void winrt::PIC::implementation::MainWindow::getPasswordCopyButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    std::wstring passwd = getPasswordTextBox().Text().c_str();
    WriteClipboardText(passwd);
    getPasswordCopyButton().IsEnabled(false);
}

void winrt::PIC::implementation::MainWindow::MakePassword1Button_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    std::string t = to_string(MakePassword1LengthTextBox().Text());
    std::stringstream sin{};
    sin << t;
    int length;
    sin >> length;
    if (length < 1||length>1000){
        MakePassword1TextBox().Text(L"无效的密码长度");
        return;
    }
    std::wstring passwd = GeneratePassword(length,false);
    MakePassword1TextBox().Text(passwd);
    MakePassword1CopyButton().IsEnabled(true);
}

void winrt::PIC::implementation::MainWindow::MakePassword1CopyButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
    std::wstring passwd = MakePassword1TextBox().Text().c_str();
    WriteClipboardText(passwd);
    MakePassword1CopyButton().IsEnabled(false);
}

void winrt::PIC::implementation::MainWindow::IconImageButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
	mainGrid().Visibility(Visibility::Visible);
	AboutSpalashGrid().Visibility(Visibility::Visible);
    AboutTextTitleButton().IsEnabled(false);
    ShowAboutSpalashGridStoryboard().Begin();
	ShowAboutTextStoryboard().Begin();
    AboutTextBlock1().Opacity(0);
    AboutTextBlock2().Opacity(0);
    AboutTextBlock3().Opacity(0);
    AboutTextBlock4().Opacity(0);
    AboutTextBlock5().Opacity(0);
    AboutTextBlock6().Opacity(0);
	
}

void winrt::PIC::implementation::MainWindow::ShowAboutSpalashGridStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e)
{
	mainGrid().Visibility(Visibility::Collapsed); 
    AboutTextTitleButton().IsEnabled(true);
}


void winrt::PIC::implementation::MainWindow::CloseAboutTextStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e)
{
	AboutSpalashGrid().Visibility(Visibility::Collapsed);

}

void winrt::PIC::implementation::MainWindow::AboutTextTitleButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
{
	mainGrid().Visibility(Visibility::Visible);
	AboutSpalashGrid().Visibility(Visibility::Visible);
    CloseAboutTextStoryboard().Begin();
}

void winrt::PIC::implementation::MainWindow::ShowAboutTextStoryboard_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e)
{

}

void winrt::PIC::implementation::MainWindow::DoubleAnimation_Completed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& e)
{

}
