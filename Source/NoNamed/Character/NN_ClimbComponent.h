#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NN_ClimbComponent.generated.h"

class AActor;
class ANN_InteractActorBase;
class ANN_CharacterBase;
class ANN_PlayerController;
class UEnhancedInputComponent;
class UNN_CharacterAnimInstance;
class UNN_InteractObjectBase;
struct FNN_InteractActorChangedContext;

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

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void BindInput(UEnhancedInputComponent* EnhancedInputComponent, const ANN_PlayerController* PlayerController);
	void BeginClimb(UNN_InteractObjectBase* InteractObject);
	bool IsClimbing() const;
	void StopClimbState();
	void StopClimbVisualState();
	void OnReplicatedEnterClimb();
	UNN_InteractObjectBase* GetCurrentInteractObject() const;
	void HandleInteractActorReplicationChanged(const FNN_InteractActorChangedContext& Context);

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
	void ApplyInitialAttachment(const AActor* ClimbTarget);
	void UpdateLadderAnimState();
	bool IsClimbingLadder() const;
	float GetCurrentClimbSpeed() const;
	float GetEffectiveMaxClimbSpeed() const;
	UNN_CharacterAnimInstance* GetCharacterAnimInstance() const;

	UFUNCTION()
	void OnRep_ClimbSpeedUp();

	UFUNCTION(Server, Reliable)
	void ServerClimbJump();

	UFUNCTION(Server, Reliable)
	void ServerClimbSpeedUp();

	UFUNCTION(Server, Reliable)
	void ServerClimbSpeedUpOff();

private:
	bool IsClimbableInteractActor(const ANN_InteractActorBase* InteractActor) const;
	void OnInteractActorUpdated();
	void ConfigureClimbMovement();
	void RestoreClimbMovementSettings();
	FVector GetClimbVector(const ANN_InteractActorBase* InteractActor) const;

	UPROPERTY(ReplicatedUsing = OnRep_ClimbSpeedUp)
	bool bClimbSpeedUp = false;

	UPROPERTY(EditDefaultsOnly, Category = "Climb|Movement", meta = (ClampMin = "0"))
	float MaxClimbSpeed = 100.0f;

	float ClimbAnimPlayRate = 0.0f;
	float CachedMaxFlySpeed = 0.0f;
	bool bHasCachedMovementSettings = false;

	static constexpr float ClimbSpeedUpMultiplier = 2.0f;
};