#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NN_DataAsset.generated.h"

class UStaticMesh;
class USkeletalMesh;
class UNN_ObjectBase;

/** Debug Context */
USTRUCT()
struct FNN_ObjectDebugContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "DebugCtx")
	bool bIsDebug = false;
	
	UPROPERTY(EditAnywhere, Category = "DebugCtx")
	bool bIsTraceShowOnEditor = false;
};

/** IdentityCtx data (ID, display name, etc.) */
USTRUCT()
struct FNN_ObjectIdentityContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "IdentityCtx")
	FName ObjectId = NAME_None;

	UPROPERTY(EditAnywhere, Category = "IdentityCtx")
	FText DisplayName;
};

/** Visual mesh data */
USTRUCT(BlueprintType)
struct FNN_ObjectMeshContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "MeshCtx")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(EditAnywhere, Category = "MeshCtx")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;
	
	UPROPERTY(EditAnywhere, Category = "MeshCtx")
	FVector RelativeLocation = FVector(0.0f, 0.0f, -90.0f);

	UPROPERTY(EditAnywhere, Category = "MeshCtx")
	FRotator RelativeRotation = FRotator(0.0f, -90.0f, 0.0f);
};

/** Assembly context passed to actors at spawn time */
USTRUCT()
struct FNN_ObjectSpawnContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FNN_ObjectIdentityContext IdentityCtx;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FNN_ObjectMeshContext MeshCtx;
	
	virtual ~FNN_ObjectSpawnContext() = default;
};

/**
 * Base class for all project DataAssets.
 * Holds the actor class used for world spawn and default context data.
 */
UCLASS()
class NONAMED_API UNN_DataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "IdentityCtx")
	FNN_ObjectIdentityContext Identity;

	UPROPERTY(EditAnywhere, Category = "Visual")
	FNN_ObjectMeshContext Mesh;

	UPROPERTY(EditAnywhere, Category = "DebugCtx")
	FNN_ObjectDebugContext Debug;

	/** UObject logic instance class to create from this asset */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<UNN_ObjectBase> ObjectClass;

	/** Any AActor subclass (Actor, Character, etc.) eligible for world spawn */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<AActor> ActorClassToSpawn;

	void BuildSpawnContext(FNN_ObjectSpawnContext& OutContext) const;

	/** Creates a runtime UObject logic instance from this data asset */
	UFUNCTION(BlueprintCallable, Category = "NN|Instance")
	virtual UNN_ObjectBase* CreateInstance(UObject* Outer);

	/** Overload to create a child instance and automatically register it in the parent */
	virtual UNN_ObjectBase* CreateInstance(UNN_ObjectBase* ParentObject);
};
