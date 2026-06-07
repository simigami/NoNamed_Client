#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Data/NN_CharacterDataAsset.h"
#include "NN_BotDataAsset.generated.h"

class AAIController;

/**
 * DataAsset for bot-specific character data.
 */
UCLASS()
class NONAMED_API UNN_BotDataAsset : public UNN_CharacterDataAsset
{
	GENERATED_BODY()

public:
	/** AI controller class spawned and possessed when this bot is created */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bot|AI")
	TSubclassOf<AAIController> AIControllerClass;

	virtual UNN_ObjectBase* CreateInstance(UObject* Outer) override;
};
