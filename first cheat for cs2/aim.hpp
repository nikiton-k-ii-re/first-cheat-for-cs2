#pragma once
#define _USE_MATH_DEFINES
#include <math.h>
#include <windows.h>
#include <cmath>
#include <cstdlib>

#include "GetModuleBaseAddres.h"
#include "GetProccessId.h"
#include "offsets/offsets.hpp"
#include "offsets/client_dll.hpp"

inline DWORD pid = GetProcessIdByName(L"cs2.exe");
inline HANDLE hProcess = nullptr;
inline uintptr_t clientDll = GetBaseAddress(pid, L"client.dll");

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct QAngle {
	float pitch;
	float yaw;
	float roll;
};

struct Vector3 {
	float x;
	float y;
	float z;
};

struct AimConfig {
	float fov = 15.0f;
	bool showFov = true;
	bool fovFill = false;
	bool showDot = true;
	float speed = 20.0f;
	float maxRotate = 60.0f;
	bool jitter = true;
	bool ignoreTeam = true;
	bool visibleOnly = true;
	int hitbox = 0;
	int keyMode = 0;
};
inline AimConfig aimCfg;

HANDLE GetProccessHandle(DWORD proccesspid) {
	HANDLE hProccess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, proccesspid);
	if (hProccess == INVALID_HANDLE_VALUE || hProccess == nullptr) {
		return nullptr;
	}
	return hProccess;
}

uintptr_t GetdwLocalPlayerPawn() {
	uintptr_t localPlayer = 0;
	uintptr_t targetAddress = clientDll + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &localPlayer, sizeof(localPlayer), nullptr);
	return localPlayer;
}

uintptr_t GetdwEntityList() {
	uintptr_t entityList = 0;
	uintptr_t targetAddress = clientDll + cs2_dumper::offsets::client_dll::dwEntityList;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &entityList, sizeof(entityList), nullptr);
	return entityList;
}

QAngle GetViewAngles() {
	QAngle currentAngles = { 0.0f, 0.0f, 0.0f };
	uintptr_t targetAddress = clientDll + cs2_dumper::offsets::client_dll::dwViewAngles;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &currentAngles, sizeof(QAngle), nullptr);
	return currentAngles;
}

Vector3 Getm_vOldOrigin(uintptr_t playerPawn) {
	Vector3 origin = { 0.0f, 0.0f, 0.0f };
	uintptr_t targetAddress = playerPawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &origin, sizeof(Vector3), nullptr);
	return origin;
}

Vector3 Getm_vecViewOffset(uintptr_t playerPawn) {
	Vector3 viewOffset = { 0.0f, 0.0f, 0.0f };
	uintptr_t targetAddress = playerPawn + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &viewOffset, sizeof(Vector3), nullptr);
	return viewOffset;
}

int Getm_iTeamNum(uintptr_t playerPawn) {
	int teamNum = 0;
	uintptr_t targetAddress = playerPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &teamNum, sizeof(teamNum), nullptr);
	return teamNum;
}

int Getm_iHealth(uintptr_t playerPawn) {
	int health = 0;
	uintptr_t targetAddress = playerPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &health, sizeof(health), nullptr);
	return health;
}

uint8_t Getm_lifeState(uintptr_t playerPawn) {
	uint8_t lifeState = 0;
	uintptr_t targetAddress = playerPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetAddress), &lifeState, sizeof(lifeState), nullptr);
	return lifeState;
}

bool IsValidPtr(uintptr_t p) {
	return p > 0x10000 && p < 0x7FFFFFFFFFFF;
}

template<typename T>
T ReadMem(uintptr_t address) {
	T value{};
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(address), &value, sizeof(T), nullptr);
	return value;
}

uintptr_t GetEntityByIndex(uintptr_t entityList, int index) {
	uintptr_t chunk = ReadMem<uintptr_t>(entityList + 8 * (index >> 9) + 16);
	if (!IsValidPtr(chunk)) return 0;
	return ReadMem<uintptr_t>(chunk + 0x70 * (index & 0x1FF));
}

Vector3 GetEnemyHeadPosition(uintptr_t enemyPawn, float zFactor) {
	Vector3 headPosition = { 0.0f, 0.0f, 0.0f };

	uintptr_t sceneNode = ReadMem<uintptr_t>(enemyPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
	if (!IsValidPtr(sceneNode)) return headPosition;

	Vector3 origin = ReadMem<Vector3>(sceneNode + cs2_dumper::schemas::client_dll::CGameSceneNode::m_vecAbsOrigin);
	if (origin.z == 0.0f) return headPosition;

	Vector3 viewOffset = Getm_vecViewOffset(enemyPawn);
	if (viewOffset.z <= 20.0f) viewOffset = { 0.0f, 0.0f, 64.0f };

	headPosition = { origin.x + viewOffset.x, origin.y + viewOffset.y, origin.z + viewOffset.z * zFactor };
	return headPosition;
}

QAngle CalculateAngle(const Vector3& src, const Vector3& dst) {
	QAngle angles = { 0.0f, 0.0f, 0.0f };

	Vector3 delta = { dst.x - src.x, dst.y - src.y, dst.z - src.z };

	float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);
	if (distance == 0.0f && delta.z == 0.0f) return angles;

	angles.yaw = std::atan2(delta.y, delta.x) * (180.0f / static_cast<float>(M_PI));
	angles.pitch = std::atan2(-delta.z, distance) * (180.0f / static_cast<float>(M_PI));
	angles.roll = 0.0f;

	return angles;
}

