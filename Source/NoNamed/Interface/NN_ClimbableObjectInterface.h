#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NN_ClimbableObjectInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UNN_ClimbableObjectInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for interact objects that can be climbed.
 */
class NONAMED_API INN_ClimbableObjectInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Climb")
	FVector GetClimbUpVector() const;
	virtual FVector GetClimbUpVector_Implementation() const;
};
