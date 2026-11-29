#include "Pch.h"

#include "App/ClientApplication.h"

#include <Windows.h>
#include <objbase.h>

#include <exception>
#include <string>

namespace
{
// /utf-8 빌드라 예외 메시지는 UTF-8. MessageBoxA는 시스템 코드페이지(CP949)로 읽어서 한국어가 깨지므로 변환해서 띄움.
void ShowErrorMessage(const char* utf8Message)
{
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8Message, -1, nullptr, 0);
    std::wstring message(length > 0 ? static_cast<size_t>(length) : 1U, L'\0');
    if (length > 0)
    {
        MultiByteToWideChar(CP_UTF8, 0, utf8Message, -1, message.data(), length);
    }
    MessageBoxW(nullptr, message.c_str(), L"Kimgane.Client", MB_OK | MB_ICONERROR);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previousInstance, PWSTR commandLine, int commandShow)
{
    UNREFERENCED_PARAMETER(previousInstance);
    UNREFERENCED_PARAMETER(commandLine);

    // 화면 배율(예: 150%)을 앱이 직접 처리한다고 알림. 안 하면 Windows가 1280x720으로 그린 화면을
    // 비트맵째 늘려 보여 줘서 글자·UI가 흐려짐. 창 크기와 UI 배율은 ClientApplication::InitializeWindow가 맞춤.
    // 모니터별(Per-Monitor)이 아닌 시스템 기준: 창 크기 변경에 맞춘 스왑체인 재생성이 아직 없어서,
    // 배율이 다른 모니터로 옮기면 그때는 Windows가 늘려 보여 주는 쪽이 안전함.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);

    // COM(WIC 이미지 로더 등)은 앱보다 먼저 켜고 앱이 완전히 소멸한 뒤에 끔.
    // 창을 가진 UI 스레드라 STA로 초기화함.
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    int exitCode = -1;
    try
    {
        Kimgane::Client::ClientApplication app;
        exitCode = app.Run(instance, commandShow);
    }
    catch (const std::exception& exception)
    {
        ShowErrorMessage(exception.what());
    }

    if (SUCCEEDED(comResult))
    {
        CoUninitialize();
    }
    return exitCode;
}
