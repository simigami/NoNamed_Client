#include "NN_InteractObjectBase.h"

#include "NN_InteractDataAsset.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Character/NN_InteractionComponent.h"
#include "NoNamed/Core/NN_ActorBase.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

const UNN_InteractDataAsset* UNN_InteractObjectBase::GetInteractData() const
{
	return Cast<UNN_InteractDataAsset>(DataAsset);
}

const FNN_InteractContext* UNN_InteractObjectBase::GetInteractCtx() const
{
	const UNN_InteractDataAsset* InteractData = GetInteractData();
	return InteractData ? &InteractData->InteractCtx  : nullptr;
}

bool UNN_InteractObjectBase::CanInteract(const FNN_InteractRequestContext* RequestCtx) const
{
	const FNN_InteractContext* Ctx = GetInteractCtx();
	if (!Ctx || !RequestCtx || !RequestCtx->Instigator || !SpawnedActor)
	{
		return false;
	}

	const AActor* Instigator = RequestCtx->Instigator;

	if (!IsInteractorInRange(Instigator, *Ctx))
	{
		return false;
	}

	if (!PassesMaxUsersLimit(Instigator, *Ctx))
	{
		return false;
	}

	if (!PassesUsageLimits(*Ctx))
	{
		return false;
	}

	return true;
}

void UNN_InteractObjectBase::TryInteract(const FNN_InteractRequestContext* RequestCtx)
{
	if (!CanInteract(RequestCtx))
	{
		FallbackInteract(RequestCtx);
		return;
	}

	HandleInteract(RequestCtx);
}

void UNN_InteractObjectBase::FallbackInteract(const FNN_InteractRequestContext* RequestCtx)
{
}

void UNN_InteractObjectBase::HandleInteract(const FNN_InteractRequestContext* RequestCtx)
{
	if (!RequestCtx || !RequestCtx->Instigator)
	{
		return;
	}

	FNN_InteractRequestContext SessionCtx = *RequestCtx;
	if (SessionCtx.Key.IsEmpty())
	{
		SessionCtx.Key = RequestCtx->Instigator->GetName();
	}
	SessionCtx.InteractStartTime = FDateTime::Now();
	SessionCtx.InteractingTime = SessionCtx.InteractStartTime;
	InteractingActors.Add(SessionCtx.Key, SessionCtx);

	if (ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(RequestCtx->Instigator))
	{
		if (UNN_InteractionComponent* Detector = Character->InteractionDetectorComp)
		{
			if (ANN_InteractActorBase* InteractActor = Cast<ANN_InteractActorBase>(SpawnedActor))
			{
				Detector->SetInteractActor(InteractActor);
			}
		}
	}

	Interact(&SessionCtx);
}

void UNN_InteractObjectBase::Interact(const FNN_InteractRequestContext* RequestCtx)
{
	++TotalUseCount;
	LastInteractionTime = FPlatformTime::Seconds();

	if (!RequestCtx)
	{
		return;
	}

	const FString LookupKey = RequestCtx->Key.IsEmpty() && RequestCtx->Instigator
		? RequestCtx->Instigator->GetName()
		: RequestCtx->Key;

	if (FNN_InteractRequestContext* ActiveSession = InteractingActors.Find(LookupKey))
	{
		++ActiveSession->UseCount;
		ActiveSession->InteractingTime = FDateTime::Now();
	}

	FNN_InteractResponseContext ResponseCtx;
	BuildInteractResponse(RequestCtx, ResponseCtx);

	if (ResponseCtx.Type != ENN_InteractionType::None)
	{
		NotifyInteractSuccess(RequestCtx, ResponseCtx);
	}
}

void UNN_InteractObjectBase::BuildInteractResponse(
	const FNN_InteractRequestContext* RequestCtx,
	FNN_InteractResponseContext& OutResponseCtx) const
{
}

void UNN_InteractObjectBase::NotifyInteractSuccess(
	const FNN_InteractRequestContext* RequestCtx,
	const FNN_InteractResponseContext& ResponseCtx) const
{
	if (!RequestCtx)
	{
		return;
	}

	if (ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(RequestCtx->Instigator))
	{
		Character->OnInteractSuccessSignature.Broadcast(ResponseCtx);
	}
}

bool UNN_InteractObjectBase::CanExit(const FNN_InteractRequestContext* RequestCtx) const
{
	if (!RequestCtx || !RequestCtx->Instigator)
	{
		return false;
	}

	const FString LookupKey = RequestCtx->Key.IsEmpty()
		? RequestCtx->Instigator->GetName()
		: RequestCtx->Key;

	return InteractingActors.Contains(LookupKey);
}

void UNN_InteractObjectBase::TryExit(const FNN_InteractRequestContext* RequestCtx)
{
	if (!CanExit(RequestCtx))
	{
		return;
	}

	EndInteract(RequestCtx);
}

