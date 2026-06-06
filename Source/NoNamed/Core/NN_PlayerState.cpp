// Copyright Epic Games, Inc. All Rights Reserved.

#include "NN_PlayerState.h"

#include "Net/UnrealNetwork.h"

ANN_PlayerState::ANN_PlayerState()
{
}

void ANN_PlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ANN_PlayerState, TeamId);
	DOREPLIFETIME(ANN_PlayerState, bInitASC);
	DOREPLIFETIME(ANN_PlayerState, KillCount);
	DOREPLIFETIME(ANN_PlayerState, AssistCount);
	DOREPLIFETIME(ANN_PlayerState, DeathCount);
}