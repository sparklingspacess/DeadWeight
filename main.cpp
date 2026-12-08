#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <cstdint>
#include <process.h>
#include <Psapi.h>
#define ANY 0xff

typedef void CEntity;

#include "hook.h"
#include "resources/classes/master.h"

static enum ErrorCode : int
{
	ERR_NOT_GAME = 0,
	ERR_PAT_INVALID = 1,
	ERR_NOT_SUPPORTED = 2,
};

enum eRagdollTriggerTypes
{
	RAGDOLL_TRIGGER_BULLET = 0,
	RAGDOLL_TRIGGER_MELEE,
	RAGDOLL_TRIGGER_EXPLOSION,
	RAGDOLL_TRIGGER_FIRE,
	RAGDOLL_TRIGGER_FALL,
	RAGDOLL_TRIGGER_IN_WATER,
	RAGDOLL_TRIGGER_WATERJET,
	RAGDOLL_TRIGGER_DIE,
	RAGDOLL_TRIGGER_IMPACT_CAR_WARNING,
	RAGDOLL_TRIGGER_IMPACT_CAR,
	RAGDOLL_TRIGGER_IMPACT_CAR_CAPSULE,
	RAGDOLL_TRIGGER_IMPACT_CAR_SIDE_SWIPE,
	RAGDOLL_TRIGGER_IMPACT_PLAYER_PED,
	RAGDOLL_TRIGGER_IMPACT_PED_RAGDOLL,
	RAGDOLL_TRIGGER_IMPACT_PLAYER_PED_RAGDOLL,
	RAGDOLL_TRIGGER_IMPACT_OBJECT,
	RAGDOLL_TRIGGER_IMPACT_OBJECT_COVER,
	RAGDOLL_TRIGGER_IMPACT_PROJECTILE,
	RAGDOLL_TRIGGER_PHYSICAL_FALLOFF,
	RAGDOLL_TRIGGER_HELIBLADES,
	RAGDOLL_TRIGGER_FORKLIFT_FORKS_FALLOFF,
	RAGDOLL_TRIGGER_VEHICLE_FALLOUT,
	RAGDOLL_TRIGGER_VEHICLE_JUMPOUT,
	RAGDOLL_TRIGGER_VEHICLE_GRAB,
	RAGDOLL_TRIGGER_REACTION_FLINCH,
	RAGDOLL_TRIGGER_SCRIPT,
	RAGDOLL_TRIGGER_SCRIPT_VEHICLE_FALLOUT,
	RAGDOLL_TRIGGER_DEBUG,
	RAGDOLL_TRIGGER_NETWORK,
	RAGDOLL_TRIGGER_ELECTRIC,
	RAGDOLL_TRIGGER_RUBBERBULLET,
	RAGDOLL_TRIGGER_DRAGGED_TO_SAFETY,
	RAGDOLL_TRIGGER_ACTIVATE_ON_COLLISION,
	RAGDOLL_TRIGGER_DRUNK,
	RAGDOLL_TRIGGER_SLUNG_OVER_SHOULDER,
	RAGDOLL_TRIGGER_ANIMATED_ATTACH,
	RAGDOLL_TRIGGER_CLIMB_FAIL,
	RAGDOLL_TRIGGER_SMOKE_GRENADE,
	RAGDOLL_TRIGGER_SNOWBALL,
	RAGDOLL_TRIGGER_NUM
};

static int gtaSearchTimeout = 0;
std::pair<uint8_t*, size_t> moduleInfo;

static Hook wantsToRagdollHook;

namespace Patterns
{

	BYTE wantsToRagdoll[] = {
		0x45, 0x33, 0xed, 0x49, 0x8b, 0xf8, 0x48, 0x63, 0xf2, 0x48, 0x8b, 0xd9
	};

	uintptr_t ScanFor(uint8_t* base, size_t size, const uint8_t* pat, size_t plen)
	{
		if (!base || !pat || !plen || plen > size)
		{
			return 0x0;
		}
		for (size_t i = 0; i <= size - plen; i++)
		{
			bool ok = true;
			for (size_t j = 0; j < plen; j++)
			{
				if (pat[j] != 0xff && base[i + j] != pat[j])
				{
					ok = false;
					break;
				}
			}
			if (ok)
			{
				return (uintptr_t)(base + i);
			}
		}
		return 0;
	}

	std::pair<uint8_t*, size_t> GetModuleInfo(const wchar_t* name)
	{
		HMODULE mod = GetModuleHandleW(name);
		MODULEINFO info;
		GetModuleInformation(GetCurrentProcess(), mod, &info, sizeof(info));
		return { (uint8_t*)mod, info.SizeOfImage };
	}

}

