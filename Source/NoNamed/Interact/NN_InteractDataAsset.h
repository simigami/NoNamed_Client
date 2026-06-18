#pragma once

#include "CoreMinimal.h"
#include "InputAction.h"
#include "NoNamed/Data/NN_DataAsset.h"
#include "NN_InteractDataAsset.generated.h"

class ANN_PlayerController;

/** How often this interactable can be used */
UENUM(BlueprintType)
enum class ENN_InteractUsageType : uint8
{
	Unlimited = 0	UMETA(DisplayName = "Unlimited"),
	Once					UMETA(DisplayName = "Once"),
	Cooldown			UMETA(DisplayName = "Cooldown"),
};

/** How does this interactable can be inputed? */
UENUM(BlueprintType)
enum class ENN_InteractInputType : uint8
{
	Instant = 0			UMETA(DisplayName = "Unlimited"),
	Hold					UMETA(DisplayName = "Hold"),
	Custom				UMETA(DisplayName = "Custom"),
};

/** How Many Users can Interact this Objects? */
UENUM(BlueprintType)
enum class ENN_InteractMaxUsers : uint8
{
	Zero = 0					UMETA(DisplayName = "Zero"),
	One							UMETA(DisplayName = "One"),
	Two							UMETA(DisplayName = "Two"),
	Three						UMETA(DisplayName = "Three"),
	Unlimited = 255	UMETA(DisplayName = "Unlimited"),
};

/** PlayerController-owned input slot used to trigger interaction */
UENUM(BlueprintType)
enum class ENN_InteractInputSlot : uint8
{
	Interact = 0		UMETA(DisplayName = "Interact"),
	Use						UMETA(DisplayName = "Use"),
	Custom				UMETA(DisplayName = "Custom Input Action"),
};

/** Component or actor space used as the interaction range origin */
UENUM(BlueprintType)
enum class ENN_InteractRangeAnchor : uint8
{
	ActorRoot = 0	UMETA(DisplayName = "Actor Root"),
	StaticMesh			UMETA(DisplayName = "Static Mesh"),
	SkeletalMesh		UMETA(DisplayName = "Skeletal Mesh"),
};

/** Collision shape used for interaction range validation */
UENUM(BlueprintType)
enum class ENN_InteractCollisionShape : uint8
{
	Sphere = 0		UMETA(DisplayName = "Sphere"),
	Box					UMETA(DisplayName = "Box"),
	Capsule			UMETA(DisplayName = "Capsule"),
};

/** How interaction range distance is evaluated against the collision shape */
UENUM(BlueprintType)
enum class ENN_InteractRangeCalcType : uint8
{
	XYOnly = 0				UMETA(DisplayName = "XY Only (World)"),
	XYZ = 1						UMETA(DisplayName = "XYZ (World)"),
	CollisionOnly = 2		UMETA(DisplayName = "Collision Only"),
};

/** Local transform and shape data for interaction range queries */
USTRUCT(BlueprintType)
struct FNN_InteractRangeTransform
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	ENN_InteractRangeAnchor Anchor = ENN_InteractRangeAnchor::ActorRoot;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	ENN_InteractCollisionShape Shape = ENN_InteractCollisionShape::Sphere;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	ENN_InteractRangeCalcType RangeCalcType = ENN_InteractRangeCalcType::CollisionOnly;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category= "Interact|Count")
	ENN_InteractMaxUsers MaxUsers = ENN_InteractMaxUsers::One;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range", meta = (ClampMin = "0", EditCondition = "Shape == ENN_InteractCollisionShape::Sphere", EditConditionHides))
	float SphereRadius = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range", meta = (EditCondition = "Shape == ENN_InteractCollisionShape::Box", EditConditionHides))
	FVector BoxExtent = FVector(100.0f, 100.0f, 100.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range", meta = (ClampMin = "0", EditCondition = "Shape == ENN_InteractCollisionShape::Capsule", EditConditionHides))
	float CapsuleRadius = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range", meta = (ClampMin = "0", EditCondition = "Shape == ENN_InteractCollisionShape::Capsule", EditConditionHides))
	float CapsuleHalfHeight = 100.0f;
};

USTRUCT(BlueprintType)
struct FNN_InteractContext
{
	GENERATED_BODY()
	
	/** Usage limit policy for this interactable */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Usage")
	ENN_InteractUsageType UsageType = ENN_InteractUsageType::Unlimited;

	/** Input slot resolved through PlayerController, or a custom Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Input")
	ENN_InteractInputSlot InputSlot = ENN_InteractInputSlot::Interact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Input", meta = (EditCondition = "InputSlot == ENN_InteractInputSlot::Custom", EditConditionHides))
	TObjectPtr<UInputAction> CustomInputAction = nullptr;

	/** Interaction range anchor, local transform, and collision shape */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Range")
	FNN_InteractRangeTransform Range;

	/** Minimum seconds between interactions when UsageType is Cooldown */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Timing", meta = (ClampMin = "0", EditCondition = "UsageType == ENN_InteractUsageType::Cooldown", EditConditionHides))
	float InteractionInterval = 1.0f;

	/** Hold duration required before interaction completes (0 = instant) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Timing", meta = (ClampMin = "0"))
	float InteractionHoldDuration = 0.0f;

	/** Max successful uses when UsageType is Once (0 = unlimited by count) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Usage", meta = (ClampMin = "0", EditCondition = "UsageType == ENN_InteractUsageType::Once", EditConditionHides))
	int32 MaxUseCount = 1;

	/** TODO: Need UI Class to shown*/
};

/** Static definition for one interactable object */
USTRUCT(BlueprintType)
struct FNN_InteractableObjectSpawnContext : public FNN_ObjectSpawnContext
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn|Interact")
	FNN_InteractContext InteractCtx;
};

/**
 * DataAsset for interactable world object definitions.
 */
UCLASS()
class NONAMED_API UNN_InteractDataAsset : public UNN_DataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	FNN_InteractContext InteractCtx;

	virtual UNN_ObjectBase* CreateInstance(UObject* Outer) override;
	
	/** Resolves the Input Action for this definition from a PlayerController */
	static UInputAction* ResolveInputAction(const FNN_InteractableObjectSpawnContext& Def, const ANN_PlayerController* PlayerController);
};
