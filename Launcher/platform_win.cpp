#include "platform_win.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

namespace platform {

std::wstring modulePath() {
    wchar_t buffer[MAX_PATH] = { 0 };
    DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return std::wstring(buffer, length);
}

bool startHiddenProcess(const std::wstring& command,
                        const std::wstring& workingDirectory,
                        void** processHandle,
                        unsigned long* errorCode) {
    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo{};

    std::wstring mutableCommand = command;
    BOOL started = CreateProcessW(
        nullptr,
        mutableCommand.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        workingDirectory.c_str(),
        &startupInfo,
        &processInfo);

    if (!started) {
        *errorCode = GetLastError();
        return false;
    }

    CloseHandle(processInfo.hThread);
    *processHandle = processInfo.hProcess;
    *errorCode = 0;
    return true;
}

bool processFinished(void* processHandle, unsigned long* exitCode) {
    if (processHandle == nullptr) {
        return true;
    }

    if (WaitForSingleObject((HANDLE)processHandle, 0) != WAIT_OBJECT_0) {
        return false;
    }

    DWORD code = 0;
    GetExitCodeProcess((HANDLE)processHandle, &code);
    *exitCode = code;
    return true;
}

void closeHandle(void* handle) {
    if (handle != nullptr) {
        CloseHandle((HANDLE)handle);
    }
}

bool shellOpen(const std::wstring& path,
               const std::wstring& workingDirectory,
               std::intptr_t* result) {
    HINSTANCE instance = ShellExecuteW(
        nullptr,
        L"open",
        path.c_str(),
        nullptr,
        workingDirectory.c_str(),
        SW_SHOWNORMAL);

    *result = (std::intptr_t)instance;
    return *result > 32;
}

}