void UNN_InteractObjectBase::EndInteract(const FNN_InteractRequestContext* RequestCtx)
{
	if (!RequestCtx)
	{
		return;
	}

	const FString LookupKey = RequestCtx->Key.IsEmpty() && RequestCtx->Instigator
		? RequestCtx->Instigator->GetName()
		: RequestCtx->Key;

	InteractingActors.Remove(LookupKey);

	FNN_InteractResponseContext ResponseCtx;
	BuildInteractEndResponse(RequestCtx, ResponseCtx);

	if (ResponseCtx.Type != ENN_InteractionType::None)
	{
		NotifyInteractEnd(RequestCtx, ResponseCtx);
	}

	if (ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(RequestCtx->Instigator))
	{
		if (UNN_InteractionComponent* Detector = Character->InteractionDetectorComp)
		{
			Detector->ClearInteractActor();
		}
	}
}

void UNN_InteractObjectBase::BuildInteractEndResponse(
	const FNN_InteractRequestContext* RequestCtx,
	FNN_InteractResponseContext& OutResponseCtx) const
{
	if (RequestCtx)
	{
		OutResponseCtx.EndReason = RequestCtx->EndReason;
	}
}

void UNN_InteractObjectBase::NotifyInteractEnd(
	const FNN_InteractRequestContext* RequestCtx,
	const FNN_InteractResponseContext& ResponseCtx) const
{
	if (!RequestCtx)
	{
		return;
	}

	if (ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(RequestCtx->Instigator))
	{
		Character->OnInteractEndSignature.Broadcast(ResponseCtx);
	}
}

bool UNN_InteractObjectBase::IsInteractorInRange(const AActor* Instigator, const FNN_InteractContext& Ctx) const
{
	const FNN_InteractRangeTransform& Range = Ctx.Range;
	const FTransform RangeWorldTransform = GetRangeWorldTransform(Range);

	if (Range.RangeCalcType == ENN_InteractRangeCalcType::CollisionOnly)
	{
		return IsInteractorInsideCollisionVolume(Instigator, RangeWorldTransform, Range);
	}

	auto TestWorldPoint = [this, &RangeWorldTransform, &Range](const FVector& WorldPoint) -> bool
	{
		return IsPointInsideRangeByCalcType(WorldPoint, RangeWorldTransform, Range);
	};

	if (TestWorldPoint(Instigator->GetActorLocation()))
	{
		return true;
	}

	if (const ACharacter* Character = Cast<ACharacter>(Instigator))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			const FVector CapsuleUp = Capsule->GetUpVector();
			const float CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
			const FVector CapsuleCenter = Capsule->GetComponentLocation();

			if (TestWorldPoint(CapsuleCenter + CapsuleUp * CapsuleHalfHeight)
				|| TestWorldPoint(CapsuleCenter - CapsuleUp * CapsuleHalfHeight))
			{
				return true;
			}
		}
	}

	return false;
}

bool UNN_InteractObjectBase::IsInteractorInsideCollisionVolume(
	const AActor* Instigator,
	const FTransform& RangeWorldTransform,
	const FNN_InteractRangeTransform& Range) const
{
	const auto TestOverlap = [this, &RangeWorldTransform, &Range](const FVector& WorldPoint, const float ExpandRadius) -> bool
	{
		const FVector LocalPoint = RangeWorldTransform.InverseTransformPosition(WorldPoint);
		return IsPointInsideCollisionShape(LocalPoint, Range, ExpandRadius);
	};

	float ExpandRadius = 0.0f;
	FVector CapsuleUp = FVector::UpVector;
	FVector CapsuleCenter = Instigator->GetActorLocation();
	float CapsuleHalfHeight = 0.0f;

	if (const ACharacter* Character = Cast<ACharacter>(Instigator))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			ExpandRadius = Capsule->GetScaledCapsuleRadius();
			CapsuleUp = Capsule->GetUpVector();
			CapsuleCenter = Capsule->GetComponentLocation();
			CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	if (TestOverlap(CapsuleCenter, ExpandRadius))
	{
		return true;
	}

	if (CapsuleHalfHeight > 0.0f)
	{
		if (TestOverlap(CapsuleCenter + CapsuleUp * CapsuleHalfHeight, ExpandRadius)
			|| TestOverlap(CapsuleCenter - CapsuleUp * CapsuleHalfHeight, ExpandRadius))
		{
			return true;
		}
	}

	return false;
}

