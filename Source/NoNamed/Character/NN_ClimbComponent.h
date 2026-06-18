#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NN_ClimbComponent.generated.h"

class AActor;
class ANN_InteractActorBase;
class ANN_CharacterBase;
class ANN_PlayerController;
class UEnhancedInputComponent;
class UNN_InteractObjectBase;

/**
 * Handles climb attachment and climb-related player input.
 * Active interact target is resolved from UNN_InteractionComponent::InteractActor.
 */
UCLASS(ClassGroup = "Character", meta = (BlueprintSpawnableComponent))
class NONAMED_API UNN_ClimbComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNN_ClimbComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void BindInput(UEnhancedInputComponent* EnhancedInputComponent, const ANN_PlayerController* PlayerController);
	void BeginClimb(UNN_InteractObjectBase* InteractObject);
	bool IsClimbing() const;
	UNN_InteractObjectBase* GetCurrentInteractObject() const;
	void OnInteractActorUpdated();

protected:
	void RequestClimbUp();
	void RequestClimbDown();
	void RequestClimbJump();
	void RequestClimbSpeedUp();
	void RequestClimbSpeedUpOff();

	void HandleClimbUp();
	void HandleClimbDown();
	void ClimbJump();
	void ClimbSpeedUpOn();
	void ClimbSpeedUpOff();
	void EndClimb();

	FVector GetCurrentClimbUpVector() const;
	ANN_CharacterBase* GetOwnerCharacter() const;
	UNN_InteractObjectBase* ResolveCurrentInteractObject() const;
	void ApplyInitialAttachment(const AActor* ClimbTarget) const;

	UFUNCTION(Server, Reliable)
	void ServerClimbJump();

	UFUNCTION(Server, Reliable)
	void ServerClimbSpeedUp();

	UFUNCTION(Server, Reliable)
	void ServerClimbSpeedUpOff();

private:
	FVector GetClimbVector(const ANN_InteractActorBase* InteractActor) const;

	UPROPERTY(Replicated)
	bool bClimbSpeedUp = false;

	static constexpr float ClimbSpeedUpMultiplier = 2.0f;
};