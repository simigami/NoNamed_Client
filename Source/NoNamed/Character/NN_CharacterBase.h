// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NN_CharacterObjectBase.h"
#include "GameFramework/Character.h"
#include "NoNamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Data/NN_DataAsset.h"
#include "NoNamed/Interface/NN_ObjectActorInterface.h"
#include "NoNamed/types.h"
#include "NN_CharacterBase.generated.h"

class UNN_WeaponDataAsset;
class ANN_WeaponActor;
class ANN_CharacterBase;
struct FInputActionValue;
struct FNN_CharacterObjectSpawnContext;
class UCameraComponent;
class UNN_ObjectBase;
class UAnimInstance;
class UAnimMontage;
class UNN_InventoryComponent;
class UNN_EquipmentComponent;
class USkeletalMesh;

USTRUCT()
struct FNN_CharacterVisualRepState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	UPROPERTY()
	TSubclassOf<UAnimInstance> AnimBlueprintClass = nullptr;

	UPROPERTY()
	FVector MeshRelativeLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator MeshRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY()
	bool bMeshVisible = false;

	UPROPERTY()
	uint8 Revision = 0;
};

/**
 * Base class for all characters (player, AI, etc.).
 * Implements INN_ObjectActorInterface to assemble from UNN_ObjectBase data and logic.
 */
UCLASS()
class NONAMED_API ANN_CharacterBase : public ACharacter, public INN_ObjectActorInterface
{
	GENERATED_BODY()

public:
	ANN_CharacterBase();
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	TObjectPtr<UNN_ObjectBase> GetSourceObject() { return SourceObject; };
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NN")
	TObjectPtr<UNN_InventoryComponent> InventoryComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NN")
	TObjectPtr<UNN_EquipmentComponent> EquipmentComp;

	/** Source UObject logic instance that owns this character */
	UPROPERTY(VisibleAnywhere, Category = "NN")
	TObjectPtr<UNN_ObjectBase> SourceObject;

	UPROPERTY(VisibleAnywhere, Category = "NN")
	FName ObjectId = NAME_None;

	UPROPERTY(VisibleAnywhere, Category = "NN")
	FText DisplayName;

	//~ Begin Animation Info Cached from DataAsset
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimBlueprintClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DefaultHitMontage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DefaultDeathMontage;
	//~ End Animation Info

	//~ Begin INN_ObjectActorInterface Interface
	virtual void ApplySpawnContext(const FNN_ObjectSpawnContext& Context) override;
	virtual void ApplySpawnContext(const FNN_CharacterObjectSpawnContext& Context);
	
	virtual void BindSourceObject(UNN_ObjectBase* InSourceObject) override;
	//~ End INN_ObjectActorInterface Interface

	/** Applies character animation data */
	virtual void ApplyCharacterAnimation(const FNN_CharacterAnimationContext& AnimContext);
	virtual void ApplyAnimationContext(const FNN_CharacterAnimationContext& AnimContext);
	
	void ApplyDamage(int32 X);
	int32 GetHp() const { return Hp; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	void StartFire();
	void StopFire();
	
	void Reload();

	void ApplyIdentityContext(const FNN_ObjectIdentityContext& Identity);
	void ApplyMeshContext(const FNN_ObjectMeshContext& Mesh);
	
	// Networks
	// TODO : Going to RPC only twice
	// 1. When Mouse Click Started
	// 2. When Mouse Click Ended
protected:
	UFUNCTION(Server, Reliable)
	void ServerStartFire();

	UFUNCTION(Server, Reliable)
	void ServerStopFire();
	
	// Reload is unstoppable
	UFUNCTION(Server, Reliable)
	void ServerStartReload();
	
	UFUNCTION(Server, Reliable)
	void ServerChangeHp(float X);

	void HandleStartFire();
	void HandleStopFire();
	void HandleStartReload();

	void HandleChangeHp(float X);
	
	void ApplyReplicatedVisualState();

	UFUNCTION()
	void OnRep_CharacterVisualState();

	UPROPERTY(ReplicatedUsing = OnRep_CharacterVisualState, VisibleInstanceOnly, Category = "Replication|Visual")
	FNN_CharacterVisualRepState RepVisualState;
	
public:
	bool IsDead() const { return Hp <= ZeroHp; }
	
private:
	const int32 MaxHp = 100;
	const int32 ZeroHp = 0;
	
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRepHpChanged, Category="Replication|Hp")
	int32 Hp = MaxHp;
	
	UFUNCTION()
	void OnRepHpChanged();
};
