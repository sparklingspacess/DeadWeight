#pragma once
#include <cstdint>
#include <MinHook.h>

class Hook
{
public:
	Hook() = default;
	~Hook() { Remove(); }

	Hook(const Hook&) = delete;
	Hook& operator=(const Hook&) = delete;
	Hook(Hook&&) = default;
	Hook& operator=(Hook&&) = default;

	bool Create(uintptr_t addr, void* detr, void* tramp)
	{
		target = (void*)addr;
		MH_STATUS status = MH_CreateHook((LPVOID)addr, detr, (LPVOID*)tramp);
		return status == MH_OK;
	}

	bool Enable()
	{
		MH_STATUS status = MH_EnableHook(target);
		enabled = true;
		return status == MH_OK;
	}

	bool Disable()
	{
		MH_STATUS status = MH_DisableHook(target);
		enabled = false;
		return status == MH_OK;
	}

	bool Remove()
	{
		if (enabled)
		{
			Disable();
		}
		MH_STATUS status = MH_RemoveHook(target);
		return status == MH_OK;
	}

private:
	bool enabled = false;
	void* target = nullptr;

};
