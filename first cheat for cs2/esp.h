#pragma once

#include <cstdint>
#include <windows.h>




namespace Esp
{

    struct Status
    {
        bool      attached;
        uintptr_t clientBase;
        uintptr_t entityList;
        int       players;
        bool      viewMatrixOk;
        int       localTeam;
    };

    void SetEnabled(bool enabled);
    bool IsEnabled();
    Status GetStatus();



    void Attach(HANDLE process, uintptr_t clientBase);


    void Draw();


    void Shutdown();
}
