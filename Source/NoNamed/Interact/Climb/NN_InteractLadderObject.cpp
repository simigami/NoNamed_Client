#include "NN_InteractLadderObject.h"

#include "NN_ClimbDataAsset.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "UObject/UObjectGlobals.h"

bool UNN_InteractLadderObject::IsInteractorFacingLadder(const FNN_InteractRequestContext* RequestCtx) const
{
	if (!RequestCtx || !RequestCtx->Instigator || !SpawnedActor)
	{
		return false;
	}

	const AActor* Instigator = RequestCtx->Instigator;
	const FVector LadderFront = SpawnedActor->GetActorForwardVector();
	const FVector LadderLocation = SpawnedActor->GetActorLocation();
	const FVector InstigatorLocation = Instigator->GetActorLocation();
	const FVector ToLadder = (LadderLocation - InstigatorLocation).GetSafeNormal2D();

	if (ToLadder.X <= ToLadderTolerance.X &&
		ToLadder.Y <= ToLadderTolerance.Y &&
		ToLadder.Z <= ToLadderTolerance.Z)
	{
		return true;
	}

	return FVector::DotProduct(ToLadder, LadderFront) >= LadderCtx.MountFacingDotThreshold;
}

FVector UNN_InteractLadderObject::GetClimbUpVector_Implementation() const
{
	if (const UNN_ClimbDataAsset* ClimbData = Cast<UNN_ClimbDataAsset>(GetInteractData()))
	{
		return ClimbData->ResolveClimbVector(SpawnedActor);
	}

	const UNN_ClimbDataAsset* DefaultClimbData = GetDefault<UNN_ClimbDataAsset>();
	return DefaultClimbData->ResolveClimbVector(SpawnedActor);
}

bool UNN_InteractLadderObject::IsInteractorPhysicsValid(const FNN_InteractRequestContext* RequestCtx) const
{
	if (!RequestCtx || !RequestCtx->Instigator)
	{
		return false;
	}

	const ACharacter* Character = Cast<ACharacter>(RequestCtx->Instigator);
	if (!Character)
	{
		return false;
	}

	const UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return false;
	}

	const EMovementMode MovementMode = MovementComp->MovementMode;
	const bool bValidMovementMode = MovementMode == MOVE_None || MovementMode == MOVE_Walking;
	if (!bValidMovementMode)
	{
		return false;
	}

	const float MaxMountSpeedSquared = FMath::Square(LadderCtx.MountMaxSpeed);
	return MovementComp->Velocity.SizeSquared() <= MaxMountSpeedSquared;
}

bool UNN_InteractLadderObject::CanInteract(const FNN_InteractRequestContext* RequestCtx) const
{
	if (!Super::CanInteract(RequestCtx))
	{
		return false;
	}
	
	if (!IsInteractorPhysicsValid(RequestCtx))
	{
		return false;
	}

	if (!IsInteractorFacingLadder(RequestCtx))
	{
		return false;
	}

	return true;
}

void UNN_InteractLadderObject::TryInteract(const FNN_InteractRequestContext* RequestCtx)
{
	Super::TryInteract(RequestCtx);
}

void UNN_InteractLadderObject::FallbackInteract(const FNN_InteractRequestContext* RequestCtx)
{
	Super::FallbackInteract(RequestCtx);
}

void UNN_InteractLadderObject::HandleInteract(const FNN_InteractRequestContext* RequestCtx)
{
	Super::HandleInteract(RequestCtx);
}

void UNN_InteractLadderObject::BuildInteractResponse(
	const FNN_InteractRequestContext* RequestCtx,
	FNN_InteractResponseContext& OutResponseCtx) const
{
	OutResponseCtx.Type = ENN_InteractionType::Enter;
	OutResponseCtx.LocomotionMode = ENN_LocomotionMode::Ladder;
	OutResponseCtx.TargetActor = SpawnedActor;
}

void UNN_InteractLadderObject::BuildInteractEndResponse(
	const FNN_InteractRequestContext* RequestCtx,
	FNN_InteractResponseContext& OutResponseCtx) const
{
	Super::BuildInteractEndResponse(RequestCtx, OutResponseCtx);
	OutResponseCtx.Type = ENN_InteractionType::Exit;
	OutResponseCtx.LocomotionMode = ENN_LocomotionMode::Default;
	OutResponseCtx.TargetActor = SpawnedActor;
}

bool UNN_InteractLadderObject::CanExit(const FNN_InteractRequestContext* RequestCtx) const
{
	if (!Super::CanExit(RequestCtx))
	{
		return false;
	}

	const ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(RequestCtx->Instigator);
	if (!Character)
	{
		return false;
	}

	return Character->GetCharacterState() == ENN_CharacterState::ECS_Climb;
}

void UNN_InteractLadderObject::TryExit(const FNN_InteractRequestContext* RequestCtx)
{
	if (!CanExit(RequestCtx))
	{
		return;
	}

	EndInteract(RequestCtx);
}
