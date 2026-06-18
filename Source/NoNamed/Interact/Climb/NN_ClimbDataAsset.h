#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Interact/NN_InteractDataAsset.h"
#include "NN_ClimbDataAsset.generated.h"

class AActor;

/** Local axis used as the climb direction basis */
UENUM(BlueprintType)
enum class ENN_ClimbVectorAxis : uint8
{
	Up = 0		UMETA(DisplayName = "Up"),
	Forward		UMETA(DisplayName = "Forward"),
	Right		UMETA(DisplayName = "Right"),
};

/** Climb direction configuration */
USTRUCT(BlueprintType)
struct FNN_ClimbContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Climb")
	ENN_ClimbVectorAxis ClimbVectorAxis = ENN_ClimbVectorAxis::Up;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Climb")
	bool bNegateClimbVector = false;
};

/**
 * DataAsset for climbable interactable definitions.
 */
UCLASS()
class NONAMED_API UNN_ClimbDataAsset : public UNN_InteractDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Climb")
	FNN_ClimbContext ClimbCtx;

	virtual UNN_ObjectBase* CreateInstance(UObject* Outer) override;

	FVector ResolveClimbVector(const AActor* ClimbActor) const;

private:
	FVector ResolveAxisVector(const AActor* ClimbActor, ENN_ClimbVectorAxis Axis) const;
};
