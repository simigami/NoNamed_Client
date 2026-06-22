#include "NN_InteractActorBase.h"

#include "DrawDebugHelpers.h"
#include "NN_InteractDataAsset.h"
#include "NN_InteractObjectBase.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Character/NN_InteractionComponent.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "NoNamed/Core/NN_ObjectBase.h"
#include "NoNamed/Data/NN_DataAsset.h"

ANN_InteractActorBase::ANN_InteractActorBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	CapsuleCollision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));

	bCanInteract = false;
}

#if WITH_EDITOR
bool ANN_InteractActorBase::ShouldTickIfViewportsOnly() const
{
	return EditorDataAsset && EditorDataAsset->Debug.bIsTraceShowOnEditor;
}
#endif

void ANN_InteractActorBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	if (!EditorDataAsset)
	{
		return;
	}
	
	FNN_ObjectSpawnContext Context;
	EditorDataAsset->BuildSpawnContext(Context);
	ApplySpawnContext(Context);

#if WITH_EDITOR
	SetActorTickEnabled(EditorDataAsset->Debug.bIsTraceShowOnEditor);
#endif
}

void ANN_InteractActorBase::OnComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
}

void ANN_InteractActorBase::TryExit(const FNN_InteractRequestContext* RequestCtx)
{
	if (UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(SourceObject))
	{
		InteractObj->TryExit(RequestCtx);
	}
}

bool ANN_InteractActorBase::IsActorInteractingWithMe(const ANN_CharacterBase* Character) const
{
	if (!Character || !Character->InteractionDetectorComp)
	{
		return false;
	}

	return Character->InteractionDetectorComp->GetInteractActor() == this;
}

void ANN_InteractActorBase::BeginPlay()
{
	Super::BeginPlay();

	const UWorld* World = GetWorld();
	const bool bTraceShowOnEditor = EditorDataAsset ? EditorDataAsset->Debug.bIsTraceShowOnEditor : false;
	const bool bIsPIE = World ? World->IsPlayInEditor() : false;

	if (EditorDataAsset && bTraceShowOnEditor)
	{
		if (World && bIsPIE)
		{
			SetActorTickEnabled(true);
		}
	}
	
	if (!SourceObject && EditorDataAsset)
	{
		SourceObject = EditorDataAsset->CreateInstance(this);
		if (SourceObject)
		{
			SourceObject.Get()->SpawnedActor = this;
			BindSourceObject(SourceObject);
		}
	}
}

void ANN_InteractActorBase::ApplySpawnContext(const FNN_ObjectSpawnContext& Context)
{
	Super::ApplySpawnContext(Context);
	
	// TODO Need Case Check or FInstancedStruct
	ApplyCollisionContext(static_cast<const FNN_InteractableObjectSpawnContext&>(Context));
}

void ANN_InteractActorBase::ApplyCollisionContext(const FNN_InteractableObjectSpawnContext& Context) const
{
	BoxCollision->SetHiddenInGame(true);
	SphereCollision->SetHiddenInGame(true);
	CapsuleCollision->SetHiddenInGame(true);
	
	switch(Context.InteractCtx.Range.Shape)
	{
	case ENN_InteractCollisionShape::Box:
		BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BoxCollision->SetBoxExtent(Context.InteractCtx.Range.BoxExtent);
		BoxCollision->SetHiddenInGame(false);
		break;
	case ENN_InteractCollisionShape::Sphere:
		SphereCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SphereCollision->SetSphereRadius(Context.InteractCtx.Range.SphereRadius);
		SphereCollision->SetHiddenInGame(false);
		break;
	case ENN_InteractCollisionShape::Capsule:
		CapsuleCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		CapsuleCollision->SetCapsuleRadius(Context.InteractCtx.Range.CapsuleRadius);
		CapsuleCollision->SetCapsuleHalfHeight(Context.InteractCtx.Range.CapsuleHalfHeight);
		CapsuleCollision->SetHiddenInGame(false);
		break;
	}
}

void ANN_InteractActorBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	DrawInteractRangeDebug();
}

FTransform ANN_InteractActorBase::GetRangeWorldTransform(const FNN_InteractRangeTransform& Range) const
{
	FTransform AnchorTransform = GetActorTransform();
	switch (Range.Anchor)
	{
	case ENN_InteractRangeAnchor::StaticMesh:
		if (VisualMesh)
		{
			AnchorTransform = VisualMesh->GetComponentTransform();
		}
		break;
	case ENN_InteractRangeAnchor::SkeletalMesh:
		if (VisualSkeletalMesh)
		{
			AnchorTransform = VisualSkeletalMesh->GetComponentTransform();
		}
		break;
	default:
		break;
	}

	const FTransform RelativeTransform(Range.RelativeRotation, Range.RelativeLocation);
	return RelativeTransform * AnchorTransform;
}

void ANN_InteractActorBase::DrawInteractRangeDebug() const
{
	if (!EditorDataAsset || !EditorDataAsset->Debug.bIsTraceShowOnEditor)
	{
		return;
	}

	const UWorld* World = GetWorld();
#if WITH_EDITOR
	const bool bCanDrawInWorld = World && (World->IsPlayInEditor() || World->WorldType == EWorldType::Editor);
#else
	const bool bCanDrawInWorld = World != nullptr;
#endif
	if (!bCanDrawInWorld)
	{
		return;
	}

	const FNN_InteractRangeTransform& Range = EditorDataAsset->InteractCtx.Range;
	const FTransform RangeTransform = GetRangeWorldTransform(Range);
	const FVector Center = RangeTransform.GetLocation();
	const FQuat Rotation = RangeTransform.GetRotation();
	const FColor DebugColor = FColor::Cyan;
	constexpr float LifeTime = 0.0f;
	constexpr float Thickness = 2.0f;

	switch (Range.Shape)
	{
	case ENN_InteractCollisionShape::Sphere:
		DrawDebugSphere(World, Center, Range.SphereRadius, 16, DebugColor, false, LifeTime, 0, Thickness);
		break;
	case ENN_InteractCollisionShape::Box:
		DrawDebugBox(World, Center, Range.BoxExtent, Rotation, DebugColor, false, LifeTime, 0, Thickness);
		break;
	case ENN_InteractCollisionShape::Capsule:
		DrawDebugCapsule(World, Center, Range.CapsuleHalfHeight, Range.CapsuleRadius, Rotation, DebugColor, false, LifeTime, 0, Thickness);
		break;
	default:
		break;
	}
}
