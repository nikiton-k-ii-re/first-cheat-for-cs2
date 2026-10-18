#pragma once
#include <cstdint>
#include <windows.h>

uintptr_t GetBaseAddress(DWORD processId, const wchar_t* moduleName);

