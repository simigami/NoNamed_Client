#pragma once

#include "CoreMinimal.h"
#include "NoNamed/types.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NN_CombatSubsystem.generated.h"

/**
 * Game-wide orchestrator for combat resolution.
 * Server-authoritative combat flow will be handled here.
 */
UCLASS()
class NONAMED_API UNN_CombatSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void TryResolveCombat(FNN_CombatContext* CombatContext);

	void HandleTryResolveCombat(const FNN_CombatContext* CombatContext);
	
	void HandleKill(const FNN_CombatContext& CombatContext);
};
