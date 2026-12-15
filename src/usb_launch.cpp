// SPDX-License-Identifier: MIT
#include <windows.h>
#include <cwchar>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    wchar_t executable[32768]{};
    const DWORD size = GetModuleFileNameW(nullptr, executable, ARRAYSIZE(executable));
    if (!size || size >= ARRAYSIZE(executable)) return 1;
    wchar_t* name = wcsrchr(executable, L'\\');
    if (!name || wcscpy_s(name + 1, ARRAYSIZE(executable) - (name + 1 - executable), L"TwoCursors.exe"))
        return 1;

    if (MessageBoxW(nullptr, L"Start TwoCursors?", L"TwoCursors",
                    MB_YESNO | MB_DEFBUTTON2) != IDYES) return 0;

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable, nullptr, nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &startup, &process)) {
        MessageBoxW(nullptr, L"Keep this launcher next to TwoCursors.exe and try again.",
                    L"TwoCursors", MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}
