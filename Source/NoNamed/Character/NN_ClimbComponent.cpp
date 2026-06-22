#include "NN_ClimbComponent.h"

#include "NN_CharacterAnimInstance.h"
#include "NN_CharacterBase.h"
#include "NN_PlayerController.h"
#include "EnhancedInputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NoNamed/Character/NN_InteractionComponent.h"
#include "NoNamed/Interact/Climb/NN_InteractLadderObject.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "NoNamed/Interact/NN_InteractObjectBase.h"
#include "NoNamed/Interact/Climb/NN_ClimbDataAsset.h"
#include "NoNamed/Interface/NN_ClimbableObjectInterface.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UObjectGlobals.h"

UNN_ClimbComponent::UNN_ClimbComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

void UNN_ClimbComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateLadderAnimState();
}

void UNN_ClimbComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNN_ClimbComponent, bClimbSpeedUp);
}

UNN_InteractObjectBase* UNN_ClimbComponent::ResolveCurrentInteractObject() const
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || !Character->InteractionDetectorComp)
	{
		return nullptr;
	}

	const ANN_InteractActorBase* InteractActor = Character->InteractionDetectorComp->GetInteractActor();
	if (!InteractActor)
	{
		return nullptr;
	}

	return Cast<UNN_InteractObjectBase>(InteractActor->SourceObject);
}

UNN_InteractObjectBase* UNN_ClimbComponent::GetCurrentInteractObject() const
{
	return ResolveCurrentInteractObject();
}

bool UNN_ClimbComponent::IsClimbing() const
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || !Character->InteractionDetectorComp)
	{
		return false;
	}

	const ANN_InteractActorBase* InteractActor = Character->InteractionDetectorComp->GetInteractActor();
	if (!InteractActor)
	{
		return false;
	}

	if (const UNN_InteractObjectBase* InteractObject = ResolveCurrentInteractObject())
	{
		return InteractObject->GetClass()->ImplementsInterface(UNN_ClimbableObjectInterface::StaticClass());
	}

	return Character->GetCharacterState() == ENN_CharacterState::ECS_Climb;
}

bool UNN_ClimbComponent::IsClimbableInteractActor(const ANN_InteractActorBase* InteractActor) const
{
	if (!InteractActor)
	{
		return false;
	}

	const UNN_InteractObjectBase* InteractObject = Cast<UNN_InteractObjectBase>(InteractActor->SourceObject);
	return InteractObject
		&& InteractObject->GetClass()->ImplementsInterface(UNN_ClimbableObjectInterface::StaticClass());
}

void UNN_ClimbComponent::HandleInteractActorReplicationChanged(const FNN_InteractActorChangedContext& Context)
{
	if (!Context.ActiveInteractActor)
	{
		const ANN_CharacterBase* Character = GetOwnerCharacter();
		if (Character && Character->GetCharacterState() == ENN_CharacterState::ECS_Climb)
		{
			StopClimbVisualState();
		}
		return;
	}

	if (!IsClimbableInteractActor(Context.ActiveInteractActor))
	{
		return;
	}

	OnInteractActorUpdated();
}

void UNN_ClimbComponent::OnInteractActorUpdated()
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	const ANN_InteractActorBase* InteractActor = Character && Character->InteractionDetectorComp
		? Character->InteractionDetectorComp->GetInteractActor()
		: nullptr;

	if (!IsClimbing() || !InteractActor || !IsClimbableInteractActor(InteractActor))
	{
		return;
	}

	ApplyInitialAttachment(InteractActor);
}

void UNN_ClimbComponent::BindInput(UEnhancedInputComponent* EnhancedInputComponent, const ANN_PlayerController* PlayerController)
{
	if (!EnhancedInputComponent || !PlayerController)
	{
		return;
	}

	if (PlayerController->ClimbUpAction)
	{
		EnhancedInputComponent->BindAction(PlayerController->ClimbUpAction, ETriggerEvent::Triggered, this, &UNN_ClimbComponent::RequestClimbUp);
	}

	if (PlayerController->ClimbDownAction)
	{
		EnhancedInputComponent->BindAction(PlayerController->ClimbDownAction, ETriggerEvent::Triggered, this, &UNN_ClimbComponent::RequestClimbDown);
	}

	if (PlayerController->ClimbJumpAction)
	{
		EnhancedInputComponent->BindAction(PlayerController->ClimbJumpAction, ETriggerEvent::Started, this, &UNN_ClimbComponent::RequestClimbJump);
	}

	if (PlayerController->ClimbSpeedUpAction)
	{
		EnhancedInputComponent->BindAction(PlayerController->ClimbSpeedUpAction, ETriggerEvent::Started, this, &UNN_ClimbComponent::RequestClimbSpeedUp);
		EnhancedInputComponent->BindAction(PlayerController->ClimbSpeedUpAction, ETriggerEvent::Completed, this, &UNN_ClimbComponent::RequestClimbSpeedUpOff);
	}
}

