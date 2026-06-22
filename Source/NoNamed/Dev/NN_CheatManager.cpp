#include "NN_CheatManager.h"

#include "NoNamed/Character/NN_PlayerController.h"

void UNN_CheatManager::SpawnBot(int32 Count) const
{
	if (ANN_PlayerController* PC = Cast<ANN_PlayerController>(GetOuterAPlayerController()))
	{
		PC->RequestSpawnBots(Count);
	}
}

void UNN_CheatManager::God()
{
	Super::God();
}

void UNN_CheatManager::Ghost()
{
	Super::Ghost();
}

void UNN_CheatManager::Teleport()
{
	if (ANN_PlayerController* PC = Cast<ANN_PlayerController>(GetOuterAPlayerController()))
	{
		PC->RequestTeleport();
	}
}

void UNN_CheatManager::KillAll()
{
	
}
