#pragma once
#include <windows.h>
#include <tlhelp32.h>

DWORD GetProccesIdByName(const wchar_t* processName);
