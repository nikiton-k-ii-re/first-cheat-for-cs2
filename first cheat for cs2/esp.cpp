#include "esp.h"

#include "imgui.h"
#include "offsets/offsets.hpp"
#include "offsets/client_dll.hpp"

#include <windows.h>
#include <timeapi.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "winmm.lib")

namespace
{


    namespace client       = cs2_dumper::offsets::client_dll;
    namespace EntitySystem = cs2_dumper::schemas::client_dll::C_BaseEntity;
    namespace Controller   = cs2_dumper::schemas::client_dll::CCSPlayerController;
    namespace SceneNode    = cs2_dumper::schemas::client_dll::CGameSceneNode;

    struct Vector3 { float x, y, z; };
    struct Matrix4x4 { float m[4][4]; };

    struct CachedPlayer
    {
        Vector3 origin;
        int health;
        int team;
        std::string name;
    };

    struct FrameData
    {
        std::vector<CachedPlayer> players;
    };

    std::mutex G_FrameMutex;
    FrameData G_Frame;
    std::thread G_ReadThread;
    std::atomic<bool> running{ true };
    std::atomic<bool> enabled{ false };
    std::atomic<uintptr_t> G_ClientBase{ 0 };
    std::atomic<uintptr_t> G_EntityList{ 0 };
    std::atomic<bool> G_ViewMatrixOk{ false };
    std::atomic<int> G_LocalTeam{ 0 };
    HANDLE G_Process = nullptr;

    bool IsValidPtr(DWORD64 ptr) { return ptr > 0x10000 && ptr < 0x7FFFFFFFFFFF; }

    template<typename T>
    T Read(HANDLE process, uintptr_t address)
    {
        T value{};
        ReadProcessMemory(process, reinterpret_cast<LPCVOID>(address), &value, sizeof(T), nullptr);
        return value;
    }

    uintptr_t GetEntityByIndex(HANDLE h, uintptr_t entityList, int index)
    {
        uintptr_t chunk = Read<uintptr_t>(h, entityList + 8 * (index >> 9) + 16);
        if (!IsValidPtr(chunk)) return 0;
        return Read<uintptr_t>(h, chunk + 0x70 * (index & 0x1FF));
    }




    std::string ReadCUtlString(HANDLE h, uintptr_t addr)
    {
        uintptr_t data = Read<uintptr_t>(h, addr);
        if (!IsValidPtr(data)) return "";

        char buf[64] = {};
        if (!ReadProcessMemory(h, (LPCVOID)data, buf, sizeof(buf) - 1, nullptr))
            return "";

        return std::string(buf);
    }


    bool ReadPlayer(HANDLE process, uintptr_t controller, uintptr_t entityList, CachedPlayer& out)
    {
        std::string name = ReadCUtlString(process, controller + Controller::m_sSanitizedPlayerName);
        if (name.empty()) return false;

        DWORD pawnHandle = Read<DWORD>(process, controller + Controller::m_hPlayerPawn);
        if (!pawnHandle) return false;

        uintptr_t pawn = GetEntityByIndex(process, entityList, pawnHandle & 0x7FFF);
        if (!IsValidPtr(pawn)) return false;

        int health = Read<int>(process, pawn + EntitySystem::m_iHealth);
        if (health <= 0 || health > 100) return false;


        uintptr_t sceneNode = Read<uintptr_t>(process, pawn + EntitySystem::m_pGameSceneNode);
        if (!IsValidPtr(sceneNode)) return false;

        out.health = health;
        out.team = static_cast<int>(Read<uint8_t>(process, pawn + EntitySystem::m_iTeamNum));
        out.name = std::move(name);
        out.origin = Read<Vector3>(process, sceneNode + SceneNode::m_vecAbsOrigin);
        return true;
    }

    void MemoryReadLoop(HANDLE process, uintptr_t clientBase)
    {
        timeBeginPeriod(1);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

        while (running)
        {
            uintptr_t entityList = Read<uintptr_t>(process, clientBase + client::dwEntityList);
            G_EntityList.store(IsValidPtr(entityList) ? entityList : 0);

            if (IsValidPtr(entityList))
            {

                uintptr_t localController = Read<uintptr_t>(process, clientBase + client::dwLocalPlayerController);
                if (IsValidPtr(localController))
                {
                    DWORD localPawnHandle = Read<DWORD>(process, localController + Controller::m_hPlayerPawn);
                    if (localPawnHandle)
                    {
                        uintptr_t localPawn = GetEntityByIndex(process, entityList, localPawnHandle & 0x7FFF);
                        if (IsValidPtr(localPawn))
                            G_LocalTeam.store(Read<int>(process, localPawn + EntitySystem::m_iTeamNum));
                    }
                }

                FrameData newFrame;
                newFrame.players.reserve(64);

                for (int i = 0; i < 64; i++)
                {
                    uintptr_t controller = GetEntityByIndex(process, entityList, i);
                    if (!IsValidPtr(controller)) continue;

                    CachedPlayer p;
                    if (ReadPlayer(process, controller, entityList, p))
                        newFrame.players.push_back(std::move(p));
                }

                std::lock_guard<std::mutex> lock(G_FrameMutex);
                G_Frame = std::move(newFrame);
            }
            else
            {
                Sleep(1);
            }
        }

        timeEndPeriod(1);
    }

