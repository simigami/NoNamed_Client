// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NN_PlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

UCLASS()
class NONAMED_API ANN_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANN_PlayerController();

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> FireAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ReloadAction;
	
	// Cheat Manager Commands
public:
	UFUNCTION(Server, Unreliable)
	void ServerSpawnBots(int32 Count);
	
	void HandleSpawnBots(int32 Count) const;

	void CheatSpawnBots(int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerTeleport(FVector TargetLocation);

	bool CalcTeleportTarget(FVector& OutTargetLocation) const;

	void HandleTeleport(const FVector& TargetLocation);

	void CheatTeleport();
};
