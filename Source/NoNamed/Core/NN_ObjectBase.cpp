#include "NN_ObjectBase.h"
#include "Engine/World.h"
#include "NoNamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Data/NN_DataAsset.h"
#include "NoNamed/Interface/NN_ObjectActorInterface.h"

void UNN_ObjectBase::SetDataAsset(UNN_DataAsset* InDataAsset)
{
	DataAsset = InDataAsset;
}

bool UNN_ObjectBase::ShouldSpawnIntoWorld() const
{
	return DataAsset != nullptr && DataAsset->ActorClassToSpawn != nullptr;
}

void UNN_ObjectBase::AssembleActorSpawnContext(FNN_ObjectSpawnContext& OutContext) const
{
	if (DataAsset)
	{
		DataAsset->BuildSpawnContext(OutContext);
	}
}

void UNN_ObjectBase::AssembleCharacterSpawnContext(FNN_CharacterObjectSpawnContext& OutContext) const
{
	if (DataAsset)
	{
		DataAsset->BuildSpawnContext(OutContext);
	}
}

void UNN_ObjectBase::OnSpawnedActorCreated(AActor* Actor, const FNN_ObjectSpawnContext& Context)
{
	if (!Actor)
	{
		return;
	}

	// Bind and apply context if the actor implements the interface
	if (INN_ObjectActorInterface* ObjectActor = Cast<INN_ObjectActorInterface>(Actor))
	{
		ObjectActor->BindSourceObject(this);
		ObjectActor->ApplySpawnContext(Context);
	}
}

AActor* UNN_ObjectBase::SpawnIntoWorld(UWorld* World, const FTransform& SpawnTransform)
{
	if (!World || !ShouldSpawnIntoWorld())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SpawnDebug][%s] SpawnIntoWorld Abort World=%d ShouldSpawn=%d DataAsset=%s"),
			*GetNameSafe(this),
			World ? 1 : 0,
			ShouldSpawnIntoWorld() ? 1 : 0,
			*GetNameSafe(DataAsset));
		return nullptr;
	}

	FNN_ObjectSpawnContext Context;
	AssembleActorSpawnContext(Context);
	TSubclassOf<AActor> ActorClass = DataAsset->ActorClassToSpawn;
	if (!ActorClass)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SpawnDebug][%s] SpawnIntoWorld Abort ActorClassToSpawn is null"),
			*GetNameSafe(this));
		return nullptr;
	}

	UE_LOG(LogTemp, Warning,
		TEXT("[SpawnDebug][%s] SpawnIntoWorld Begin ActorClass=%s MeshCtx.Static=%s MeshCtx.Skeletal=%s Loc=%s Rot=%s"),
		*GetNameSafe(this),
		*GetNameSafe(ActorClass.Get()),
		*GetNameSafe(Context.MeshCtx.StaticMesh),
		*GetNameSafe(Context.MeshCtx.SkeletalMesh),
		*SpawnTransform.GetLocation().ToString(),
		*SpawnTransform.GetRotation().Rotator().ToString());

	AActor* NewActor = World->SpawnActorDeferred<AActor>(
		ActorClass,
		SpawnTransform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (!NewActor)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[SpawnDebug][%s] SpawnIntoWorld SpawnActorDeferred failed ActorClass=%s"),
			*GetNameSafe(this),
			*GetNameSafe(ActorClass.Get()));
		return nullptr;
	}

	OnSpawnedActorCreated(NewActor, Context);
	NewActor->FinishSpawning(SpawnTransform);

	UE_LOG(LogTemp, Warning,
		TEXT("[SpawnDebug][%s] SpawnIntoWorld Success Actor=%s Replicated=%d Owner=%s"),
		*GetNameSafe(this),
		*GetNameSafe(NewActor),
		NewActor->GetIsReplicated() ? 1 : 0,
		*GetNameSafe(NewActor->GetOwner()));

	SpawnedActor = NewActor;
	return NewActor;
}

TObjectPtr<UNN_ObjectBase> UNN_ObjectBase::GetChildObject(const FName Name)
{
	if (const TObjectPtr<UNN_ObjectBase>* FoundObject = ChildObjects.Find(Name))
	{
		return *FoundObject;
	}

	return nullptr;
}

bool UNN_ObjectBase::SetChildObject(const FName Name, UNN_ObjectBase* Child)
{
	if (!Name.IsValid() || !Child)
	{
		return false;
	}

	if (ChildObjects.Contains(Name))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UNN_ObjectBase::SetChildObject - Child already registered. Parent=%s Name=%s Child=%s"),
			*GetNameSafe(this),
			*Name.ToString(),
			*GetNameSafe(Child));
		return false;
	}

	ChildObjects.Add(Name, Child);
	return true;
}