void UNN_ClimbComponent::BeginClimb(UNN_InteractObjectBase* InteractObject)
{
	if (!InteractObject || !InteractObject->GetClass()->ImplementsInterface(UNN_ClimbableObjectInterface::StaticClass()))
	{
		return;
	}

	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !Character->HasAuthority())
	{
		return;
	}

	ApplyInitialAttachment(InteractObject->SpawnedActor);
	Character->RequestChangeCharacterState(ENN_CharacterState::ECS_Climb);
	SetComponentTickEnabled(true);
	UpdateLadderAnimState();
}

void UNN_ClimbComponent::RequestClimbUp()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !IsClimbing())
	{
		return;
	}

	HandleClimbUp();
}

void UNN_ClimbComponent::RequestClimbDown()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !IsClimbing())
	{
		return;
	}

	HandleClimbDown();
}

void UNN_ClimbComponent::RequestClimbJump()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !IsClimbing())
	{
		return;
	}

	if (Character->HasAuthority())
	{
		ClimbJump();
		return;
	}

	ServerClimbJump();
}

void UNN_ClimbComponent::RequestClimbSpeedUp()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !IsClimbing())
	{
		return;
	}

	if (Character->HasAuthority())
	{
		ClimbSpeedUpOn();
		return;
	}

	ServerClimbSpeedUp();
}

void UNN_ClimbComponent::RequestClimbSpeedUpOff()
{
	if (!IsClimbing())
	{
		return;
	}

	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	if (Character->HasAuthority())
	{
		ClimbSpeedUpOff();
		return;
	}

	ServerClimbSpeedUpOff();
}

void UNN_ClimbComponent::HandleClimbUp()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	const FVector ClimbUpVector = GetCurrentClimbUpVector();
	if (ClimbUpVector.IsNearlyZero())
	{
		return;
	}

	Character->AddMovementInput(ClimbUpVector, 1.0f);
	UpdateLadderAnimState();
}

void UNN_ClimbComponent::HandleClimbDown()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	const FVector ClimbUpVector = GetCurrentClimbUpVector();
	if (ClimbUpVector.IsNearlyZero())
	{
		return;
	}

	Character->AddMovementInput(-ClimbUpVector, 1.0f);
	UpdateLadderAnimState();
}

void UNN_ClimbComponent::ClimbJump()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || Character->IsDead() || !IsClimbing())
	{
		return;
	}

	bClimbSpeedUp = false;
	EndClimb();
	Character->Jump();
}

void UNN_ClimbComponent::ClimbSpeedUpOn()
{
	if (!IsClimbing())
	{
		return;
	}

	bClimbSpeedUp = true;
	ConfigureClimbMovement();
}

void UNN_ClimbComponent::ClimbSpeedUpOff()
{
	bClimbSpeedUp = false;
	ConfigureClimbMovement();
}

void UNN_ClimbComponent::OnRep_ClimbSpeedUp()
{
	if (IsClimbing())
	{
		ConfigureClimbMovement();
	}
}

void UNN_ClimbComponent::StopClimbVisualState()
{
	bClimbSpeedUp = false;
	ClimbAnimPlayRate = 0.0f;
	SetComponentTickEnabled(false);

	if (UNN_CharacterAnimInstance* AnimInstance = GetCharacterAnimInstance())
	{
		AnimInstance->ResetClimbAnimState();
	}
}

void UNN_ClimbComponent::OnReplicatedEnterClimb()
{
	SetComponentTickEnabled(true);
	ConfigureClimbMovement();

	if (UNN_CharacterAnimInstance* AnimInstance = GetCharacterAnimInstance())
	{
		AnimInstance->SetLocomotionMode(ENN_LocomotionMode::Ladder);
	}

	UpdateLadderAnimState();
}

void UNN_ClimbComponent::StopClimbState()
{
	StopClimbVisualState();
	RestoreClimbMovementSettings();

	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || !Character->HasAuthority())
	{
		return;
	}

	Character->RequestChangeCharacterState(ENN_CharacterState::ECS_Default);

	if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
	{
		MovementComp->SetMovementMode(MOVE_Walking);
	}
}

void UNN_ClimbComponent::EndClimb()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	if (Character->HasAuthority() && Character->InteractionDetectorComp)
	{
		if (ANN_InteractActorBase* InteractActor = Character->InteractionDetectorComp->GetInteractActor())
		{
			FNN_InteractRequestContext RequestCtx;
			RequestCtx.Instigator = Character;
			RequestCtx.Key = Character->GetName();
			RequestCtx.EndReason = ENN_InteractEndReason::JumpExit;
			InteractActor->TryExit(&RequestCtx);
			return;
		}
	}

	StopClimbState();
}

FVector UNN_ClimbComponent::GetCurrentClimbUpVector() const
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	if (Character && Character->InteractionDetectorComp)
	{
		if (const ANN_InteractActorBase* InteractActor = Character->InteractionDetectorComp->GetInteractActor())
		{
			return GetClimbVector(InteractActor);
		}
	}

	return FVector::UpVector;
}

