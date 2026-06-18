#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NN_CombatCharacterInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UNN_CombatCharacterInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Combat action contract for characters using the Request / Server / Try / Can / Handle / Fallback / Action flow.
 * Server RPC declarations remain on AActor implementations.
 */
class NONAMED_API INN_CombatCharacterInterface
{
	GENERATED_BODY()

public:
	virtual bool CanStartFire() const = 0;
	virtual void TryStartFire() = 0;
	virtual void FallbackStartFire() = 0;
	virtual void HandleStartFire() = 0;
	virtual void StartFire() = 0;

	virtual bool CanStopFire() const = 0;
	virtual void TryStopFire() = 0;
	virtual void FallbackStopFire() = 0;
	virtual void HandleStopFire() = 0;
	virtual void StopFire() = 0;

	virtual bool CanReload() const = 0;
	virtual void TryReload() = 0;
	virtual void FallbackReload() = 0;
	virtual void HandleReload() = 0;
	virtual void Reload() = 0;

	virtual bool CanChangeHp(float DamageAmount) const = 0;
	virtual void TryChangeHp(float DamageAmount) = 0;
	virtual void FallbackChangeHp(float DamageAmount) = 0;
	virtual void HandleChangeHp(float DamageAmount) = 0;
	virtual void ChangeHp(float DamageAmount) = 0;
};
