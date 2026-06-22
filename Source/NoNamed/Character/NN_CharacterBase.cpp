// Copyright Epic Games, Inc. All Rights Reserved.

#include "NN_CharacterBase.h"
#include "NN_PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "Nonamed/Core/NN_ObjectBase.h"
#include "Nonamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Character/NN_EquipmentComponent.h"
#include "NoNamed/Character/NN_InteractionComponent.h"
#include "NoNamed/Character/NN_ClimbComponent.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "NoNamed/Interact/NN_InteractObjectBase.h"
#include "NoNamed/Character/NN_CharacterAnimInstance.h"
#include "NoNamed/Item/NN_InventoryComponent.h"
#include "NoNamed/Weapon/NN_WeaponObjectBase.h"
#include "Net/UnrealNetwork.h"

ANN_CharacterBase::ANN_CharacterBase()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	BaseEyeHeight = 64.0f;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = false;
	Movement->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	Movement->JumpZVelocity = 420.0f;
	Movement->AirControl = 0.2f;
	Movement->MaxWalkSpeed = 600.0f;
	Movement->MinAnalogWalkSpeed = 20.0f;
	Movement->MaxAcceleration = 2048.0f;
	Movement->BrakingDecelerationWalking = 2000.0f;
	Movement->BrakingFrictionFactor = 1.0f;
	Movement->GroundFriction = 8.0f;
	Movement->GravityScale = 1.0f;
	Movement->NavAgentProps.bCanCrouch = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, BaseEyeHeight));
	FirstPersonCamera->bUsePawnControlRotation = true;

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetOwnerNoSee(true);
		MeshComponent->bCastDynamicShadow = true;
		MeshComponent->bCastHiddenShadow = true;
	}

	InventoryComp = CreateDefaultSubobject<UNN_InventoryComponent>(TEXT("InventoryComp"));
	EquipmentComp = CreateDefaultSubobject<UNN_EquipmentComponent>(TEXT("EquipmentComp"));
	InteractionDetectorComp = CreateDefaultSubobject<UNN_InteractionComponent>(TEXT("InteractionDetectorComp"));
	ClimbComp = CreateDefaultSubobject<UNN_ClimbComponent>(TEXT("ClimbComp"));
}

void ANN_CharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ANN_CharacterBase, CharacterStateContext, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ANN_CharacterBase, RepVisualState, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME(ANN_CharacterBase, Hp);

}

void ANN_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	OnInteractSuccessSignature.AddUObject(this, &ANN_CharacterBase::OnInteractSuccess);
	OnInteractEndSignature.AddUObject(this, &ANN_CharacterBase::OnInteractEnd);

	if (InteractionDetectorComp)
	{
		InteractionDetectorComp->OnInteractActorChangedSignature.AddUObject(this,&ANN_CharacterBase::OnInteractActorReplicationChanged);
	}

	ApplyReplicatedVisualState();
}

void ANN_CharacterBase::OnInteractSuccess(const FNN_InteractResponseContext& ResponseCtx)
{
	SetLocomotionMode(ResponseCtx.LocomotionMode);

	if (ResponseCtx.bUseAnimation && ResponseCtx.Montage)
	{
		PlayAnimMontage(ResponseCtx.Montage);
	}

	if (ResponseCtx.LocomotionMode == ENN_LocomotionMode::Ladder)
	{
		if (const ANN_InteractActorBase* InteractActor = Cast<ANN_InteractActorBase>(ResponseCtx.TargetActor))
		{
			if (UNN_InteractObjectBase* InteractObject = Cast<UNN_InteractObjectBase>(InteractActor->SourceObject))
			{
				if (ClimbComp)
				{
					ClimbComp->BeginClimb(InteractObject);
				}
			}
		}
	}
}

void ANN_CharacterBase::OnInteractEnd(const FNN_InteractResponseContext& ResponseCtx)
{
	if (ResponseCtx.bUseAnimation && ResponseCtx.Montage)
	{
		PlayAnimMontage(ResponseCtx.Montage);
	}

	if (ClimbComp && ResponseCtx.Type == ENN_InteractionType::Exit)
	{
		ClimbComp->StopClimbState();
	}

	SetLocomotionMode(ResponseCtx.LocomotionMode);
}