void AimMoveMouse(float deltaYaw, float deltaPitch) {
	float dx = -deltaYaw * aimCfg.speed;
	float dy = deltaPitch * aimCfg.speed;

	if (aimCfg.jitter) {
		dx += (rand() % 7) - 3;
		dy += (rand() % 7) - 3;
	}

	LONG ldx = (LONG)std::lround(dx);
	LONG ldy = (LONG)std::lround(dy);

	float cap = aimCfg.maxRotate;
	if (cap > 0.0f) {
		if (ldx > (LONG)cap) ldx = (LONG)cap;
		if (ldx < -(LONG)cap) ldx = -(LONG)cap;
		if (ldy > (LONG)cap) ldy = (LONG)cap;
		if (ldy < -(LONG)cap) ldy = -(LONG)cap;
	}

	if (ldx == 0 && ldy == 0) return;

	INPUT input{};
	input.type = INPUT_MOUSE;
	input.mi.dwFlags = MOUSEEVENTF_MOVE;
	input.mi.dx = ldx;
	input.mi.dy = ldy;
	SendInput(1, &input, sizeof(INPUT));
}

void AimbotTick() {
	if (!hProcess) hProcess = GetProccessHandle(pid);
	if (!hProcess) return;

	uintptr_t localPlayerPawn = GetdwLocalPlayerPawn();
	if (!localPlayerPawn) return;
	if (Getm_iHealth(localPlayerPawn) <= 0) return;

	uintptr_t entityList = GetdwEntityList();
	if (!entityList) return;

	Vector3 myOrigin = Getm_vOldOrigin(localPlayerPawn);
	Vector3 myOffset = Getm_vecViewOffset(localPlayerPawn);
	Vector3 myEye = { myOrigin.x + myOffset.x, myOrigin.y + myOffset.y, myOrigin.z + myOffset.z };

	QAngle view = GetViewAngles();
	if (view.pitch == 0.0f && view.yaw == 0.0f) return;

	int myTeam = Getm_iTeamNum(localPlayerPawn);

	int localIndex = -1;
	uintptr_t localController = ReadMem<uintptr_t>(clientDll + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
	if (IsValidPtr(localController)) {
		for (int i = 0; i < 64; i++) {
			if (GetEntityByIndex(entityList, i) == localController) {
				localIndex = i;
				break;
			}
		}
	}

	float bestFov = aimCfg.fov;
	float bestDeltaYaw = 0.0f;
	float bestDeltaPitch = 0.0f;
	uintptr_t bestPawn = 0;
	bool targetFound = false;

	float zFactor = 1.0f;
	if (aimCfg.hitbox == 1) zFactor = 0.8f;
	else if (aimCfg.hitbox == 2) zFactor = 0.5f;

	static uintptr_t lockedPawn = 0;

	for (int i = 0; i < 64; i++) {
		uintptr_t controller = GetEntityByIndex(entityList, i);
		if (!IsValidPtr(controller)) continue;

		DWORD pawnHandle = ReadMem<DWORD>(controller + cs2_dumper::schemas::client_dll::CCSPlayerController::m_hPlayerPawn);
		if (!pawnHandle) continue;

		uintptr_t entityPawn = GetEntityByIndex(entityList, pawnHandle & 0x7FFF);
		if (!IsValidPtr(entityPawn) || entityPawn == localPlayerPawn) continue;

		if (aimCfg.visibleOnly && localIndex >= 0) {
			uint64_t spottedByMask = ReadMem<uint64_t>(entityPawn
				+ cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_entitySpottedState
				+ cs2_dumper::schemas::client_dll::EntitySpottedState_t::m_bSpottedByMask);
			if (!(spottedByMask & (1ULL << localIndex))) continue;
		}

		if (Getm_iHealth(entityPawn) <= 0 || Getm_iHealth(entityPawn) > 100) continue;
		if (Getm_lifeState(entityPawn) != 0) continue;
		if (aimCfg.ignoreTeam && Getm_iTeamNum(entityPawn) == myTeam) continue;	

		Vector3 enemyHead = GetEnemyHeadPosition(entityPawn, zFactor);
		if (enemyHead.z == 0.0f) continue;

		QAngle aimAngles = CalculateAngle(myEye, enemyHead);

		float deltaPitch = aimAngles.pitch - view.pitch;
		float deltaYaw = aimAngles.yaw - view.yaw;
		if (deltaYaw > 180.0f) deltaYaw -= 360.0f;
		if (deltaYaw < -180.0f) deltaYaw += 360.0f;

		float fov = std::sqrt(deltaPitch * deltaPitch + deltaYaw * deltaYaw);
		if (entityPawn == lockedPawn) fov *= 0.85f;
		if (fov >= bestFov) continue;

		bestFov = fov;
		bestDeltaYaw = deltaYaw;
		bestDeltaPitch = deltaPitch;
		bestPawn = entityPawn;
		targetFound = true;
	}

	lockedPawn = targetFound ? bestPawn : 0;

	if (targetFound && std::fabs(bestDeltaPitch) <= 89.0f && std::fabs(bestDeltaYaw) <= 180.0f) {
		AimMoveMouse(bestDeltaYaw, bestDeltaPitch);
	}
}