FVector UNN_ClimbComponent::GetClimbVector(const ANN_InteractActorBase* InteractActor) const
{
	if (!InteractActor)
	{
		return FVector::UpVector;
	}

	if (const UNN_InteractObjectBase* InteractObject = Cast<UNN_InteractObjectBase>(InteractActor->SourceObject))
	{
		if (InteractObject->GetClass()->ImplementsInterface(UNN_ClimbableObjectInterface::StaticClass()))
		{
			return INN_ClimbableObjectInterface::Execute_GetClimbUpVector(InteractObject).GetSafeNormal();
		}

		if (const UNN_ClimbDataAsset* ClimbData = Cast<UNN_ClimbDataAsset>(InteractObject->GetInteractData()))
		{
			return ClimbData->ResolveClimbVector(InteractActor);
		}
	}

	const UNN_ClimbDataAsset* DefaultClimbData = GetDefault<UNN_ClimbDataAsset>();
	return DefaultClimbData->ResolveClimbVector(InteractActor);
}

ANN_CharacterBase* UNN_ClimbComponent::GetOwnerCharacter() const
{
	return Cast<ANN_CharacterBase>(GetOwner());
}

void UNN_ClimbComponent::ApplyInitialAttachment(const AActor* ClimbTarget)
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character || !ClimbTarget)
	{
		return;
	}

	const FVector ToClimbSurface = (ClimbTarget->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
	if (!ToClimbSurface.IsNearlyZero())
	{
		Character->SetActorRotation(ToClimbSurface.Rotation());
	}

	if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
	{
		MovementComp->StopMovementImmediately();
	}

	ConfigureClimbMovement();
}

float UNN_ClimbComponent::GetEffectiveMaxClimbSpeed() const
{
	return MaxClimbSpeed * (bClimbSpeedUp ? ClimbSpeedUpMultiplier : 1.0f);
}

void UNN_ClimbComponent::ConfigureClimbMovement()
{
	if (!IsClimbing())
	{
		return;
	}

	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	if (!bHasCachedMovementSettings)
	{
		CachedMaxFlySpeed = MovementComp->MaxFlySpeed;
		bHasCachedMovementSettings = true;
	}

	MovementComp->SetMovementMode(MOVE_Flying);
	MovementComp->MaxFlySpeed = GetEffectiveMaxClimbSpeed();
}

void UNN_ClimbComponent::RestoreClimbMovementSettings()
{
	if (!bHasCachedMovementSettings)
	{
		return;
	}

	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
	{
		MovementComp->MaxFlySpeed = CachedMaxFlySpeed;
	}

	CachedMaxFlySpeed = 0.0f;
	bHasCachedMovementSettings = false;
}

bool UNN_ClimbComponent::IsClimbingLadder() const
{
	if (!IsClimbing())
	{
		return false;
	}

	const UNN_InteractObjectBase* InteractObject = ResolveCurrentInteractObject();
	return InteractObject && InteractObject->IsA<UNN_InteractLadderObject>();
}

float UNN_ClimbComponent::GetCurrentClimbSpeed() const
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return 0.0f;
	}

	const FVector ClimbUpVector = GetCurrentClimbUpVector();
	if (ClimbUpVector.IsNearlyZero())
	{
		return 0.0f;
	}

	return FVector::DotProduct(Character->GetVelocity(), ClimbUpVector);
}

UNN_CharacterAnimInstance* UNN_ClimbComponent::GetCharacterAnimInstance() const
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return nullptr;
	}

	if (USkeletalMeshComponent* CharacterMesh = Character->GetMesh())
	{
		return Cast<UNN_CharacterAnimInstance>(CharacterMesh->GetAnimInstance());
	}

	return nullptr;
}

void UNN_ClimbComponent::UpdateLadderAnimState()
{
	UNN_CharacterAnimInstance* AnimInstance = GetCharacterAnimInstance();
	if (!AnimInstance)
	{
		return;
	}

	if (!IsClimbingLadder())
	{
		ClimbAnimPlayRate = 0.0f;
		if (AnimInstance->GetLocomotionMode() != ENN_LocomotionMode::Default || AnimInstance->IsClimbingLadder())
		{
			AnimInstance->ResetClimbAnimState();
		}
		return;
	}

	const float CurrentSpeed = GetCurrentClimbSpeed();
	ClimbAnimPlayRate = MaxClimbSpeed > KINDA_SMALL_NUMBER
		? FMath::Abs(CurrentSpeed) / MaxClimbSpeed
		: 0.0f;

	AnimInstance->SetLadderClimbAnimState(true, ClimbAnimPlayRate);
}

void UNN_ClimbComponent::ServerClimbJump_Implementation()
{
	ClimbJump();
}

void UNN_ClimbComponent::ServerClimbSpeedUp_Implementation()
{
	ClimbSpeedUpOn();
}

void UNN_ClimbComponent::ServerClimbSpeedUpOff_Implementation()
{
	ClimbSpeedUpOff();
}
