#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "NN_BotAIController.generated.h"

/**
 * Base AI controller for bots.
 */
UCLASS()
class NONAMED_API ANN_BotAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANN_BotAIController();
	
	virtual void OnPossess(APawn* InPawn) override;
	
private:
	// Use CDO to get object from BP
	UPROPERTY(EditAnywhere, Category="BT")
	TObjectPtr<UBlackboardData> BlackboardData;
	
	UPROPERTY(EditAnywhere, Category="BT")
	TObjectPtr<UBehaviorTree> BehaviorTree;
};
