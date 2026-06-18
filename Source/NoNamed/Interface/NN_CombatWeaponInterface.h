#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NN_CombatWeaponInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UNN_CombatWeaponInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for combat weapon interactions using the Try / Can / Handle / Fallback / Action flow.
 */
class NONAMED_API INN_CombatWeaponInterface
{
	GENERATED_BODY()

public:
	virtual bool CanStartFire() const = 0;
	virtual bool TryStartFire() = 0;
	virtual void FallbackStartFire() = 0;
	virtual void HandleStartFire() = 0;
	virtual void StartFire() = 0;

	virtual bool CanStopFire() const = 0;
	virtual bool TryStopFire() = 0;
	virtual void FallbackStopFire() = 0;
	virtual void HandleStopFire() = 0;
	virtual void StopFire() = 0;

	virtual bool CanFireShot() const = 0;
	virtual bool TryFireShot() = 0;
	virtual void FallbackFireShot() = 0;
	virtual void HandleFireShot() = 0;
	virtual void FireShot() = 0;

	virtual bool CanReload() const = 0;
	virtual bool TryReload() = 0;
	virtual void FallbackReload() = 0;
	virtual void HandleReload() = 0;
	virtual void Reload() = 0;
	virtual void FinishReload() = 0;
};
