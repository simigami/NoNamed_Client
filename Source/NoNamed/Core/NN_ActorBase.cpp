#include "NN_ActorBase.h"
#include "NN_ObjectBase.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"

ANN_ActorBase::ANN_ActorBase()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(SceneRoot);

	VisualSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VisualSkeletalMesh"));
	VisualSkeletalMesh->SetupAttachment(SceneRoot);
	VisualSkeletalMesh->SetVisibility(false);
}

void ANN_ActorBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANN_ActorBase, RepStaticMesh);
	DOREPLIFETIME(ANN_ActorBase, RepSkeletalMesh);
	DOREPLIFETIME(ANN_ActorBase, bRepUseSkeletalMesh);
}

void ANN_ActorBase::BindSourceObject(UNN_ObjectBase* InSourceObject)
{
	SourceObject = InSourceObject;
}

void ANN_ActorBase::ApplySpawnContext(const FNN_ObjectSpawnContext& Context)
{
	ApplyIdentityContext(Context.IdentityCtx);
	ApplyMeshContext(Context.MeshCtx);
}

void ANN_ActorBase::ApplyIdentityContext(const FNN_ObjectIdentityContext& Identity)
{
	ObjectId = Identity.ObjectId;
	DisplayName = Identity.DisplayName;
}

void ANN_ActorBase::ApplyMeshContext(const FNN_ObjectMeshContext& Mesh)
{
	if (HasAuthority())
	{
		const bool bHasStaticMesh = Mesh.StaticMesh != nullptr;
		const bool bHasSkeletalMesh = Mesh.SkeletalMesh != nullptr;

		RepStaticMesh = Mesh.StaticMesh;
		RepSkeletalMesh = Mesh.SkeletalMesh;
		bRepUseSkeletalMesh = bHasSkeletalMesh && !bHasStaticMesh;
		ForceNetUpdate();
	}

	ApplyReplicatedVisualState();
}

void ANN_ActorBase::ApplyReplicatedVisualState()
{
	if (VisualMesh)
	{
		VisualMesh->SetStaticMesh(RepStaticMesh);
		VisualMesh->SetVisibility(!bRepUseSkeletalMesh && RepStaticMesh != nullptr);
	}

	if (VisualSkeletalMesh)
	{
		VisualSkeletalMesh->SetSkeletalMesh(RepSkeletalMesh);
		VisualSkeletalMesh->SetVisibility(bRepUseSkeletalMesh && RepSkeletalMesh != nullptr);
	}
}

void ANN_ActorBase::OnRep_VisualState()
{
	ApplyReplicatedVisualState();
}
