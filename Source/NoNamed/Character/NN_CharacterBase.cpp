// Copyright Epic Games, Inc. All Rights Reserved.

#include "NN_CharacterBase.h"
#include "NN_PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "NN_CharacterObjectBase.h"
#include "Nonamed/Core/NN_ObjectBase.h"
#include "Nonamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Character/NN_EquipmentComponent.h"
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
}

void ANN_CharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ANN_CharacterBase, RepVisualState, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME(ANN_CharacterBase, Hp);

}

void ANN_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Apply whatever state is currently known on this instance.
	ApplyReplicatedVisualState();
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

	// Bind AnimBlueprint class to the character skeletal mesh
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

void ANN_CharacterBase::ApplyDamage(int32 X)
{
	if (HasAuthority())
	{
		HandleChangeHp(X);
		return;
	}
	
	ServerChangeHp(X);
}

void ANN_CharacterBase::OnRepHpChanged()
{
	// TODO: Update Health UI
	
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
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Started, this, &ANN_CharacterBase::StartFire);
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Completed, this, &ANN_CharacterBase::StopFire);
			EnhancedInputComponent->BindAction(PlayerController->FireAction, ETriggerEvent::Canceled, this, &ANN_CharacterBase::StopFire);
		}
		
		if (PlayerController->ReloadAction)
		{
			EnhancedInputComponent->BindAction(PlayerController->ReloadAction, ETriggerEvent::Triggered, this, &ANN_CharacterBase::Reload);
		}
	}
}

void ANN_CharacterBase::StartFire()
{
	if (HasAuthority())
	{
		HandleStartFire();
		return;
	}

	// RPC
	ServerStartFire();
}

void ANN_CharacterBase::StopFire()
{
	if (HasAuthority())
	{
		HandleStopFire();
		return;
	}

	// RPC
	ServerStopFire();
}

void ANN_CharacterBase::ServerStartFire_Implementation()
{
	HandleStartFire();
}

void ANN_CharacterBase::ServerStopFire_Implementation()
{
	HandleStopFire();
}

void ANN_CharacterBase::ServerStartReload_Implementation()
{
	HandleStartReload();
}

void ANN_CharacterBase::ServerChangeHp_Implementation(float X)
{
	HandleChangeHp(X);
}

void ANN_CharacterBase::HandleStartFire()
{
	if (const UNN_EquipmentComponent* EquipComp = FindComponentByClass<UNN_EquipmentComponent>())
	{
		if (UNN_WeaponObjectBase* Weapon = EquipComp->GetEquippedWeapon())
		{
			Weapon->StartFire();
		}
	}
}

void ANN_CharacterBase::HandleStopFire()
{
	if (const UNN_EquipmentComponent* EquipComp = FindComponentByClass<UNN_EquipmentComponent>())
	{
		if (UNN_WeaponObjectBase* Weapon = EquipComp->GetEquippedWeapon())
		{
			Weapon->StopFire();
		}
	}
}

void ANN_CharacterBase::Reload()
{
	if (HasAuthority())
	{
		HandleStartReload();
		return;
	}
	
	// RPC
	ServerStartReload();
}

void ANN_CharacterBase::HandleStartReload()
{
	if (const UNN_EquipmentComponent* EquipComp = FindComponentByClass<UNN_EquipmentComponent>())
	{
		if (UNN_WeaponObjectBase* Weapon = EquipComp->GetEquippedWeapon())
		{
			Weapon->TryReload();
		}
	}
}

void ANN_CharacterBase::HandleChangeHp(float X)
{
	Hp = FMath::Clamp(Hp-X, ZeroHp, MaxHp);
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
