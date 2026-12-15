// SPDX-License-Identifier: MIT
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>
#include <string>

namespace {
namespace fs = std::filesystem;

constexpr wchar_t title[] = L"TwoCursors USB Auto-Start";
constexpr wchar_t marker[] = L"TwoCursors-8d00a798-bc11-4ed1-9571-965ba8719c2e.usb";
constexpr wchar_t mutexName[] = L"Local\\TwoCursors.USB.Watcher.8d00a798";
constexpr wchar_t stopName[] = L"Local\\TwoCursors.USB.Stop.8d00a798";
constexpr wchar_t setupFile[] = L"USB Auto-Start Setup.exe";
constexpr wchar_t demoFile[] = L"TwoCursors.exe";

fs::path SpecialFolder(int id) {
    wchar_t result[MAX_PATH]{};
    return SUCCEEDED(SHGetFolderPathW(nullptr, id, nullptr, SHGFP_TYPE_CURRENT, result))
        ? fs::path(result) : fs::path();
}

fs::path ExecutablePath() {
    std::wstring result(32768, L'\0');
    const auto size = GetModuleFileNameW(nullptr, result.data(), static_cast<DWORD>(result.size()));
    return size && size < result.size() ? fs::path(result.substr(0, size)) : fs::path();
}

bool MarkedVolume(const fs::path& root, DWORD& serial) {
    if (root.empty()) return false;
    const auto type = GetDriveTypeW(root.c_str());
    if (type != DRIVE_REMOVABLE && type != DRIVE_FIXED) return false;
    const auto attributes = GetFileAttributesW((root / L"TwoCursors" / marker).c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY) &&
        GetVolumeInformationW(root.c_str(), nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
}

bool VolumePresent(DWORD expected) {
    const DWORD drives = GetLogicalDrives();
    for (wchar_t letter = L'A'; letter <= L'Z'; ++letter) {
        if (!(drives & (1u << (letter - L'A')))) continue;
        const wchar_t root[]{letter, L':', L'\\', L'\0'};
        DWORD actual = 0;
        if (MarkedVolume(root, actual) && actual == expected) return true;
    }
    return false;
}

HANDLE Launch(const fs::path& exe, const std::wstring& arguments = L"") {
    std::wstring command = L"\"" + exe.wstring() + L"\" " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, exe.parent_path().c_str(), &startup, &process)) return nullptr;
    CloseHandle(process.hThread);
    return process.hProcess;
}

int Watch(DWORD serial, const fs::path& directory) {
    HANDLE single = CreateMutexW(nullptr, FALSE, mutexName);
    if (!single) return 1;
    const bool alreadyRunning = GetLastError() == ERROR_ALREADY_EXISTS;
    HANDLE stop = alreadyRunning ? nullptr : CreateEventW(nullptr, TRUE, FALSE, stopName);
    if (!stop) {
        CloseHandle(single);
        return alreadyRunning ? 0 : 1;
    }

    bool present = false;
    HANDLE demo = nullptr;
    do {
        if (demo && WaitForSingleObject(demo, 0) == WAIT_OBJECT_0) {
            CloseHandle(demo);
            demo = nullptr;
        }
        const bool connected = VolumePresent(serial);
        if (connected && !present && !demo) demo = Launch(directory / demoFile);
        present = connected;
    } while (WaitForSingleObject(stop, 750) == WAIT_TIMEOUT);

    if (demo) CloseHandle(demo);
    CloseHandle(stop);
    CloseHandle(single);
    return 0;
}

void StopWatcher() {
    if (HANDLE stop = OpenEventW(EVENT_MODIFY_STATE, FALSE, stopName)) {
        SetEvent(stop);
        CloseHandle(stop);
    }
}

bool SaveStartupShortcut(const fs::path& shortcut, const fs::path& exe, const std::wstring& arguments) {
    IShellLinkW* link = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                IID_IShellLinkW, reinterpret_cast<void**>(&link)))) return false;
    HRESULT result = link->SetPath(exe.c_str());
    if (SUCCEEDED(result)) result = link->SetArguments(arguments.c_str());
    if (SUCCEEDED(result)) result = link->SetDescription(L"Start TwoCursors when your USB drive is present");
    IPersistFile* file = nullptr;
    if (SUCCEEDED(result)) result = link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file));
    if (SUCCEEDED(result)) result = file->Save(shortcut.c_str(), TRUE);
    if (file) file->Release();
    link->Release();
    return SUCCEEDED(result);
}

int Report(const wchar_t* message, bool error = false) {
    MessageBoxW(nullptr, message, title, MB_OK | (error ? MB_ICONERROR : MB_ICONINFORMATION));
    return error ? 1 : 0;
}

int SetUp(const fs::path& setup) {
    const auto startup = SpecialFolder(CSIDL_STARTUP);
    const auto appData = SpecialFolder(CSIDL_LOCAL_APPDATA);
    if (startup.empty() || appData.empty()) return Report(L"Windows user folders are unavailable.", true);
    const auto shortcut = startup / L"TwoCursors USB Auto-Start.lnk";
    const auto local = appData / L"TwoCursors USB Auto-Start";
    if (GetFileAttributesW(shortcut.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (MessageBoxW(nullptr, L"Turn off TwoCursors auto-start on this PC?", title,
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 0;
        if (!DeleteFileW(shortcut.c_str())) return Report(L"Windows could not remove the startup shortcut.", true);
        StopWatcher();
        return Report(L"TwoCursors will no longer launch when the USB drive is plugged in.");
    }

    DWORD serial = 0;
    if (!MarkedVolume(setup.root_path(), serial)) {
        return Report(L"Open USB Auto-Start Setup.exe from the TwoCursors folder on your marked USB drive.", true);
    }
    const auto helper = local / setupFile;
    const auto arguments = L"--watch " + std::to_wstring(serial);
    std::error_code error;
    fs::create_directories(local, error);
    if (error || !CopyFileW(setup.c_str(), helper.c_str(), FALSE) ||
        !CopyFileW((setup.parent_path() / demoFile).c_str(), (local / demoFile).c_str(), FALSE)) {
        return Report(L"Windows could not copy the auto-start files.", true);
    }
    if (!SaveStartupShortcut(shortcut, helper, arguments)) {
        return Report(L"Windows could not create the startup shortcut.", true);
    }
    if (HANDLE watcher = Launch(helper, arguments)) {
        CloseHandle(watcher);
        return 0;
    }
    DeleteFileW(shortcut.c_str());
    return Report(L"Windows could not start the USB watcher.", true);
}
} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetErrorMode(SEM_FAILCRITICALERRORS);
    const auto executable = ExecutablePath();
    if (executable.empty()) return 1;
    int count = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args) return 1;
    const std::wstring command = count > 1 ? args[1] : L"";
    const std::wstring serial = count > 2 ? args[2] : L"";
    LocalFree(args);
    if (command == L"--stop-watcher") {
        StopWatcher();
        return 0;
    }
    if (command == L"--watch") {
        wchar_t* end = nullptr;
        const DWORD number = wcstoul(serial.c_str(), &end, 10);
        return !serial.empty() && end && !*end ? Watch(number, executable.parent_path()) : 1;
    }
    const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(result)) return Report(L"Windows could not initialize setup.", true);
    const int code = SetUp(executable);
    CoUninitialize();
    return code;
}
