#pragma once
#define _USE_MATH_DEFINES
#include <math.h>
#include <windows.h>
#include <vector>
#include <iostream>

// Подключение смещений дампера
#include "offsets/offsets.hpp"
#include "offsets/client_dll.hpp"

struct Vector2 { float x, y; };
struct Vector3 { float x, y, z; };
struct Matrix4x4 { float m[4][4]; };

namespace CheatSettings {
    inline bool CheatEnabled = true;
    inline bool AimEnable = true;
    inline bool AutoShot = false;

    inline float AimFov = 35.0f;       // Радиус захвата в пикселях (20-60)
    inline float AimFovMin = 0.0f;
    inline float Smooth = 3.0f;        // Сглаживание (чем больше, тем медленнее доводка)
    inline float Sensitivity = 1.25f;  // ОБЯЗАТЕЛЬНО: Поставьте сюда вашу чувствительность из CS2
}

inline int ScreenWidth = 1920;
inline int ScreenHeight = 1080;
inline bool HasTarget = false;

namespace AimMath {
    template<typename T>
    inline T RPM(HANDLE proc, uintptr_t adr) {
        T val{};
        if (adr > 0x10000 && adr < 0x7FFFFFFFFFFF) {
            ReadProcessMemory(proc, (LPCVOID)adr, &val, sizeof(T), nullptr);
        }
        return val;
    }

    inline uintptr_t GetEnt(HANDLE h, uintptr_t list, int idx) {
        uintptr_t chunk = RPM<uintptr_t>(h, list + 8 * (idx >> 9) + 16);
        return RPM<uintptr_t>(h, chunk + 0x70 * (idx & 0x1FF));
    }

    // Эталонный WorldToScreen
    inline bool W2S(const Vector3& wp, Vector2& sp, const Matrix4x4& mat, int w, int h) {
        float depth = mat.m[3][0] * wp.x + mat.m[3][1] * wp.y + mat.m[3][2] * wp.z + mat.m[3][3];
        if (depth < 0.001f) return false;

        float x = mat.m[0][0] * wp.x + mat.m[0][1] * wp.y + mat.m[0][2] * wp.z + mat.m[0][3];
        float y = mat.m[1][0] * wp.x + mat.m[1][1] * wp.y + mat.m[1][2] * wp.z + mat.m[1][3];

        x /= depth;
        y /= depth;

        sp.x = (w / 2.f) + (x * w / 2.f);
        sp.y = (h / 2.f) - (y * h / 2.f);
        return true;
    }