void ANN_CharacterBase::OnInteractActorReplicationChanged(const FNN_InteractActorChangedContext& Context)
{
	// TODO: need to validate specific interactor first, then execute
	if (ClimbComp)
	{
		ClimbComp->HandleInteractActorReplicationChanged(Context);
	}
}

void ANN_CharacterBase::ApplyLocomotionMode(ENN_LocomotionMode NewMode)
{
	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		if (UNN_CharacterAnimInstance* AnimInstance = Cast<UNN_CharacterAnimInstance>(CharacterMesh->GetAnimInstance()))
		{
			AnimInstance->SetLocomotionMode(NewMode);
		}
	}
}

void ANN_CharacterBase::SetLocomotionMode(ENN_LocomotionMode NewMode)
{
	ApplyLocomotionMode(NewMode);
}

void ANN_CharacterBase::BindSourceObject(UNN_ObjectBase* InSourceObject)
{
	SourceObject = InSourceObject;
}

void ANN_CharacterBase::ApplySpawnContext(const FNN_ObjectSpawnContext& Context)
{
	ApplyIdentityContext(Context.IdentityCtx);
	ApplyMeshContext(Context.MeshCtx);
}

void ANN_CharacterBase::ApplySpawnContext(const FNN_CharacterObjectSpawnContext& Context)
{
	ApplySpawnContext(static_cast<const FNN_ObjectSpawnContext&>(Context));
	ApplyAnimationContext(Context.AnimationCtx);

	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

void ANN_CharacterBase::ApplyIdentityContext(const FNN_ObjectIdentityContext& Identity)
{
	ObjectId = Identity.ObjectId;
	DisplayName = Identity.DisplayName;
}

void ANN_CharacterBase::ApplyMeshContext(const FNN_ObjectMeshContext& OutMesh)
{
	if (HasAuthority())
	{
		ApplyReplicatedVisualState();
		
		RepVisualState.SkeletalMesh = OutMesh.SkeletalMesh;
		RepVisualState.MeshRelativeLocation = OutMesh.RelativeLocation;
		RepVisualState.MeshRelativeRotation = OutMesh.RelativeRotation;
		RepVisualState.bMeshVisible = RepVisualState.SkeletalMesh != nullptr;
		++RepVisualState.Revision;
	}

	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		if (OutMesh.SkeletalMesh)
		{
			ApplyReplicatedVisualState();
		}
	}
}

void ANN_CharacterBase::ApplyCharacterAnimation(const FNN_CharacterAnimationContext& AnimContext)
{
	AnimBlueprintClass = AnimContext.AnimBlueprintClass;
	DefaultHitMontage = AnimContext.DefaultHitMontage;
	DefaultDeathMontage = AnimContext.DefaultDeathMontage;

	if (HasAuthority())
	{
		RepVisualState.AnimBlueprintClass = AnimContext.AnimBlueprintClass;
		++RepVisualState.Revision;
	}

	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		ApplyReplicatedVisualState();

		if (CharacterMesh->GetAnimInstance())
		{
			UE_LOG(LogTemp, Log, TEXT("ANN_CharacterBase::ApplyCharacterAnimation - Applied AnimInstance Class successfully."));
		}
	}
}

void ANN_CharacterBase::ApplyReplicatedVisualState()
{
	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		CharacterMesh->SetSkeletalMesh(RepVisualState.SkeletalMesh);

		if (RepVisualState.AnimBlueprintClass)
		{
			CharacterMesh->SetAnimInstanceClass(RepVisualState.AnimBlueprintClass);
		}

		CharacterMesh->SetRelativeLocation(RepVisualState.MeshRelativeLocation);
		CharacterMesh->SetRelativeRotation(RepVisualState.MeshRelativeRotation);
		CharacterMesh->SetVisibility(RepVisualState.bMeshVisible && RepVisualState.SkeletalMesh != nullptr);
		CacheInitialMeshOffset(RepVisualState.MeshRelativeLocation, RepVisualState.MeshRelativeRotation);
	}
}

void ANN_CharacterBase::OnRep_CharacterVisualState()
{
	ApplyReplicatedVisualState();
}

