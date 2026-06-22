#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Interact/NN_InteractObjectBase.h"
#include "NoNamed/Interface/NN_ClimbableObjectInterface.h"
#include "NN_InteractLadderObject.generated.h"

class AActor;

/** Ladder-specific configuration used by ladder interact logic */
USTRUCT(BlueprintType)
struct FNN_InteractLadderContext
{
	GENERATED_BODY()
	
	/** Minimum dot product between interactor facing and ladder front to allow mount */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ladder", meta = (ClampMin = "-1", ClampMax = "1"))
	float MountFacingDotThreshold = 0.35f;

	/** Maximum speed allowed while mounting the ladder */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ladder", meta = (ClampMin = "0"))
	float MountMaxSpeed = 20.0f;
};

/**
 * Logic instance for ladder interactables.
 */
UCLASS(Blueprintable)
class NONAMED_API UNN_InteractLadderObject : public UNN_InteractObjectBase, public INN_ClimbableObjectInterface
{
	GENERATED_BODY()

public:
	const FNN_InteractLadderContext& GetLadderCtx() const { return LadderCtx; }

	virtual FVector GetClimbUpVector_Implementation() const override;

	virtual bool CanInteract(const FNN_InteractRequestContext* RequestCtx) const override;
	virtual void TryInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void FallbackInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void HandleInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual bool CanExit(const FNN_InteractRequestContext* RequestCtx) const override;
	virtual void TryExit(const FNN_InteractRequestContext* RequestCtx) override;

protected:
	virtual void BuildInteractResponse(const FNN_InteractRequestContext* RequestCtx, FNN_InteractResponseContext& OutResponseCtx) const override;
	virtual void BuildInteractEndResponse(const FNN_InteractRequestContext* RequestCtx, FNN_InteractResponseContext& OutResponseCtx) const override;

	bool IsInteractorFacingLadder(const FNN_InteractRequestContext* RequestCtx) const;
	bool IsInteractorPhysicsValid(const FNN_InteractRequestContext* RequestCtx) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ladder")
	FNN_InteractLadderContext LadderCtx;
	
private:
	const FVector ToLadderTolerance = FVector(2.0f, 2.0f, 0.f);
};
