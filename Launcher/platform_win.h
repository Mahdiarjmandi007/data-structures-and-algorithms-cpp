#pragma once

#include <cstdint>
#include <string>

namespace platform {

std::wstring modulePath();

bool startHiddenProcess(const std::wstring& command,
                        const std::wstring& workingDirectory,
                        void** processHandle,
                        unsigned long* errorCode);

bool processFinished(void* processHandle, unsigned long* exitCode);

void closeHandle(void* handle);

bool shellOpen(const std::wstring& path,
               const std::wstring& workingDirectory,
               std::intptr_t* result);

}
