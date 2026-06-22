#include "NN_CharacterAnimInstance.h"

void UNN_CharacterAnimInstance::SetLocomotionMode(ENN_LocomotionMode NewMode)
{
	LocomotionMode = NewMode;
}

void UNN_CharacterAnimInstance::SetLadderClimbAnimState(bool bIsClimbing, float PlayRate)
{
	bIsClimbingLadder = bIsClimbing;
	ClimbLadderPlayRate = PlayRate;
}

void UNN_CharacterAnimInstance::ResetLadderClimbAnimState()
{
	bIsClimbingLadder = false;
	ClimbLadderPlayRate = 0.0f;
}

void UNN_CharacterAnimInstance::ResetClimbAnimState()
{
	LocomotionMode = ENN_LocomotionMode::Default;
	ResetLadderClimbAnimState();
}
