#include "NN_InteractionComponent.h"
#include "NoNamed/Character/NN_ClimbComponent.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "NoNamed/Interact/NN_InteractObjectBase.h"
#include "NoNamed/Interact/NN_InteractDataAsset.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

UNN_InteractionComponent::UNN_InteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UNN_InteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNN_InteractionComponent, InteractActor);
}

void UNN_InteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	// Interaction focus trace runs only for the locally controlled pawn.
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn && OwnerPawn->IsLocallyControlled())
	{
		GetWorld()->GetTimerManager().SetTimer(
			TraceTimerHandle,
			this,
			&UNN_InteractionComponent::PerformInteractionTrace,
			TraceInterval,
			true
		);
	}
}

void UNN_InteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(TraceTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void UNN_InteractionComponent::PerformInteractionTrace()
{
	ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	if (!OwnerChar)
	{
		return;
	}

	FVector TraceStart;
	FRotator TraceRotation;

	ANN_CharacterBase* NNChar = Cast<ANN_CharacterBase>(OwnerChar);
	if (NNChar && NNChar->FirstPersonCamera)
	{
		TraceStart = NNChar->FirstPersonCamera->GetComponentLocation();
		TraceRotation = NNChar->FirstPersonCamera->GetComponentRotation();
	}
	else
	{
		OwnerChar->GetActorEyesViewPoint(TraceStart, TraceRotation);
	}

	FVector TraceEnd = TraceStart + (TraceRotation.Vector() * TraceDistance);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerChar);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	ANN_InteractActorBase* HitInteractActor = nullptr;
	bool bCanInteractWithHit = false;

	if (bHit && HitResult.GetActor())
	{
		HitInteractActor = Cast<ANN_InteractActorBase>(HitResult.GetActor());
		if (HitInteractActor)
		{
			UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(HitInteractActor->SourceObject);
			if (InteractObj)
			{
				const FString InteractorKey = OwnerChar->GetName();
				const bool bAlreadyInteracting = IsAlreadyInteractingWith(HitInteractActor);

				if (bAlreadyInteracting)
				{
					bCanInteractWithHit = false;
				}
				else
				{
					FNN_InteractRequestContext RequestCtx;
					RequestCtx.Instigator = OwnerChar;
					RequestCtx.Key = InteractorKey;

					bCanInteractWithHit = InteractObj->CanInteract(&RequestCtx);
				}
			}
		}
	}

	if (bDrawTraceDebug)
	{
		const UWorld* World = GetWorld();
		if (World && World->IsPlayInEditor())
		{
			const FVector DrawEnd = bHit ? HitResult.ImpactPoint : TraceEnd;
			const FColor TraceColor = bCanInteractWithHit
				? FColor::Green
				: (HitInteractActor ? FColor::Yellow : (bHit ? FColor::Red : FColor(128, 128, 128)));
			constexpr float Thickness = 1.5f;
			const float LifeTime = TraceInterval + 0.05f;

			DrawDebugLine(World, TraceStart, DrawEnd, TraceColor, false, LifeTime, 0, Thickness);

			if (bHit)
			{
				DrawDebugPoint(World, HitResult.ImpactPoint, 8.0f, TraceColor, false, LifeTime);
			}
		}
	}

	if (FocusedActor != HitInteractActor)
	{
		if (FocusedActor)
		{
			FocusedActor->bCanInteract = false;
		}

		FocusedActor = HitInteractActor;

		if (FocusedActor && bCanInteractWithHit)
		{
			FocusedActor->bCanInteract = true;

			FString PromptText = TEXT("Interact");
			if (UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(FocusedActor->SourceObject))
			{
				if (const UNN_InteractDataAsset* InteractData = InteractObj->GetInteractData())
				{
					PromptText = InteractData->Identity.DisplayName.ToString();
				}
			}

			UpdateInteractionUI(true, PromptText);
		}
		else
		{
			if (FocusedActor)
			{
				FocusedActor->bCanInteract = false;
			}
			FocusedActor = nullptr;
			UpdateInteractionUI(false);
		}
	}
	else if (FocusedActor)
	{
		if (bCanInteractWithHit != FocusedActor->bCanInteract)
		{
			FocusedActor->bCanInteract = bCanInteractWithHit;
			if (bCanInteractWithHit)
			{
				FString PromptText = TEXT("Interact");
				if (UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(FocusedActor->SourceObject))
				{
					if (const UNN_InteractDataAsset* InteractData = InteractObj->GetInteractData())
					{
						PromptText = InteractData->Identity.DisplayName.ToString();
					}
				}

				UpdateInteractionUI(true, PromptText);
			}
			else
			{
				UpdateInteractionUI(false);
			}
		}
	}
}

void UNN_InteractionComponent::TryPerformInteraction()
{
	if (!FocusedActor)
	{
		return;
	}

	ANN_CharacterBase* OwnerChar = Cast<ANN_CharacterBase>(GetOwner());
	if (!OwnerChar)
	{
		return;
	}

	if (OwnerChar->HasAuthority())
	{
		if (UNN_InteractObjectBase* InteractObj = Cast<UNN_InteractObjectBase>(FocusedActor->SourceObject))
		{
			FNN_InteractRequestContext RequestCtx;
			RequestCtx.Instigator = OwnerChar;
			RequestCtx.Key = OwnerChar->GetName();

			InteractObj->TryInteract(&RequestCtx);
		}
	}
	else
	{
		OwnerChar->ServerInteract(FocusedActor);
	}
}

bool UNN_InteractionComponent::IsAlreadyInteractingWith(const ANN_InteractActorBase* HitInteractActor) const
{
	return InteractActor != nullptr && InteractActor == HitInteractActor;
}

void UNN_InteractionComponent::SetInteractActor(ANN_InteractActorBase* InInteractActor)
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	InteractActor = InInteractActor;
	OnRep_InteractActor();
}

void UNN_InteractionComponent::ClearInteractActor()
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	InteractActor = nullptr;
	OnRep_InteractActor();
}

void UNN_InteractionComponent::OnRep_InteractActor()
{
	if (ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(GetOwner()))
	{
		if (UNN_ClimbComponent* ClimbComp = Character->GetClimbComp())
		{
			ClimbComp->OnInteractActorUpdated();
		}
	}
}

void UNN_InteractionComponent::UpdateInteractionUI(bool bShowPrompt, const FString& PromptText)
{
}