bool UNN_InteractObjectBase::IsPointInsideRangeByCalcType(
	const FVector& WorldPoint,
	const FTransform& RangeWorldTransform,
	const FNN_InteractRangeTransform& Range) const
{
	switch (Range.RangeCalcType)
	{
	case ENN_InteractRangeCalcType::XYOnly:
	{
		const FVector RangeCenter = RangeWorldTransform.GetLocation();
		const FVector2D Delta(WorldPoint.X - RangeCenter.X, WorldPoint.Y - RangeCenter.Y);

		switch (Range.Shape)
		{
		case ENN_InteractCollisionShape::Sphere:
			return Delta.SizeSquared() <= FMath::Square(Range.SphereRadius);
		case ENN_InteractCollisionShape::Capsule:
			return Delta.SizeSquared() <= FMath::Square(Range.CapsuleRadius);
		case ENN_InteractCollisionShape::Box:
		{
			const FVector LocalPoint = RangeWorldTransform.InverseTransformPosition(WorldPoint);
			return FMath::Abs(LocalPoint.X) <= Range.BoxExtent.X
				&& FMath::Abs(LocalPoint.Y) <= Range.BoxExtent.Y;
		}
		default:
			return false;
		}
	}
	case ENN_InteractRangeCalcType::XYZ:
	{
		const FVector LocalPoint = RangeWorldTransform.InverseTransformPosition(WorldPoint);
		return IsPointInsideCollisionShape(LocalPoint, Range, 0.0f);
	}
	default:
		return false;
	}
}

bool UNN_InteractObjectBase::PassesMaxUsersLimit(const AActor* Instigator, const FNN_InteractContext& Ctx) const
{
	const ENN_InteractMaxUsers MaxUsers = Ctx.Range.MaxUsers;

	if (MaxUsers == ENN_InteractMaxUsers::Zero)
	{
		return false;
	}

	if (MaxUsers == ENN_InteractMaxUsers::Unlimited)
	{
		return true;
	}

	for (const TPair<FString, FNN_InteractRequestContext>& Pair : InteractingActors)
	{
		if (Pair.Value.Instigator == Instigator)
		{
			return true;
		}
	}

	return InteractingActors.Num() < static_cast<uint8>(MaxUsers);
}

bool UNN_InteractObjectBase::PassesUsageLimits(const FNN_InteractContext& Ctx) const
{
	switch (Ctx.UsageType)
	{
	case ENN_InteractUsageType::Unlimited:
		return true;
	case ENN_InteractUsageType::Once:
		if (Ctx.MaxUseCount > 0 && TotalUseCount >= Ctx.MaxUseCount)
		{
			return false;
		}
		return true;
	case ENN_InteractUsageType::Cooldown:
		if (Ctx.InteractionInterval <= 0.0f)
		{
			return true;
		}
		return (FPlatformTime::Seconds() - LastInteractionTime) >= Ctx.InteractionInterval;
	default:
		return false;
	}
}

FTransform UNN_InteractObjectBase::GetRangeWorldTransform(const FNN_InteractRangeTransform& Range) const
{
	const AActor* Actor = SpawnedActor;
	if (!Actor)
	{
		return FTransform::Identity;
	}

	FTransform AnchorTransform = Actor->GetActorTransform();
	if (const ANN_ActorBase* NNActor = Cast<ANN_ActorBase>(Actor))
	{
		switch (Range.Anchor)
		{
		case ENN_InteractRangeAnchor::StaticMesh:
			if (NNActor->VisualMesh)
			{
				AnchorTransform = NNActor->VisualMesh->GetComponentTransform();
			}
			break;
		case ENN_InteractRangeAnchor::SkeletalMesh:
			if (NNActor->VisualSkeletalMesh)
			{
				AnchorTransform = NNActor->VisualSkeletalMesh->GetComponentTransform();
			}
			break;
		default:
			break;
		}
	}

	const FTransform RelativeTransform(Range.RelativeRotation, Range.RelativeLocation);
	return RelativeTransform * AnchorTransform;
}

bool UNN_InteractObjectBase::IsPointInsideCollisionShape(
	const FVector& LocalPoint,
	const FNN_InteractRangeTransform& Range,
	const float ExpandRadius) const
{
	switch (Range.Shape)
	{
	case ENN_InteractCollisionShape::Sphere:
		return LocalPoint.SizeSquared() <= FMath::Square(Range.SphereRadius + ExpandRadius);
	case ENN_InteractCollisionShape::Box:
		return FMath::Abs(LocalPoint.X) <= Range.BoxExtent.X + ExpandRadius
			&& FMath::Abs(LocalPoint.Y) <= Range.BoxExtent.Y + ExpandRadius
			&& FMath::Abs(LocalPoint.Z) <= Range.BoxExtent.Z + ExpandRadius;
	case ENN_InteractCollisionShape::Capsule:
	{
		const float ClampedZ = FMath::Clamp(LocalPoint.Z, -Range.CapsuleHalfHeight, Range.CapsuleHalfHeight);
		const FVector ClosestPointOnAxis(0.0f, 0.0f, ClampedZ);
		return FVector::DistSquared(LocalPoint, ClosestPointOnAxis) <= FMath::Square(Range.CapsuleRadius + ExpandRadius);
	}
	default:
		return false;
	}
}
