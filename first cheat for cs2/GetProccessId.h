#pragma once
#include <windows.h>
#include <tlhelp32.h>

DWORD GetProcessIdByName(const wchar_t* processName);

