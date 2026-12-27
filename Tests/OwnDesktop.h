#pragma once
#include <string>
#include <windows.h>
// Tests that open windows or move the keyboard focus run on a desktop of their own, which is never shown. Otherwise they could catch
// what someone is typing at that moment, and that typing would disturb the test. Call first thing in main, before any window exists.
inline bool useOwnDesktop()
{
    const auto name = L"TidewireTests" + std::to_wstring (GetCurrentProcessId());
    const HDESK d = CreateDesktopW (name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr); // closes with the process
    return d != nullptr && SetThreadDesktop (d) != 0;
}
