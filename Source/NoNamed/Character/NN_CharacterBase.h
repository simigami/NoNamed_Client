// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NN_CharacterObjectBase.h"
#include "GameFramework/Character.h"
#include "NoNamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Data/NN_DataAsset.h"
#include "NoNamed/Interface/NN_CombatCharacterInterface.h"
#include "NoNamed/Interface/NN_ObjectActorInterface.h"
#include "NoNamed/types.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "NN_CharacterBase.generated.h"

class UNN_WeaponDataAsset;
class UNN_WeaponObjectBase;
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
class UNN_InteractionComponent;
class UNN_ClimbComponent;
class USkeletalMesh;
struct FNN_InteractActorChangedContext;

UENUM(BlueprintType)
enum class ENN_CharacterState : uint8
{
	ECS_None = 0	UMETA(DisplayName = "None"),
	ECS_Default		UMETA(DisplayName = "Default"),
	ECS_Idle				UMETA(DisplayName = "Idle"),
	ECS_Move			UMETA(DisplayName = "Move"),
	ECS_Shoot			UMETA(DisplayName = "Shoot"),
	ECS_Reload		UMETA(DisplayName = "Reload"),
	ECS_Interact		UMETA(DisplayName = "Interact"),
	ECS_Climb			UMETA(DisplayName = "Climb"),
	ECS_Dead			UMETA(DisplayName = "Dead"),
};

USTRUCT(BlueprintType)
struct FNN_CharacterStateContext
{
	GENERATED_BODY()
	
	FNN_CharacterStateContext() = default;
	FNN_CharacterStateContext(ENN_CharacterState InState) : CharacterState(InState), LastUpdateTime(FDateTime::Now())
	{
		
	}
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	ENN_CharacterState CharacterState = ENN_CharacterState::ECS_Default;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	FDateTime LastUpdateTime = FDateTime::Now();
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCharacterStateChanged, ENN_CharacterState);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInteractSuccessSignature, const FNN_InteractResponseContext&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInteractEndSignature, const FNN_InteractResponseContext&);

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
class NONAMED_API ANN_CharacterBase : public ACharacter, public INN_ObjectActorInterface, public INN_CombatCharacterInterface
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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NN")
	TObjectPtr<UNN_InteractionComponent> InteractionDetectorComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NN")
	TObjectPtr<UNN_ClimbComponent> ClimbComp;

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
	
	UNN_ClimbComponent* GetClimbComp() const { return ClimbComp; }
	void SetLocomotionMode(ENN_LocomotionMode NewMode);

	//~ Begin INN_ObjectActorInterface Interface
	virtual void ApplySpawnContext(const FNN_ObjectSpawnContext& Context) override;
	virtual void ApplySpawnContext(const FNN_CharacterObjectSpawnContext& Context);
	
	virtual void BindSourceObject(UNN_ObjectBase* InSourceObject) override;
	//~ End INN_ObjectActorInterface Interface

	/** Applies character animation data */
	virtual void ApplyCharacterAnimation(const FNN_CharacterAnimationContext& AnimContext);
	virtual void ApplyAnimationContext(const FNN_CharacterAnimationContext& AnimContext);
	
	void RequestApplyDamage(int32 DamageAmount);
	int32 GetHp() const { return Hp; }

	//~ Begin INN_CombatCharacterInterface Interface
	virtual bool CanStartFire() const override;
	virtual void TryStartFire() override;
	virtual void FallbackStartFire() override;
	virtual void HandleStartFire() override;
	virtual void StartFire() override;

	virtual bool CanStopFire() const override;
	virtual void TryStopFire() override;
	virtual void FallbackStopFire() override;
	virtual void HandleStopFire() override;
	virtual void StopFire() override;

	virtual bool CanReload() const override;
	virtual void TryReload() override;
	virtual void FallbackReload() override;
	virtual void HandleReload() override;
	virtual void Reload() override;

	virtual bool CanChangeHp(float DamageAmount) const override;
	virtual void TryChangeHp(float DamageAmount) override;
	virtual void FallbackChangeHp(float DamageAmount) override;
	virtual void HandleChangeHp(float DamageAmount) override;
	virtual void ChangeHp(float DamageAmount) override;
	//~ End INN_CombatCharacterInterface Interface
	
	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* TargetActor);

	void RequestChangeCharacterState(ENN_CharacterState NewState);
	ENN_CharacterState GetCharacterState() const { return CharacterStateContext.CharacterState; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	void RequestStartFire();
	void RequestStopFire();
	void RequestReload();
	void RequestInteract();

	void ApplyIdentityContext(const FNN_ObjectIdentityContext& Identity);
	void ApplyMeshContext(const FNN_ObjectMeshContext& Mesh);
	void OnInteractSuccess(const FNN_InteractResponseContext& ResponseCtx);
	void OnInteractEnd(const FNN_InteractResponseContext& ResponseCtx);
	void OnInteractActorReplicationChanged(const FNN_InteractActorChangedContext& Context);
	void ApplyLocomotionMode(ENN_LocomotionMode NewMode);

	UFUNCTION(Server, Reliable)
	void ServerStartFire();

	UFUNCTION(Server, Reliable)
	void ServerStopFire();
	
	UFUNCTION(Server, Reliable)
	void ServerStartReload();
	
	UFUNCTION(Server, Reliable)
	void ServerChangeHp(float DamageAmount);

	void ApplyReplicatedVisualState();

	UFUNCTION()
	void OnRep_CharacterVisualState();

	UFUNCTION()
	void OnRep_CharacterState();

	UPROPERTY(ReplicatedUsing = OnRep_CharacterVisualState, VisibleInstanceOnly, Category = "Replication|Visual")
	FNN_CharacterVisualRepState RepVisualState;
	
	void ChangeState(ENN_CharacterState NewState);

	UNN_WeaponObjectBase* GetEquippedWeapon() const;
	
public:
	bool IsDead() const { return Hp <= ZeroHp; }
	FOnCharacterStateChanged OnCharacterStateChangedSignature;
	FOnInteractSuccessSignature OnInteractSuccessSignature;
	FOnInteractEndSignature OnInteractEndSignature;
	
private:
	UPROPERTY(ReplicatedUsing=OnRep_CharacterState, VisibleInstanceOnly, Category="Replication|State")
	FNN_CharacterStateContext CharacterStateContext;

	UFUNCTION(Server, Reliable)
	void ServerChangeCharacterState(ENN_CharacterState NewState);
	
	const int32 MaxHp = 100;
	const int32 ZeroHp = 0;
	
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing=OnRepHpChanged, Category="Replication|Hp")
	int32 Hp = MaxHp;
	
	UFUNCTION()
	void OnRepHpChanged();
};
