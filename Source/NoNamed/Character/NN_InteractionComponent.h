#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NN_InteractionComponent.generated.h"

class ANN_InteractActorBase;
class ANN_CharacterBase;
class UNN_InteractObjectBase;

/** Replicated active interact session state after InteractActor changes. */
USTRUCT(BlueprintType)
struct FNN_InteractActorChangedContext
{
	GENERATED_BODY()

	/** Active interact actor. Null when the interact session was cleared. */
	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	TObjectPtr<ANN_InteractActorBase> ActiveInteractActor = nullptr;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnInteractActorChangedSignature, const FNN_InteractActorChangedContext&);

/**
 * Component to detect interactable actors in front of the character.
 * Performs a line trace every 0.25 seconds and manages interaction state.
 */
UCLASS(ClassGroup = "Character", meta = (BlueprintSpawnableComponent))
class NONAMED_API UNN_InteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNN_InteractionComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	/** Performs a line trace to find interactable actors. */
	void PerformInteractionTrace();

	/** Attempts to perform interaction with the currently focused actor. */
	UFUNCTION(BlueprintCallable, Category = "Interact")
	void TryPerformInteraction();

	/** Placeholder function to update interaction UI. */
	UFUNCTION(BlueprintCallable, Category = "Interact")
	void UpdateInteractionUI(bool bShowPrompt, const FString& PromptText = TEXT(""));

	/** Gets the currently focused interactable actor. */
	UFUNCTION(BlueprintPure, Category = "Interact")
	ANN_InteractActorBase* GetFocusedActor() const { return FocusedActor; }

	ANN_InteractActorBase* GetInteractActor() const { return InteractActor; }
	void SetInteractActor(ANN_InteractActorBase* InInteractActor);
	void ClearInteractActor();

	FOnInteractActorChangedSignature OnInteractActorChangedSignature;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float TraceDistance = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float TraceInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Debug")
	bool bDrawTraceDebug = true;

private:
	bool IsAlreadyInteractingWith(const ANN_InteractActorBase* HitInteractActor) const;

	UFUNCTION()
	void OnRep_InteractActor();

	FTimerHandle TraceTimerHandle;

	UPROPERTY()
	TObjectPtr<ANN_InteractActorBase> FocusedActor = nullptr;

	UPROPERTY(ReplicatedUsing=OnRep_InteractActor)
	TObjectPtr<ANN_InteractActorBase> InteractActor = nullptr;
};
