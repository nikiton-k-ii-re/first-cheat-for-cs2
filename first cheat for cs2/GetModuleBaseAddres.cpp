#include "GetProccessId.h"
#include <windows.h>
#include <tlhelp32.h>
#include <iostream>



uintptr_t GetBaseAddress(DWORD processId, const wchar_t* moduleName) {
    uintptr_t moduleBaseAddress = 0;

  
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);

    if (snapshot != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W moduleEntry;
        moduleEntry.dwSize = sizeof(MODULEENTRY32W);

        
        if (Module32FirstW(snapshot, &moduleEntry)) {
            do {
                
                if (wcscmp(moduleEntry.szModule, moduleName) == 0) {
                    moduleBaseAddress = reinterpret_cast<uintptr_t>(moduleEntry.modBaseAddr);
                    break; 
                }
            } while (Module32NextW(snapshot, &moduleEntry));
        }
        CloseHandle(snapshot); 
    }

    return moduleBaseAddress; 
}