    inline void UpdateAndExecute(HANDLE hProc, uintptr_t base) {
        if (!CheatSettings::CheatEnabled || !CheatSettings::AimEnable) {
            HasTarget = false;
            return;
        }

        using namespace cs2_dumper::offsets::client_dll;
        using namespace cs2_dumper::schemas::client_dll;

        uintptr_t entList = RPM<uintptr_t>(hProc, base + dwEntityList);
        uintptr_t localCtrl = RPM<uintptr_t>(hProc, base + dwLocalPlayerController);
        uintptr_t localPawn = GetEnt(hProc, entList, RPM<DWORD>(hProc, localCtrl + CCSPlayerController::m_hPlayerPawn) & 0x7FFF);

        if (!localPawn || RPM<int>(hProc, localPawn + C_BaseEntity::m_iHealth) <= 0) {
            HasTarget = false;
            return;
        }

        int myTeam = RPM<int>(hProc, localPawn + C_BaseEntity::m_iTeamNum);
        Matrix4x4 vMatrix = RPM<Matrix4x4>(hProc, base + dwViewMatrix);

        // Получение отдачи (RCS) для корректировки экрана
        uintptr_t punchSvc = RPM<uintptr_t>(hProc, localPawn + C_CSPlayerPawn::m_pAimPunchServices);
        Vector2 punch = punchSvc ? RPM<Vector2>(hProc, punchSvc + CCSPlayer_AimPunchServices::m_predictableBaseAngle) : Vector2{ 0.f, 0.f };

        float cx = ScreenWidth / 2.f;
        float cy = ScreenHeight / 2.f;

        // Переводим отдачу оружия в пиксели экрана
        float punchX = (punch.y * 2.0f) * (ScreenWidth / 90.f);
        float punchY = (punch.x * 2.0f) * (ScreenHeight / 90.f);

        float bestDist = CheatSettings::AimFov;
        Vector2 bestScreen = { 0.f, 0.f };

        for (int i = 1; i <= 64; i++) {
            uintptr_t ctrl = GetEnt(hProc, entList, i);
            uintptr_t pawn = GetEnt(hProc, entList, RPM<DWORD>(hProc, ctrl + CCSPlayerController::m_hPlayerPawn) & 0x7FFF);

            if (!pawn || pawn == localPawn || RPM<int>(hProc, pawn + C_BaseEntity::m_iHealth) <= 0 || RPM<int>(hProc, pawn + C_BaseEntity::m_iTeamNum) == myTeam)
                continue;

            uintptr_t node = RPM<uintptr_t>(hProc, pawn + C_BaseEntity::m_pGameSceneNode);
            Vector3 feet = RPM<Vector3>(hProc, node + CGameSceneNode::m_vecAbsOrigin);

            // Точка головы (+65 юнитов оптимально для хитбокса головы в CS2)
            Vector3 headWorld = { feet.x, feet.y, feet.z + 65.f };
            Vector2 headScreen;

            if (W2S(headWorld, headScreen, vMatrix, ScreenWidth, ScreenHeight)) {
                // Считаем расстояние до текущей цели от прицела (с учетом тряски от отдачи)
                float dx = headScreen.x - (cx - punchX);
                float dy = headScreen.y - (cy + punchY);
                float distToCrosshair = sqrtf(dx * dx + dy * dy);

                if (distToCrosshair < bestDist && distToCrosshair > CheatSettings::AimFovMin) {
                    bestDist = distToCrosshair;
                    bestScreen = headScreen; // Сохраняем лучшую цель
                }
            }
        }

        // БЛОК ДВИЖЕНИЯ МЫШИ (ДЛЯ RAW INPUT)
        if (bestScreen.x != 0.f && bestScreen.y != 0.f) {
            HasTarget = true;

            // 1. Вычисляем чистую разницу в пикселях от центра до цели
            float deltaX = bestScreen.x - cx;
            float deltaY = bestScreen.y - cy;

            // 2. Переводим пиксели экрана в угловые градусы
            float angleX = deltaX * (90.0f / ScreenWidth);
            float angleY = deltaY * (90.0f / ScreenHeight);

            // 3. Рассчитываем реальный шаг для мыши через чувствительность (Raw Input перевод)
            float m_yaw = 0.022f; // Стандартный множитель Source Engine
            float mouseMoveX = angleX / (m_yaw * CheatSettings::Sensitivity);
            float mouseMoveY = angleY / (m_yaw * CheatSettings::Sensitivity);

            // 4. Применяем сглаживание движения (Smooth)
            float smoothValue = CheatSettings::Smooth;
            if (smoothValue < 1.0f) smoothValue = 1.0f;
            mouseMoveX /= smoothValue;
            mouseMoveY /= smoothValue;

            // 5. Конвертируем строго в знаковые int, чтобы мышь не улетала при отрицательных координатах
            int moveX = static_cast<int>(roundf(mouseMoveX));
            int moveY = static_cast<int>(roundf(mouseMoveY));

            // Двигаем мышь только если смещение больше 0
            if (moveX != 0 || moveY != 0) {
                mouse_event(MOUSEEVENTF_MOVE, moveX, moveY, 0, 0);
            }

            // Автовыстрел с микро-задержкой для стабильной регистрации клика
            if (CheatSettings::AutoShot) {
                mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
                Sleep(15);
                mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
            }
        }
        else {
            HasTarget = false;
        }
    }
}
