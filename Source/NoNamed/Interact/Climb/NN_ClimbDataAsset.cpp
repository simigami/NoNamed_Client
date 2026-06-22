#include "NN_ClimbDataAsset.h"

#include "NoNamed/Core/NN_ActorBase.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

UNN_ObjectBase* UNN_ClimbDataAsset::CreateInstance(UObject* Outer)
{
	return Super::CreateInstance(Outer);
}

FVector UNN_ClimbDataAsset::ResolveAxisVector(const AActor* ClimbActor, ENN_ClimbVectorAxis Axis) const
{
	if (!ClimbActor)
	{
		return FVector::UpVector;
	}

	const ANN_ActorBase* ActorBase = Cast<ANN_ActorBase>(ClimbActor);
	const USceneComponent* BasisComponent = nullptr;

	if (ActorBase)
	{
		if (ActorBase->VisualSkeletalMesh && ActorBase->VisualSkeletalMesh->GetSkinnedAsset())
		{
			BasisComponent = ActorBase->VisualSkeletalMesh;
		}
		else if (ActorBase->VisualMesh && ActorBase->VisualMesh->GetStaticMesh())
		{
			BasisComponent = ActorBase->VisualMesh;
		}
	}

	if (BasisComponent)
	{
		switch (Axis)
		{
		case ENN_ClimbVectorAxis::Forward:
			return BasisComponent->GetForwardVector();
		case ENN_ClimbVectorAxis::Right:
			return BasisComponent->GetRightVector();
		case ENN_ClimbVectorAxis::Up:
		default:
			return BasisComponent->GetUpVector();
		}
	}

	switch (Axis)
	{
	case ENN_ClimbVectorAxis::Forward:
		return ClimbActor->GetActorForwardVector();
	case ENN_ClimbVectorAxis::Right:
		return ClimbActor->GetActorRightVector();
	case ENN_ClimbVectorAxis::Up:
	default:
		return ClimbActor->GetActorUpVector();
	}
}

FVector UNN_ClimbDataAsset::ResolveClimbVector(const AActor* ClimbActor) const
{
	if (!ClimbActor)
	{
		return FVector::UpVector;
	}

	FVector ClimbVector = ResolveAxisVector(ClimbActor, ClimbCtx.ClimbVectorAxis).GetSafeNormal();
	if (ClimbCtx.bNegateClimbVector)
	{
		ClimbVector *= -1.0f;
	}

	return ClimbVector;
}
