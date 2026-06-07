#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NN_BotSpawnSubsystem.generated.h"

class AAIController;
class ANN_CharacterBase;
class UNN_BotDataAsset;
class UNN_BotObjectBase;

USTRUCT()
struct FNN_ActiveBotEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UNN_BotObjectBase> BotObject = nullptr;

	UPROPERTY()
	TObjectPtr<AAIController> AIController = nullptr;
};

/**
 * Game-wide orchestrator for bot spawn and removal.
 * Creates bot logic from BotDataAsset, spawns the character, and possesses an AI controller.
 */
UCLASS()
class NONAMED_API UNN_BotSpawnSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Creates and spawns a bot from BotDataAsset using the character spawn pipeline */
	UFUNCTION(BlueprintCallable, Category = "NN|Bot")
	ANN_CharacterBase* SpawnBot(UNN_BotDataAsset* BotDataAsset, UWorld* World, const FTransform& SpawnTransform);

	/** Removes one tracked bot and destroys its pawn and AI controller */
	UFUNCTION(BlueprintCallable, Category = "NN|Bot")
	bool RemoveBot(UNN_BotObjectBase* BotObject);

	/** Removes all tracked bots */
	UFUNCTION(BlueprintCallable, Category = "NN|Bot")
	void RemoveAllBots();

private:
	void CleanupBotEntry(FNN_ActiveBotEntry& Entry);

	UPROPERTY()
	TArray<FNN_ActiveBotEntry> ActiveBots;
};
