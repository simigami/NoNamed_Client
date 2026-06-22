// Copyright Epic Games, Inc. All Rights Reserved.

#include "NN_PlayerController.h"
#include "NN_CharacterBase.h"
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

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextFinder(
		TEXT("/Game/NN/Input/IMC_Default.IMC_Default"));
	if (DefaultMappingContextFinder.Succeeded())
	{
		MappingContextMap.Add(ENN_CharacterState::ECS_Default, DefaultMappingContextFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> ClimbMappingContextFinder(
		TEXT("/Game/NN/Input/IMC_Climb.IMC_Climb"));
	if (ClimbMappingContextFinder.Succeeded())
	{
		MappingContextMap.Add(ENN_CharacterState::ECS_Climb, ClimbMappingContextFinder.Object);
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

	static ConstructorHelpers::FObjectFinder<UInputAction> InteractActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Interact.IA_Interact"));
	if (InteractActionFinder.Succeeded())
	{
		InteractAction = InteractActionFinder.Object;
	}
	
	static ConstructorHelpers::FObjectFinder<UInputAction> InteractCancelActionFinder(
	TEXT("/Game/NN/Input/Actions/IA_InteractCancel.IA_InteractCancel"));
	if (InteractCancelActionFinder.Succeeded())
	{
		InteractCancelAction = InteractCancelActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> UseActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_Use.IA_Use"));
	if (UseActionFinder.Succeeded())
	{
		UseAction = UseActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClimbUpActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_ClimbUp.IA_ClimbUp"));
	if (ClimbUpActionFinder.Succeeded())
	{
		ClimbUpAction = ClimbUpActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClimbDownActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_ClimbDown.IA_ClimbDown"));
	if (ClimbDownActionFinder.Succeeded())
	{
		ClimbDownAction = ClimbDownActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClimbJumpActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_ClimbJump.IA_ClimbJump"));
	if (ClimbJumpActionFinder.Succeeded())
	{
		ClimbJumpAction = ClimbJumpActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClimbSpeedUpActionFinder(
		TEXT("/Game/NN/Input/Actions/IA_ClimbSpeedUp.IA_ClimbSpeedUp"));
	if (ClimbSpeedUpActionFinder.Succeeded())
	{
		ClimbSpeedUpAction = ClimbSpeedUpActionFinder.Object;
	}
	
	this->CheatClass = UNN_CheatManager::StaticClass();
}

void ANN_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());
	InitializeInputMapping();
	BindCharacterStateDelegate(GetPawn());
}

void ANN_PlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindCharacterStateDelegate(InPawn);
}

void ANN_PlayerController::OnUnPossess()
{
	UnbindCharacterStateDelegate();
	Super::OnUnPossess();
}

void ANN_PlayerController::InitializeInputMapping()
{
	ApplyInputMappingContext(ENN_CharacterState::ECS_Default);
}

void ANN_PlayerController::ApplyInputMappingContext(ENN_CharacterState State)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	if (State == ActiveMappingState)
	{
		return;
	}

	if (const TObjectPtr<UInputMappingContext>* PreviousContext = MappingContextMap.Find(ActiveMappingState))
	{
		if (*PreviousContext)
		{
			Subsystem->RemoveMappingContext(*PreviousContext);
		}
	}

	ActiveMappingState = State;

	if (const TObjectPtr<UInputMappingContext>* NewContext = MappingContextMap.Find(State))
	{
		if (*NewContext)
		{
			Subsystem->AddMappingContext(*NewContext, MappingContextPriority);
		}
	}
}

void ANN_PlayerController::BindCharacterStateDelegate(APawn* InPawn)
{
	UnbindCharacterStateDelegate();

	ANN_CharacterBase* NNCharacter = Cast<ANN_CharacterBase>(InPawn);
	if (!NNCharacter)
	{
		return;
	}

	BoundCharacter = NNCharacter;
	CharacterStateChangedHandle = NNCharacter->OnCharacterStateChangedSignature.AddUObject(this, &ANN_PlayerController::HandleCharacterStateChanged);
}

void ANN_PlayerController::UnbindCharacterStateDelegate()
{
	if (BoundCharacter.IsValid() && CharacterStateChangedHandle.IsValid())
	{
		BoundCharacter->OnCharacterStateChangedSignature.Remove(CharacterStateChangedHandle);
	}

	CharacterStateChangedHandle.Reset();
	BoundCharacter.Reset();
}

void ANN_PlayerController::HandleCharacterStateChanged(ENN_CharacterState State)
{
	ApplyInputMappingContext(State);

	ANN_CharacterBase* NNCharacter = Cast<ANN_CharacterBase>(GetPawn());
	if (!NNCharacter)
	{
		return;
	}

	UCharacterMovementComponent* MovementComp = NNCharacter->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	switch (State)
	{
	case ENN_CharacterState::ECS_Default:
		MovementComp->SetMovementMode(MOVE_Walking);
		break;
	
	case ENN_CharacterState::ECS_Climb:
		MovementComp->SetMovementMode(MOVE_Flying);
		break;

	default:
		break;
	}
}

void ANN_PlayerController::RequestSpawnBots(int32 Count)
{
	if (HasAuthority())
	{
		TrySpawnBots(Count);
		return;
	}
	
	ServerSpawnBots(Count);
}

void ANN_PlayerController::RequestTeleport()
{
	if (HasAuthority())
	{
		TryTeleport();
		return;
	}

	if (!CanTeleport())
	{
		return;
	}

	HandleTeleport();
	ServerTeleport(PreparedTeleportLocation);
}

void ANN_PlayerController::ServerSpawnBots_Implementation(int32 Count)
{
	TrySpawnBots(Count);
}

void ANN_PlayerController::ServerTeleport_Implementation(const FVector TargetLocation)
{
	PreparedTeleportLocation = TargetLocation;
	Teleport();
}

bool ANN_PlayerController::CanSpawnBots(int32 Count) const
{
	if (Count <= 0 || !GetPawn())
	{
		return false;
	}

	const ANN_GameState* GS = Cast<ANN_GameState>(GetWorld()->GetGameState());
	if (!GS || GS->GetBotDataAssets().IsEmpty())
	{
		return false;
	}

	return GetWorld()->GetGameInstance()->GetSubsystem<UNN_BotSpawnSubsystem>() != nullptr;
}

void ANN_PlayerController::TrySpawnBots(int32 Count)
{
	if (!CanSpawnBots(Count))
	{
		FallbackSpawnBots(Count);
		return;
	}

	HandleSpawnBots(Count);
	SpawnBots(Count);
}

void ANN_PlayerController::FallbackSpawnBots(int32 Count)
{
}

void ANN_PlayerController::HandleSpawnBots(int32 Count)
{
	PreparedSpawnCount = Count;

	if (const APawn* NNPawn = GetPawn())
	{
		PreparedSpawnTransform = NNPawn->GetActorTransform();
	}
}

void ANN_PlayerController::SpawnBots(int32 Count)
{
	const ANN_GameState* GS = Cast<ANN_GameState>(GetWorld()->GetGameState());
	UNN_BotSpawnSubsystem* BotSpawnSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UNN_BotSpawnSubsystem>();
	if (!GS || !BotSpawnSubsystem)
	{
		return;
	}

	const auto& Bots = GS->GetBotDataAssets();
	const int32 SpawnCount = Count > 0 ? Count : PreparedSpawnCount;

	for (int32 Index = 0; Index < SpawnCount; ++Index)
	{
		BotSpawnSubsystem->SpawnBot(Bots[FMath::RandRange(0, Bots.Num() - 1)], GetWorld(), PreparedSpawnTransform);
	}
}

bool ANN_PlayerController::CanTeleport() const
{
	return GetPawn() != nullptr && GetWorld() != nullptr;
}

void ANN_PlayerController::TryTeleport()
{
	if (!CanTeleport())
	{
		FallbackTeleport();
		return;
	}

	HandleTeleport();
	Teleport();
}

void ANN_PlayerController::FallbackTeleport()
{
}

void ANN_PlayerController::HandleTeleport()
{
	const APawn* NNPawn = GetPawn();
	if (!NNPawn)
	{
		return;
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
		return;
	}

	FVector TargetLocation = TraceEnd;
	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, Params))
	{
		TargetLocation = Hit.ImpactPoint;
	}

	if (const ACharacter* NNCharacter = Cast<ACharacter>(NNPawn))
	{
		if (const UCapsuleComponent* Capsule = NNCharacter->GetCapsuleComponent())
		{
			TargetLocation.Z += Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	PreparedTeleportLocation = TargetLocation;
}

void ANN_PlayerController::Teleport()
{
	ACharacter* NNCharacter = Cast<ACharacter>(GetPawn());
	if (!NNCharacter)
	{
		return;
	}

	NNCharacter->SetActorLocation(PreparedTeleportLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (UCharacterMovementComponent* Movement = NNCharacter->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
}
