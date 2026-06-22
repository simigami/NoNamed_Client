#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Core/NN_ObjectBase.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "NN_InteractObjectBase.generated.h"

struct FNN_InteractContext;
class AActor;
class UNN_InteractDataAsset;
struct FNN_InteractableObjectSpawnContext;
struct FNN_InteractRangeTransform;

/**
 * Base logic instance for interactable world objects.
 */
UCLASS(Blueprintable)
class NONAMED_API UNN_InteractObjectBase : public UNN_ObjectBase, public INN_InteractableObjectInterface
{
	GENERATED_BODY()
	
public:
	const UNN_InteractDataAsset* GetInteractData() const;
	const FNN_InteractContext* GetInteractCtx() const;

	virtual bool CanInteract(const FNN_InteractRequestContext* RequestCtx) const override;
	virtual void TryInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void FallbackInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void HandleInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void Interact(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void EndInteract(const FNN_InteractRequestContext* RequestCtx) override;
	virtual void TryExit(const FNN_InteractRequestContext* RequestCtx) override;
	virtual bool CanExit(const FNN_InteractRequestContext* RequestCtx) const override;

	FNN_InteractRequestContext* GetInteractingActor(const FString& Key) { return InteractingActors.Find(Key); };
	const FNN_InteractRequestContext* GetInteractingActor(const FString& Key) const { return InteractingActors.Find(Key); };
	bool HasActiveInteractor(const FString& Key) const { return InteractingActors.Contains(Key); }
	
	uint32 GetInteractingActorCount() const { return InteractingActors.Num(); };
	uint32 GetUseCountOfActor(const FString& Key) const { return InteractingActors.FindChecked(Key).UseCount; };
	
	FDateTime GetLastInteractTime() const { return LastInteractionTime; };
	
	void SetInteractingActor(const FString& Key, const FNN_InteractRequestContext* UserInfo) { InteractingActors.Add(Key, *UserInfo); };

protected:
	virtual void BuildInteractResponse(const FNN_InteractRequestContext* RequestCtx, FNN_InteractResponseContext& OutResponseCtx) const;
	virtual void BuildInteractEndResponse(const FNN_InteractRequestContext* RequestCtx, FNN_InteractResponseContext& OutResponseCtx) const;
	void NotifyInteractSuccess(const FNN_InteractRequestContext* RequestCtx, const FNN_InteractResponseContext& ResponseCtx) const;
	void NotifyInteractEnd(const FNN_InteractRequestContext* RequestCtx, const FNN_InteractResponseContext& ResponseCtx) const;

	bool IsInteractorInRange(const AActor* Instigator, const FNN_InteractContext& Ctx) const;
	bool PassesMaxUsersLimit(const AActor* Instigator, const FNN_InteractContext& Ctx) const;
	bool PassesUsageLimits(const FNN_InteractContext& Ctx) const;
	bool IsInteractorInsideCollisionVolume(const AActor* Instigator, const FTransform& RangeWorldTransform, const FNN_InteractRangeTransform& Range) const;
	bool IsPointInsideRangeByCalcType(const FVector& WorldPoint, const FTransform& RangeWorldTransform, const FNN_InteractRangeTransform& Range) const;
	bool IsPointInsideCollisionShape(const FVector& LocalPoint, const FNN_InteractRangeTransform& Range, float ExpandRadius) const;
	FTransform GetRangeWorldTransform(const FNN_InteractRangeTransform& Range) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact" )
	TMap<FString, FNN_InteractRequestContext> InteractingActors;
	
	int32 TotalUseCount = 0;
	double LastInteractionTime = 0.0;
};
