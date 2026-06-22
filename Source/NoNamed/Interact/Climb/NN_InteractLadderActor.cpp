#include "NN_InteractLadderActor.h"

#include "Components/BoxComponent.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"

ANN_InteractLadderActor::ANN_InteractLadderActor()
{
	TopExitVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("TopExitVolume"));
	TopExitVolume->SetupAttachment(GetRootComponent());
	TopExitVolume->SetBoxExtent(TopExitVolumeExtent);
	TopExitVolume->SetRelativeLocation(TopExitVolumeOffset);
	ConfigureExitVolume(TopExitVolume);

	BottomExitVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BottomExitVolume"));
	BottomExitVolume->SetupAttachment(GetRootComponent());
	BottomExitVolume->SetBoxExtent(BottomExitVolumeExtent);
	BottomExitVolume->SetRelativeLocation(BottomExitVolumeOffset);
	ConfigureExitVolume(BottomExitVolume);
}

void ANN_InteractLadderActor::BeginPlay()
{
	Super::BeginPlay();

	TopExitVolume->OnComponentBeginOverlap.AddDynamic(this, &ANN_InteractLadderActor::OnTopExitVolumeBeginOverlap);
	BottomExitVolume->OnComponentBeginOverlap.AddDynamic(this, &ANN_InteractLadderActor::OnBottomExitVolumeBeginOverlap);
}

void ANN_InteractLadderActor::OnTopExitVolumeBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	HandleExitVolumeOverlap(OtherActor);
}

void ANN_InteractLadderActor::OnBottomExitVolumeBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	HandleExitVolumeOverlap(OtherActor);
}

void ANN_InteractLadderActor::HandleExitVolumeOverlap(AActor* OtherActor)
{
	ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(OtherActor);
	if (!Character || !Character->HasAuthority())
	{
		return;
	}

	if (!IsActorInteractingWithMe(Character))
	{
		return;
	}

	FNN_InteractRequestContext RequestCtx;
	RequestCtx.Instigator = Character;
	RequestCtx.Key = Character->GetName();
	TryExit(&RequestCtx);
}

void ANN_InteractLadderActor::ConfigureExitVolume(UBoxComponent* ExitVolume) const
{
	if (!ExitVolume)
	{
		return;
	}

	ExitVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExitVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExitVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ExitVolume->SetGenerateOverlapEvents(true);
	ExitVolume->SetHiddenInGame(true);
}