namespace Helpers
{

	CVehicle* InVehicle(CPed* ped)
	{
		CVehicle* vehicle = ped->m_vehicle;
		if (!vehicle)
		{
			return nullptr;;
		}
		if (vehicle->m_driver == ped)
		{
			return vehicle;
		}
		for (int i = 0; i < vehicle->m_max_passengers; i++)
		{
			if (vehicle->m_passengers[i] == ped)
			{
				return vehicle;
			}
		}
		return nullptr;
	}

}

namespace Hooks
{

	using WantsToRagdollFn = float(__fastcall*)(CPed*, eRagdollTriggerTypes, CEntity*, float);
	WantsToRagdollFn wantsToRagdoll;

	float __fastcall HkWantsToRagdoll(CPed* pPed, eRagdollTriggerTypes nTrigger, CEntity* pEntityResponsible, float fPushValue)
	{
		if (!Helpers::InVehicle(pPed) && (nTrigger == RAGDOLL_TRIGGER_BULLET || nTrigger == RAGDOLL_TRIGGER_MELEE || nTrigger == RAGDOLL_TRIGGER_SNOWBALL))
		{
			return 12.0f;
		}
		return wantsToRagdoll(pPed, nTrigger, pEntityResponsible, fPushValue);
	}

}

bool DoesFileExistInGameDirectory(const wchar_t* fileName)
{
	wchar_t path[MAX_PATH];
	if (GetModuleFileNameW(NULL, path, MAX_PATH) == 0)
	{
		return false;
	}
	wchar_t* lastSlash = wcsrchr(path, L'\\');
	if (lastSlash)
	{
		*(lastSlash + 1) = L'\0';
	}
	wcscat_s(path, MAX_PATH, fileName);
	return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

bool AreWeUsingEnhanced()
{
	return (DoesFileExistInGameDirectory(L"nvngx_dlss.dll") && DoesFileExistInGameDirectory(L"nvngx_dlssg.dll") && DoesFileExistInGameDirectory(L"dstoragecore.dll") && DoesFileExistInGameDirectory(L"GTA5_Enhanced.exe") && DoesFileExistInGameDirectory(L"GTA5_Enhanced_BE.exe"));
}

void ThrowError(ErrorCode errCode, const char* msg)
{
	const char* error = nullptr;
	switch (errCode)
	{
	case 0:
		error = "ERR_NOT_GAME";
		break;
	case 1:
		error = "ERR_PAT_INVALID";
		break;
	case 2:
		error = "ERR_NOT_SUPPORTED";
		break;
	}
	MessageBoxA(NULL, msg, error, MB_OK | MB_ICONERROR);
	*(BYTE*)0x0 = 0;
}

unsigned __stdcall MainThread(void* arg)
{

	HWND wnd = FindWindowA(NULL, "Grand Theft Auto V");
	while ((!wnd || !IsWindowVisible(wnd)) && gtaSearchTimeout != 20)
	{
		Sleep(1000);
		gtaSearchTimeout += 1;
		wnd = FindWindowA(NULL, "Grand Theft Auto V");
	}
	if (gtaSearchTimeout >= 20)
	{
		ThrowError(ErrorCode::ERR_NOT_GAME, "Failed to find game window, is the DLL running within the correct application?");
	}

	Sleep(10000);

	MH_Initialize();

	if (AreWeUsingEnhanced())
	{

		ThrowError(ERR_NOT_SUPPORTED, "Enhanced is not supported, sorry.");

	}

	moduleInfo = Patterns::GetModuleInfo(L"GTA5.exe");
	auto[base, size] = moduleInfo;

	uintptr_t wantsToRagdoll = Patterns::ScanFor(base, size, Patterns::wantsToRagdoll, sizeof(Patterns::wantsToRagdoll)) - 0x30;
	if (wantsToRagdoll <= (uintptr_t)base)
	{
		ThrowError(ErrorCode::ERR_PAT_INVALID, "Failed to find WantsToRagdoll.");
		return 0;
	}
	wantsToRagdollHook.Create(wantsToRagdoll, reinterpret_cast<void*>(&Hooks::HkWantsToRagdoll), reinterpret_cast<LPVOID*>(&Hooks::wantsToRagdoll));
	wantsToRagdollHook.Enable();

}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD bootType, LPVOID lpReserved)
{
	switch (bootType)
	{
	case DLL_PROCESS_ATTACH:
	{
		_beginthreadex(nullptr, 0, MainThread, nullptr, 0, nullptr);
		break;
	}
	case DLL_PROCESS_DETACH:
	{
		break;
	}
	}
	return TRUE;
}
