// Copyright Epic Games, Inc. All Rights Reserved.

#include "NN_PlayerController.h"
#include "NN_PlayerCameraManager.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NoNamed/Core/NN_GameState.h"
#include "NoNamed/Dev/NN_CheatManager.h"
#include "NoNamed/Subsystem/NN_BotSpawnSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ANN_PlayerController::ANN_PlayerController()
{
	PlayerCameraManagerClass = ANN_PlayerCameraManager::StaticClass();

	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextFinder(
		TEXT("/Game/NN/Input/IMC_Default.IMC_Default"));
	if (MappingContextFinder.Succeeded())
	{
		DefaultMappingContext = MappingContextFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Jump.IA_Jump"));
	if (JumpActionFinder.Succeeded())
	{
		JumpAction = JumpActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Look.IA_Look"));
	if (LookActionFinder.Succeeded())
	{
		LookAction = LookActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Move.IA_Move"));
	if (MoveActionFinder.Succeeded())
	{
		MoveAction = MoveActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> FireActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Fire.IA_Fire"));
	if (FireActionFinder.Succeeded())
	{
		FireAction = FireActionFinder.Object;
	}
	
	static ConstructorHelpers::FObjectFinder<UInputAction> ReloadActionFinder(
	TEXT("/Game/NN/Input/Actions/IA_Reload.IA_Reload"));
	if (ReloadActionFinder.Succeeded())
	{
		ReloadAction = ReloadActionFinder.Object;
	}
	
	this->CheatClass = UNN_CheatManager::StaticClass();
}

void ANN_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ANN_PlayerController::ServerSpawnBots_Implementation(int32 Count)
{
	HandleSpawnBots(Count);
}

void ANN_PlayerController::HandleSpawnBots(int32 Count) const
{
	APawn* NNPawn = this->GetPawn();

	if (!NNPawn)
	{
		return;
	}
	
	if (ANN_GameState* GS = Cast<ANN_GameState>(GetWorld()->GetGameState()))
	{
		const auto& Bots = GS->GetBotDataAssets();
		UNN_BotSpawnSubsystem* BotSpawnSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UNN_BotSpawnSubsystem>();
		
		if (!Bots.IsEmpty() && BotSpawnSubsystem)
		{
			for (int32 i = 0; i < Count; ++i)
			{
				const FTransform SpawnTransform = NNPawn->GetActorTransform();
				BotSpawnSubsystem->SpawnBot(Bots[FMath::RandRange(0, Bots.Num() - 1)], GetWorld(), SpawnTransform);
			}
		}
	}
}

void ANN_PlayerController::CheatSpawnBots(int32 Count)
{
	if (HasAuthority())
	{
		HandleSpawnBots(Count);
		return;
	}
	
	ServerSpawnBots(Count);
}

bool ANN_PlayerController::CalcTeleportTarget(FVector& OutTargetLocation) const
{
	const APawn* NNPawn = GetPawn();
	if (!NNPawn)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * 10000.0f;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CheatTeleport), false, NNPawn);

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, Params))
	{
		OutTargetLocation = Hit.ImpactPoint;
	}
	else
	{
		OutTargetLocation = TraceEnd;
	}

	return true;
}

void ANN_PlayerController::HandleTeleport(const FVector& TargetLocation)
{
	ACharacter* NNCharacter = Cast<ACharacter>(GetPawn());
	if (!NNCharacter)
	{
		return;
	}

	FVector TeleportLocation = TargetLocation;
	if (const UCapsuleComponent* Capsule = NNCharacter->GetCapsuleComponent())
	{
		TeleportLocation.Z += Capsule->GetScaledCapsuleHalfHeight();
	}

	NNCharacter->SetActorLocation(TeleportLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (UCharacterMovementComponent* Movement = NNCharacter->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
}

void ANN_PlayerController::ServerTeleport_Implementation(const FVector TargetLocation)
{
	HandleTeleport(TargetLocation);
}

void ANN_PlayerController::CheatTeleport()
{
	FVector TargetLocation = FVector::ZeroVector;
	if (!CalcTeleportTarget(TargetLocation))
	{
		return;
	}

	if (HasAuthority())
	{
		HandleTeleport(TargetLocation);
		return;
	}

	ServerTeleport(TargetLocation);
}
