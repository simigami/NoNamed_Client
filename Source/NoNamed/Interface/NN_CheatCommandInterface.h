#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NN_CheatCommandInterface.generated.h"

UINTERFACE(MinimalAPI)
class UNN_CheatCommandInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Cheat command contract using the Request / Server / Try / Can / Handle / Fallback / Action flow.
 * Server RPC declarations remain on AActor implementations.
 */
class NONAMED_API INN_CheatCommandInterface
{
	GENERATED_BODY()

public:
	virtual bool CanSpawnBots(int32 Count) const = 0;
	virtual void TrySpawnBots(int32 Count) = 0;
	virtual void FallbackSpawnBots(int32 Count) = 0;
	virtual void HandleSpawnBots(int32 Count) = 0;
	virtual void SpawnBots(int32 Count) = 0;

	virtual bool CanTeleport() const = 0;
	virtual void TryTeleport() = 0;
	virtual void FallbackTeleport() = 0;
	virtual void HandleTeleport() = 0;
	virtual void Teleport() = 0;
};
