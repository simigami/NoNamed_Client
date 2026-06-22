// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "NN_InteractableObjectInterface.generated.h"

class UAnimMontage;

UENUM(BlueprintType)
enum class ENN_InteractionType : uint8
{
	None = 0			UMETA(DisplayName = "None"),
	Enter					UMETA(DisplayName = "Enter"),
	Exit						UMETA(DisplayName = "Exit"),
	Use						UMETA(DisplayName = "Use"),
};

UENUM(BlueprintType)
enum class ENN_LocomotionMode : uint8
{
	Default = 0		UMETA(DisplayName = "Default"),
	Ladder				UMETA(DisplayName = "Ladder"),
	ZipLine				UMETA(DisplayName = "ZipLine"),
};

UENUM(BlueprintType)
enum class ENN_InteractEndReason : uint8
{
	Success = 0		UMETA(DisplayName = "Success"),
	Cancel				UMETA(DisplayName = "Cancel"),
	ForceExit			UMETA(DisplayName = "Force Exit"),
	JumpExit			UMETA(DisplayName = "Jump Exit"),
	Death					UMETA(DisplayName = "Death"),
};

USTRUCT(BlueprintType)
struct FNN_InteractRequestContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	TObjectPtr<AActor> Instigator = nullptr;
	
	// TODO: Need Custom Id system
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	FString Key;
	
	UPROPERTY(EditAnywhere, Category = "Interact")
	uint32 UseCount = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	FDateTime InteractStartTime;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	FDateTime InteractingTime;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	ENN_InteractEndReason EndReason = ENN_InteractEndReason::Success;
};

USTRUCT(BlueprintType)
struct FNN_InteractResponseContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	ENN_InteractionType Type = ENN_InteractionType::None;

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	ENN_LocomotionMode LocomotionMode = ENN_LocomotionMode::Default;

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	bool bUseAnimation = false;

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interact")
	ENN_InteractEndReason EndReason = ENN_InteractEndReason::Success;
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UNN_InteractableObjectInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class AActor;

class NONAMED_API INN_InteractableObjectInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual bool CanInteract(const FNN_InteractRequestContext* RequestCtx) const = 0;
	virtual void TryInteract(const FNN_InteractRequestContext* RequestCtx) = 0;
	virtual void FallbackInteract(const FNN_InteractRequestContext* RequestCtx) = 0;
	virtual void HandleInteract(const FNN_InteractRequestContext* RequestCtx) = 0;
	virtual void Interact(const FNN_InteractRequestContext* RequestCtx) = 0;
	virtual void EndInteract(const FNN_InteractRequestContext* RequestCtx) = 0;
	
	virtual void TryExit(const FNN_InteractRequestContext* RequestCtx) = 0;
	virtual bool CanExit(const FNN_InteractRequestContext* RequestCtx) const = 0;
};
