// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NN_CharacterBase.h"
#include "GameFramework/PlayerController.h"
#include "NoNamed/Interface/NN_CheatCommandInterface.h"
#include "NN_PlayerController.generated.h"

enum class ENN_CharacterState : uint8;
class UInputAction;
class UInputMappingContext;

UCLASS()
class NONAMED_API ANN_PlayerController : public APlayerController, public INN_CheatCommandInterface
{
	GENERATED_BODY()

public:
	ANN_PlayerController();

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Applies the mapping context registered for the given character state. */
	void ApplyInputMappingContext(ENN_CharacterState State);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TMap<ENN_CharacterState, TObjectPtr<UInputMappingContext>> MappingContextMap;
	
	// ECS_Default
public:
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractCancelAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> UseAction;
	
	// ECS_Climb
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ClimbUpAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ClimbDownAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ClimbJumpAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ClimbSpeedUpAction;
	
public:
	UFUNCTION(Server, Unreliable)
	void ServerSpawnBots(int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerTeleport(FVector TargetLocation);

	void RequestSpawnBots(int32 Count);
	void RequestTeleport();

	//~ Begin INN_CheatCommandInterface Interface
	virtual bool CanSpawnBots(int32 Count) const override;
	virtual void TrySpawnBots(int32 Count) override;
	virtual void FallbackSpawnBots(int32 Count) override;
	virtual void HandleSpawnBots(int32 Count) override;
	virtual void SpawnBots(int32 Count) override;

	virtual bool CanTeleport() const override;
	virtual void TryTeleport() override;
	virtual void FallbackTeleport() override;
	virtual void HandleTeleport() override;
	virtual void Teleport() override;
	//~ End INN_CheatCommandInterface Interface

protected:
	void InitializeInputMapping();
	void BindCharacterStateDelegate(APawn* InPawn);
	void UnbindCharacterStateDelegate();
	void HandleCharacterStateChanged(ENN_CharacterState State);

	ENN_CharacterState ActiveMappingState = ENN_CharacterState::ECS_None;
	static constexpr int32 MappingContextPriority = 0;
	FDelegateHandle CharacterStateChangedHandle;
	
	// For Specify Delegate Instance
	TWeakObjectPtr<ANN_CharacterBase> BoundCharacter;

	FTransform PreparedSpawnTransform = FTransform::Identity;
	int32 PreparedSpawnCount = 0;
	FVector PreparedTeleportLocation = FVector::ZeroVector;
};