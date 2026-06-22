#include "NN_BotSpawnSubsystem.h"

#include "AIController.h"
#include "Engine/World.h"
#include "NoNamed/Bot/NN_BotAIController.h"
#include "NoNamed/Bot/NN_BotDataAsset.h"
#include "NoNamed/Bot/NN_BotObjectBase.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Character/NN_CharacterObjectBase.h"
#include "NoNamed/Subsystem/NN_CharacterSpawnSubsystem.h"
#include "NoNamed/Subsystem/NN_ObjectSpawnSubsystem.h"

void UNN_BotSpawnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNN_BotSpawnSubsystem::Deinitialize()
{
	RemoveAllBots();
	Super::Deinitialize();
}

ANN_CharacterBase* UNN_BotSpawnSubsystem::SpawnBot(
	UNN_BotDataAsset* BotDataAsset,
	UWorld* World,
	const FTransform& SpawnTransform)
{
	if (World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	
	if (!BotDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - BotDataAsset is null."));
		return nullptr;
	}

	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - World context is null."));
		return nullptr;
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - GameInstance is null."));
		return nullptr;
	}

	UNN_ObjectSpawnSubsystem* ObjectSpawnSubsystem = GameInstance->GetSubsystem<UNN_ObjectSpawnSubsystem>();
	UNN_CharacterSpawnSubsystem* CharacterSpawnSubsystem = GameInstance->GetSubsystem<UNN_CharacterSpawnSubsystem>();
	if (!ObjectSpawnSubsystem || !CharacterSpawnSubsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - Required spawn subsystems are missing."));
		return nullptr;
	}

	UNN_BotObjectBase* BotObject = Cast<UNN_BotObjectBase>(ObjectSpawnSubsystem->CreateObject(BotDataAsset));
	if (!BotObject)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - Failed to create bot object from DataAsset."));
		return nullptr;
	}

	TSubclassOf<AAIController> ControllerClass = BotDataAsset->AIControllerClass;
	if (!ControllerClass)
	{
		ControllerClass = ANN_BotAIController::StaticClass();
	}

	AAIController* AIController = World->SpawnActor<AAIController>(ControllerClass, SpawnTransform);
	if (!AIController)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - Failed to spawn AI controller."));
		return nullptr;
	}

	FNN_CharacterRuntimeSpawnContext RuntimeCtx;
	RuntimeCtx.Ownership.Controller = AIController;
	RuntimeCtx.Ownership.Owner = AIController;

	ANN_CharacterBase* BotCharacter = CharacterSpawnSubsystem->SpawnCharacterFromObject(
		BotObject,
		World,
		SpawnTransform,
		RuntimeCtx);

	if (!BotCharacter)
	{
		AIController->Destroy();
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::SpawnBot - Failed to spawn bot character."));
		return nullptr;
	}

	AIController->Possess(BotCharacter);

	FNN_ActiveBotEntry Entry;
	Entry.BotObject = BotObject;
	Entry.AIController = AIController;
	ActiveBots.Add(Entry);

	UE_LOG(LogTemp, Log,
		TEXT("UNN_BotSpawnSubsystem::SpawnBot - Bot spawned. Object=%s Actor=%s Controller=%s"),
		*GetNameSafe(BotObject),
		*GetNameSafe(BotCharacter),
		*GetNameSafe(AIController));

	return BotCharacter;
}

bool UNN_BotSpawnSubsystem::RemoveBot(UNN_BotObjectBase* BotObject)
{
	if (!BotObject)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::RemoveBot - BotObject is null."));
		return false;
	}

	const int32 EntryIndex = ActiveBots.IndexOfByPredicate(
		[BotObject](const FNN_ActiveBotEntry& Entry)
		{
			return Entry.BotObject == BotObject;
		});

	if (EntryIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_BotSpawnSubsystem::RemoveBot - BotObject is not tracked."));
		return false;
	}

	FNN_ActiveBotEntry Entry = ActiveBots[EntryIndex];
	CleanupBotEntry(Entry);
	ActiveBots.RemoveAt(EntryIndex);

	UE_LOG(LogTemp, Log,
		TEXT("UNN_BotSpawnSubsystem::RemoveBot - Bot removed. Object=%s"),
		*GetNameSafe(BotObject));

	return true;
}

void UNN_BotSpawnSubsystem::RemoveAllBots()
{
	for (FNN_ActiveBotEntry& Entry : ActiveBots)
	{
		CleanupBotEntry(Entry);
	}

	ActiveBots.Reset();
}

void UNN_BotSpawnSubsystem::CleanupBotEntry(FNN_ActiveBotEntry& Entry)
{
	if (Entry.BotObject && Entry.BotObject->SpawnedActor)
	{
		if (ANN_CharacterBase* BotCharacter = Cast<ANN_CharacterBase>(Entry.BotObject->SpawnedActor))
		{
			if (AController* Controller = BotCharacter->GetController())
			{
				Controller->UnPossess();
			}

			BotCharacter->Destroy();
		}

		Entry.BotObject->SpawnedActor = nullptr;
	}

	if (Entry.AIController)
	{
		Entry.AIController->Destroy();
		Entry.AIController = nullptr;
	}

	Entry.BotObject = nullptr;
}
