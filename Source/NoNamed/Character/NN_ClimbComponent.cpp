#include "NN_ClimbComponent.h"

#include "NN_CharacterBase.h"
#include "NN_PlayerController.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NoNamed/Character/NN_InteractionComponent.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "NoNamed/Interact/NN_InteractObjectBase.h"
#include "NoNamed/Interact/Climb/NN_ClimbDataAsset.h"
#include "NoNamed/Interface/NN_ClimbableObjectInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UObjectGlobals.h"

UNN_ClimbComponent::UNN_ClimbComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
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

void UNN_ClimbComponent::OnInteractActorUpdated()
{
	const ANN_CharacterBase* Character = GetOwnerCharacter();
	const ANN_InteractActorBase* InteractActor = Character && Character->InteractionDetectorComp
		? Character->InteractionDetectorComp->GetInteractActor()
		: nullptr;

	if (!IsClimbing() || !InteractActor)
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

	const float Scale = bClimbSpeedUp ? ClimbSpeedUpMultiplier : 1.0f;
	const FVector ClimbUpVector = GetCurrentClimbUpVector();
	if (ClimbUpVector.IsNearlyZero())
	{
		return;
	}

	Character->AddMovementInput(ClimbUpVector, Scale);
}

void UNN_ClimbComponent::HandleClimbDown()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	const float Scale = bClimbSpeedUp ? ClimbSpeedUpMultiplier : 1.0f;
	const FVector ClimbUpVector = GetCurrentClimbUpVector();
	if (ClimbUpVector.IsNearlyZero())
	{
		return;
	}

	Character->AddMovementInput(-ClimbUpVector, Scale);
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
}

void UNN_ClimbComponent::ClimbSpeedUpOff()
{
	bClimbSpeedUp = false;
}

void UNN_ClimbComponent::EndClimb()
{
	ANN_CharacterBase* Character = GetOwnerCharacter();
	if (!Character)
	{
		return;
	}

	if (Character->HasAuthority())
	{
		if (UNN_InteractObjectBase* InteractObject = ResolveCurrentInteractObject())
		{
			FNN_InteractRequestContext RequestCtx;
			RequestCtx.Instigator = Character;
			RequestCtx.Key = Character->GetName();
			InteractObject->EndInteract(&RequestCtx);
		}
	}

	Character->RequestChangeCharacterState(ENN_CharacterState::ECS_Default);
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

void UNN_ClimbComponent::ApplyInitialAttachment(const AActor* ClimbTarget) const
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
		MovementComp->SetMovementMode(MOVE_Flying);
	}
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