void ANN_CharacterBase::OnRep_CharacterState()
{
	switch (CharacterStateContext.CharacterState)
	{
	case ENN_CharacterState::ECS_Climb:
		if (ClimbComp)
		{
			ClimbComp->OnReplicatedEnterClimb();
		}
		OnCharacterStateChangedSignature.Broadcast(CharacterStateContext.CharacterState);
		break;

	case ENN_CharacterState::ECS_Default:
		if (ClimbComp)
		{
			ClimbComp->StopClimbVisualState();
		}
		OnCharacterStateChangedSignature.Broadcast(CharacterStateContext.CharacterState);
		break;

	default:
		break;
	}
}

void ANN_CharacterBase::RequestChangeCharacterState(ENN_CharacterState NewState)
{
	if (HasAuthority())
	{
		ChangeState(NewState);
		return;
	}

	ServerChangeCharacterState(NewState);
}

void ANN_CharacterBase::ChangeState(ENN_CharacterState NewState)
{
	CharacterStateContext = FNN_CharacterStateContext(NewState);
	OnRep_CharacterState();
}

void ANN_CharacterBase::ServerChangeCharacterState_Implementation(ENN_CharacterState NewState)
{
	ChangeState(NewState);
}

UNN_WeaponObjectBase* ANN_CharacterBase::GetEquippedWeapon() const
{
	if (const UNN_EquipmentComponent* EquipComp = FindComponentByClass<UNN_EquipmentComponent>())
	{
		return EquipComp->GetEquippedWeapon();
	}

	return nullptr;
}

void ANN_CharacterBase::RequestApplyDamage(int32 DamageAmount)
{
	if (HasAuthority())
	{
		TryChangeHp(static_cast<float>(DamageAmount));
		return;
	}
	
	ServerChangeHp(static_cast<float>(DamageAmount));
}

void ANN_CharacterBase::OnRepHpChanged()
{
	if (Hp <= ZeroHp)
	{
		// TODO: Handle Death Anim Delegate
	}
}

void ANN_CharacterBase::ApplyAnimationContext(const FNN_CharacterAnimationContext& AnimContext)
{
	ApplyCharacterAnimation(AnimContext);
}

void ANN_CharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		const ANN_PlayerController* PlayerController = Cast<ANN_PlayerController>(GetController());
		if (!PlayerController)
		{
			return;
		}

		if (PlayerController->JumpAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->JumpAction, ETriggerEvent::Started, this,  &ACharacter::Jump);
			EnhancedInputComponent->BindAction(PlayerController->JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}

		if (PlayerController->MoveAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->MoveAction, ETriggerEvent::Triggered, this, &ANN_CharacterBase::Move);
		}

		if (PlayerController->LookAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->LookAction, ETriggerEvent::Triggered, this, &ANN_CharacterBase::Look);
		}

		if (PlayerController->FireAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Started, this, &ANN_CharacterBase::RequestStartFire);
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Completed, this, &ANN_CharacterBase::RequestStopFire);
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Canceled, this, &ANN_CharacterBase::RequestStopFire);
		}
		
		if (PlayerController->ReloadAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->ReloadAction, ETriggerEvent::Triggered, this, &ANN_CharacterBase::RequestReload);
		}

		if (PlayerController->InteractAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->InteractAction, ETriggerEvent::Started, this, &ANN_CharacterBase::RequestInteract);
		}

		if (ClimbComp)
		{
			ClimbComp->BindInput(EnhancedInputComponent, PlayerController);
		}
	}
}

void ANN_CharacterBase::RequestStartFire()
{
	if (HasAuthority())
	{
		TryStartFire();
		return;
	}

	ServerStartFire();
}

void ANN_CharacterBase::RequestStopFire()
{
	if (HasAuthority())
	{
		TryStopFire();
		return;
	}

	ServerStopFire();
}

void ANN_CharacterBase::RequestReload()
{
	if (HasAuthority())
	{
		TryReload();
		return;
	}
	
	ServerStartReload();
}

void ANN_CharacterBase::RequestInteract()
{
	if (IsDead())
	{
		return;
	}

	if (InteractionDetectorComp)
	{
		InteractionDetectorComp->TryPerformInteraction();
	}
}

void ANN_CharacterBase::ServerStartFire_Implementation()
{
	TryStartFire();
}

void ANN_CharacterBase::ServerStopFire_Implementation()
{
	TryStopFire();
}

