#pragma once
#define _USE_MATH_DEFINES
#include <math.h>
#include <windows.h>
#include <vector>
#include <iostream>
#include "GetModuleBaseAddres.h"
#include "GetProccessId.h"

#include "offsets/offsets.hpp"
#include "offsets/client_dll.hpp"

inline DWORD pid = GetProcessIdByName(L"cs2.exe");
inline HANDLE hProcess = nullptr;
inline uintptr_t clientDll = GetBaseAddress(pid, L"client.dll");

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





Vector3 GetEnemyHeadPosition(uintptr_t enemyPawn) {
	Vector3 headPosition = { 0.0f, 0.0f, 0.0f };

	uintptr_t gameSceneNode = 0;
	uintptr_t targetSceneNode = enemyPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetSceneNode), &gameSceneNode, sizeof(gameSceneNode), nullptr);
	if (!gameSceneNode) return headPosition;

	uintptr_t boneArray = 0;
	uintptr_t targetBoneArray = gameSceneNode + cs2_dumper::schemas::client_dll::CSkeletonInstance::m_modelState + 0x80;
	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(targetBoneArray), &boneArray, sizeof(boneArray), nullptr);
	if (!boneArray) return headPosition;

	ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(boneArray + (6 * 32)), &headPosition, sizeof(Vector3), nullptr);

	return headPosition;
}


void WriteViewAngles(QAngle targetAngles) {
	uintptr_t targetAddress = clientDll + cs2_dumper::offsets::client_dll::dwViewAngles;

	WriteProcessMemory(
		hProcess,
		reinterpret_cast<LPVOID>(targetAddress),
		&targetAngles,
		sizeof(QAngle),
		nullptr
	);
}