    bool WorldToScreen(const Vector3& pos, Vector3& screen, const Matrix4x4& m, int sw, int sh)
    {
        float w = m.m[2][0] * pos.x + m.m[2][1] * pos.y + m.m[2][2] * pos.z + m.m[2][3];
        if (w < 0.01f) return false;

        float x = m.m[0][0] * pos.x + m.m[0][1] * pos.y + m.m[0][2] * pos.z + m.m[0][3];
        float y = m.m[1][0] * pos.x + m.m[1][1] * pos.y + m.m[1][2] * pos.z + m.m[1][3];

        screen.x = (sw / 2.f) * (1.f + x / w);
        screen.y = (sh / 2.f) * (1.f - y / w);
        return true;
    }
}

namespace Esp
{
    void SetEnabled(bool on) { enabled.store(on); }
    bool IsEnabled() { return enabled.load(); }

    Status GetStatus()
    {
        Status s{};
        s.attached   = (G_Process != nullptr);
        s.clientBase = G_ClientBase.load();
        s.entityList = G_EntityList.load();

        FrameData snapshot;
        {
            std::lock_guard<std::mutex> lock(G_FrameMutex);
            snapshot = G_Frame;
        }
        s.players      = static_cast<int>(snapshot.players.size());
        s.viewMatrixOk = G_ViewMatrixOk.load();
        s.localTeam  = G_LocalTeam.load();
        return s;
    }

    void Draw()
    {
        if (!enabled.load() || !G_Process || !G_ClientBase.load()) return;

        const ImVec2 display = ImGui::GetIO().DisplaySize;
        const int sw = static_cast<int>(display.x);
        const int sh = static_cast<int>(display.y);
        if (sw <= 0 || sh <= 0) return;

        Matrix4x4 matrix = Read<Matrix4x4>(G_Process, G_ClientBase.load() + client::dwViewMatrix);
        G_ViewMatrixOk.store(matrix.m[0][0] != 0.f || matrix.m[1][1] != 0.f);

        FrameData snapshot;
        {
            std::lock_guard<std::mutex> lock(G_FrameMutex);
            snapshot = G_Frame;
        }

        if (snapshot.players.empty()) return;

        const int localTeam = G_LocalTeam.load();

        ImDrawList* draw = ImGui::GetForegroundDrawList();

        for (const CachedPlayer& player : snapshot.players)
        {
            Vector3 feet = player.origin;
            Vector3 head = { player.origin.x, player.origin.y, player.origin.z + 72.f };

            Vector3 screenFeet{}, screenHead{};
            if (!WorldToScreen(feet, screenFeet, matrix, sw, sh) ||
                !WorldToScreen(head, screenHead, matrix, sw, sh))
                continue;

            float height = screenFeet.y - screenHead.y;
            if (height <= 0.f) continue;
            float width = height / 2.f;

            float boxLeft = screenHead.x - width / 2.f;
            float boxRight = screenHead.x + width / 2.f;
            float boxTop = screenHead.y;
            float boxBottom = screenFeet.y;

            const bool teammate = (localTeam != 0 && player.team == localTeam);
            const ImU32 boxColor = teammate ? IM_COL32(80, 160, 255, 255)
                                            : IM_COL32(255, 60, 60, 255);

            draw->AddRect(ImVec2(boxLeft - 1, boxTop - 1), ImVec2(boxRight + 1, boxBottom + 1), IM_COL32(0, 0, 0, 255), 0.f, 0, 1.f);
            draw->AddRect(ImVec2(boxLeft + 1, boxTop + 1), ImVec2(boxRight - 1, boxBottom - 1), IM_COL32(0, 0, 0, 255), 0.f, 0, 1.f);
            draw->AddRect(ImVec2(boxLeft, boxTop), ImVec2(boxRight, boxBottom), boxColor, 0.f, 0, 1.5f);

            float barWidth = 4.f;
            float barGap = 4.f;
            float barLeft = boxLeft - barGap - barWidth;
            float barRight = boxLeft - barGap;

            draw->AddRectFilled(ImVec2(barLeft - 1, boxTop - 1), ImVec2(barRight + 1, boxBottom + 1), IM_COL32(0, 0, 0, 200));

            float healthRatio = player.health / 100.f;
            float barTop = boxBottom - height * healthRatio;

            ImColor healthColor = ImColor::HSV(healthRatio * 0.33f, 1.f, 1.f);
            draw->AddRectFilled(ImVec2(barLeft, barTop), ImVec2(barRight, boxBottom), healthColor);

            if (player.health < 100)
            {
                std::string hpText = std::to_string(player.health);
                draw->AddText(ImVec2(barLeft - 22, barTop), IM_COL32(255, 255, 255, 255), hpText.c_str());
            }

            ImVec2 textSize = ImGui::CalcTextSize(player.name.c_str());
            float textX = screenHead.x - (textSize.x / 2.f);
            float textY = boxTop - textSize.y - 4.f;

            draw->AddText(ImVec2(textX + 1, textY + 1), IM_COL32(0, 0, 0, 255), player.name.c_str());
            draw->AddText(ImVec2(textX, textY), teammate ? IM_COL32(150, 200, 255, 255)
                                                        : IM_COL32(255, 120, 120, 255),
                          player.name.c_str());
        }
    }

    void Shutdown()
    {
        running = false;
        if (G_ReadThread.joinable()) G_ReadThread.join();
        if (G_Process) { CloseHandle(G_Process); G_Process = nullptr; }
        G_ClientBase = 0;
    }

    void Attach(HANDLE process, uintptr_t clientBase)
    {
        G_Process = process;
        G_ClientBase.store(clientBase);
        running = true;
        G_ReadThread = std::thread(MemoryReadLoop, process, clientBase);
    }
}