void ANN_CharacterBase::ServerStartReload_Implementation()
{
	TryReload();
}

void ANN_CharacterBase::ServerChangeHp_Implementation(float DamageAmount)
{
	TryChangeHp(DamageAmount);
}

void ANN_CharacterBase::ServerInteract_Implementation(AActor* TargetActor)
{
	if (IsDead() || !TargetActor)
	{
		return;
	}

	ANN_InteractActorBase* InteractActor = Cast<ANN_InteractActorBase>(TargetActor);
	if (InteractActor)
	{
		UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(InteractActor->SourceObject);
		if (InteractObj)
		{
			FNN_InteractRequestContext RequestCtx;
			RequestCtx.Instigator = this;
			RequestCtx.Key = GetName();

			InteractObj->TryInteract(&RequestCtx);
		}
	}
}

bool ANN_CharacterBase::CanStartFire() const
{
	if (IsDead())
	{
		return false;
	}

	return GetEquippedWeapon() != nullptr;
}

void ANN_CharacterBase::TryStartFire()
{
	if (!CanStartFire())
	{
		FallbackStartFire();
		return;
	}

	HandleStartFire();
}

void ANN_CharacterBase::FallbackStartFire()
{
}

void ANN_CharacterBase::HandleStartFire()
{
	StartFire();
}

void ANN_CharacterBase::StartFire()
{
	if (UNN_WeaponObjectBase* Weapon = GetEquippedWeapon())
	{
		if (!Weapon->TryStartFire())
		{
			FallbackStartFire();
			return;
		}
		
		ChangeState(ENN_CharacterState::ECS_Shoot);
	}
}

bool ANN_CharacterBase::CanStopFire() const
{
	return GetEquippedWeapon() != nullptr;
}

void ANN_CharacterBase::TryStopFire()
{
	if (!CanStopFire())
	{
		FallbackStopFire();
		return;
	}

	HandleStopFire();
}

void ANN_CharacterBase::FallbackStopFire()
{
}

void ANN_CharacterBase::HandleStopFire()
{
	StopFire();
}

void ANN_CharacterBase::StopFire()
{
	if (UNN_WeaponObjectBase* Weapon = GetEquippedWeapon())
	{
		if (!Weapon->TryStopFire())
		{
			FallbackStartFire();
			return;
		}
		
		ChangeState(ENN_CharacterState::ECS_Idle);
	}
}

bool ANN_CharacterBase::CanReload() const
{
	if (IsDead())
	{
		return false;
	}

	const UNN_WeaponObjectBase* Weapon = GetEquippedWeapon();
	return Weapon && Weapon->CanReload();
}

void ANN_CharacterBase::TryReload()
{
	if (!CanReload())
	{
		FallbackReload();
		return;
	}

	HandleReload();
}

void ANN_CharacterBase::FallbackReload()
{
}

void ANN_CharacterBase::HandleReload()
{
	Reload();
}

void ANN_CharacterBase::Reload()
{
	ChangeState(ENN_CharacterState::ECS_Reload);
	
	if (UNN_WeaponObjectBase* Weapon = GetEquippedWeapon())
	{
		Weapon->TryReload();
	}
}

bool ANN_CharacterBase::CanChangeHp(float DamageAmount) const
{
	return !IsDead() && DamageAmount > 0.0f;
}

void ANN_CharacterBase::TryChangeHp(float DamageAmount)
{
	if (!CanChangeHp(DamageAmount))
	{
		FallbackChangeHp(DamageAmount);
		return;
	}

	HandleChangeHp(DamageAmount);
}

void ANN_CharacterBase::FallbackChangeHp(float DamageAmount)
{
}

void ANN_CharacterBase::HandleChangeHp(float DamageAmount)
{
	ChangeHp(DamageAmount);
}

void ANN_CharacterBase::ChangeHp(float DamageAmount)
{
	Hp = FMath::Clamp(Hp - static_cast<int32>(DamageAmount), ZeroHp, MaxHp);
}

void ANN_CharacterBase::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (!Controller || MovementVector.IsNearlyZero()) return;

	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MovementVector.X);
	AddMovementInput(RightDirection, MovementVector.Y);
}

void ANN_CharacterBase::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (!Controller || LookAxisVector.IsNearlyZero()) return;

	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}
