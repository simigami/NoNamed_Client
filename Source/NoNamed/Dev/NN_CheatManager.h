#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "NN_CheatManager.generated.h"

/**
 * Project cheat manager for development console commands.
 */
UCLASS()
class NONAMED_API UNN_CheatManager : public UCheatManager
{
	GENERATED_BODY()
	
public:
	UFUNCTION(Exec)
	void SpawnBot(int32 Count = 1) const;
	
	virtual void God() override;
	
	virtual void Ghost() override;
	
	virtual void Teleport() override;
	
	UFUNCTION(Exec)
	void KillAll();
};
