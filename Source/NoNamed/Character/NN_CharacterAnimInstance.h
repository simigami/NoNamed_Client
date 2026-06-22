#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "NoNamed/Interface/NN_InteractableObjectInterface.h"
#include "NN_CharacterAnimInstance.generated.h"

/**
 * C++ parent for character Animation Blueprints.
 * Exposes locomotion mode for ABP state machine transitions.
 */
UCLASS()
class NONAMED_API UNN_CharacterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Locomotion")
	void SetLocomotionMode(ENN_LocomotionMode NewMode);

	UFUNCTION(BlueprintPure, Category = "Locomotion")
	ENN_LocomotionMode GetLocomotionMode() const { return LocomotionMode; }

	UFUNCTION(BlueprintCallable, Category = "Climb|Ladder")
	void SetLadderClimbAnimState(bool bIsClimbing, float PlayRate);

	UFUNCTION(BlueprintCallable, Category = "Climb|Ladder")
	void ResetLadderClimbAnimState();

	UFUNCTION(BlueprintCallable, Category = "Climb")
	void ResetClimbAnimState();

	UFUNCTION(BlueprintPure, Category = "Climb|Ladder")
	bool IsClimbingLadder() const { return bIsClimbingLadder; }

	UFUNCTION(BlueprintPure, Category = "Climb|Ladder")
	float GetClimbLadderPlayRate() const { return ClimbLadderPlayRate; }

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	ENN_LocomotionMode LocomotionMode = ENN_LocomotionMode::Default;

	UPROPERTY(BlueprintReadOnly, Category = "Climb|Ladder")
	bool bIsClimbingLadder = false;

	UPROPERTY(BlueprintReadOnly, Category = "Climb|Ladder")
	float ClimbLadderPlayRate = 0.0f;
};
