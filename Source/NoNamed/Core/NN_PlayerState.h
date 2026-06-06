// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "NN_PlayerState.generated.h"

class UNN_CharacterObjectBase;

UCLASS()
class NONAMED_API ANN_PlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	ANN_PlayerState();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TObjectPtr<UNN_CharacterObjectBase> CharacterObjectBase;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	int32 TeamId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	bool bIsPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	bool bInitASC = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	int KillCount = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	int AssistCount = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Info")
	int DeathCount = true;
};