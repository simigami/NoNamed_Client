#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Core/NN_ActorBase.h"
#include "NoNamed/Data/NN_DataAsset.h"
#include "NN_InteractActorBase.generated.h"

struct FNN_InteractableObjectSpawnContext;
struct FNN_InteractRequestContext;
class UCapsuleComponent;
class USphereComponent;
class UBoxComponent;
class UNN_InteractDataAsset;
struct FNN_InteractRangeTransform;
class ANN_CharacterBase;
/**
 * Base world representation for interactable objects.
 */
UCLASS()
class NONAMED_API ANN_InteractActorBase : public ANN_ActorBase
{
	GENERATED_BODY()

public:
	ANN_InteractActorBase();
	virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
	virtual bool ShouldTickIfViewportsOnly() const override;
#endif

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	bool bCanInteract = false;

	virtual void TryExit(const FNN_InteractRequestContext* RequestCtx);
	
	UFUNCTION()
	void OnComponentBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
	
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void ApplySpawnContext(const FNN_ObjectSpawnContext& Context) override;
	
	void ApplyCollisionContext(const FNN_InteractableObjectSpawnContext& Context) const;
	void DrawInteractRangeDebug() const;
	FTransform GetRangeWorldTransform(const FNN_InteractRangeTransform& Range) const;
	bool IsActorInteractingWithMe(const ANN_CharacterBase* Character) const;

private:
	UPROPERTY(EditAnywhere, Category="Object")
	TObjectPtr<UNN_InteractDataAsset> EditorDataAsset;
	
	UPROPERTY(EditAnywhere, Category="Collision")
	TObjectPtr<UBoxComponent> BoxCollision;
	
	UPROPERTY(EditAnywhere, Category="Collision")
	TObjectPtr<USphereComponent> SphereCollision;
	
	UPROPERTY(EditAnywhere, Category="Collision")
	TObjectPtr<UCapsuleComponent> CapsuleCollision;
};
