#include "NN_CharacterObjectBase.h"

#include "NN_CharacterBase.h"
<<<<<<< Updated upstream
=======
#include "NN_EquipmentComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
>>>>>>> Stashed changes
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NoNamed/Data/NN_CharacterDataAsset.h"
#include "NoNamed/Weapon/NN_WeaponObjectBase.h"

TSubclassOf<APawn> UNN_CharacterObjectBase::GetPawnClass() const
{
	if (!DataAsset)
	{
		return nullptr;
	}

	const UNN_CharacterDataAsset* CharacterData = Cast<UNN_CharacterDataAsset>(DataAsset);
	if (!CharacterData || !CharacterData->ActorClassToSpawn)
	{
		return nullptr;
	}

	UClass* ActorClass = CharacterData->ActorClassToSpawn.Get();
	if (!ActorClass || !ActorClass->IsChildOf(ANN_CharacterBase::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_CharacterObjectBase::GetPawnClass - ActorClassToSpawn must inherit from ANN_CharacterBase."));
		return nullptr;
	}

	return ActorClass;
}

ANN_CharacterBase* UNN_CharacterObjectBase::SpawnCharacter(
	UWorld* World,
	const FTransform& SpawnTransform,
	const FNN_CharacterRuntimeSpawnContext* RuntimeCtx)
{
	if (!World)
	{
		return nullptr;
	}

	PreInit(RuntimeCtx);

	ANN_CharacterBase* NewChar = SpawnDeferred(World, SpawnTransform, RuntimeCtx);
	if (!NewChar)
	{
		return nullptr;
	}

	ContextSetting(NewChar, RuntimeCtx);
	SpawnFinish(NewChar);
	PostInit(NewChar, RuntimeCtx);

	return NewChar;
}

void UNN_CharacterObjectBase::AssembleCharacterSpawnContext(FNN_CharacterObjectSpawnContext& OutContext) const
{
	Super::AssembleCharacterSpawnContext(OutContext);
	
	if (const UNN_CharacterDataAsset* CharacterData = Cast<UNN_CharacterDataAsset>(DataAsset))
	{
		OutContext.Animation = CharacterData->AnimationContext;
		OutContext.MeshTransform = CharacterData->MeshTransformContext;
	}
}

void UNN_CharacterObjectBase::HandleCharacterDeath()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;

	ANN_CharacterBase* Character = Cast<ANN_CharacterBase>(SpawnedActor);
	if (!Character)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UNN_CharacterObjectBase::HandleCharacterDeath - SpawnedActor is missing. Object=%s"),
			*GetNameSafe(this));
		return;
	}

	if (AController* Controller = Character->GetController())
	{
		Controller->UnPossess();
	}

	Character->DisableInput(nullptr);

	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->DisableMovement();
		Movement->StopMovementImmediately();
	}

	if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Handle My Weapons
	UNN_EquipmentComponent* EquipmentComponent = Character->EquipmentComp;
	if (EquipmentComponent)
	{
		if (UNN_WeaponObjectBase* EquippedWeapon = EquipmentComponent->GetEquippedWeapon())
		{
			// TODO
			EquippedWeapon->DropToWorld(Character->GetActorLocation(), Character->GetActorRotation());
			EquipmentComponent->UnequipLoadout(EquippedWeapon);
		}
	}
	
	Character->SetLifeSpan(1.0f);

	UE_LOG(LogTemp, Warning,
		TEXT("UNN_CharacterObjectBase::HandleCharacterDeath - Character removed. Object=%s Actor=%s"),
		*GetNameSafe(this),
		*GetNameSafe(Character));
}

void UNN_CharacterObjectBase::PreInit(const FNN_CharacterRuntimeSpawnContext* RuntimeCtx)
{
	UE_LOG(LogTemp, Log, TEXT("UNN_CharacterObjectBase::PreInit - Preparing character spawn."));
}

ANN_CharacterBase* UNN_CharacterObjectBase::SpawnDeferred(
	UWorld* World,
	const FTransform& SpawnTransform,
	const FNN_CharacterRuntimeSpawnContext* RuntimeCtx)
{
	TSubclassOf<APawn> PawnClass = GetPawnClass();
	if (!PawnClass)
	{
		return nullptr;
	}

	UClass* CharacterClass = PawnClass.Get();
	if (!CharacterClass || !CharacterClass->IsChildOf(ANN_CharacterBase::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("UNN_CharacterObjectBase::SpawnDeferred - PawnClass must inherit from ANN_CharacterBase."));
		return nullptr;
	}

	return World->SpawnActorDeferred<ANN_CharacterBase>(
		CharacterClass,
		SpawnTransform,
		RuntimeCtx ? RuntimeCtx->Ownership.Owner : nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
}

void UNN_CharacterObjectBase::ContextSetting(ANN_CharacterBase* Character, const FNN_CharacterRuntimeSpawnContext* RuntimeCtx)
{
	if (!Character)
	{
		return;
	}

	Character->BindSourceObject(this);

	FNN_CharacterObjectSpawnContext ObjectContext;
	AssembleCharacterSpawnContext(ObjectContext);
	
	Character->ApplySpawnContext(ObjectContext);
	if (RuntimeCtx)
	{
		AssembleRuntimeSpawnContext(Character, *RuntimeCtx);
	}

	UE_LOG(LogTemp, Log, TEXT("UNN_CharacterObjectBase::ContextSetting - Context applied."));
}

void UNN_CharacterObjectBase::SpawnFinish(ANN_CharacterBase* Character)
{
	if (!Character)
	{
		return;
	}

	Character->FinishSpawning(Character->GetTransform());
	SpawnedActor = Character;

	UE_LOG(LogTemp, Log, TEXT("UNN_CharacterObjectBase::SpawnFinish - FinishSpawning completed."));
}

void UNN_CharacterObjectBase::PostInit(ANN_CharacterBase* Character, const FNN_CharacterRuntimeSpawnContext* RuntimeCtx)
{
	if (!RuntimeCtx)
	{
		UE_LOG(LogTemp, Log, TEXT("UNN_CharacterObjectBase::PostInit - Ability system initialization hook."));
	}

	UE_LOG(LogTemp, Log, TEXT("UNN_CharacterObjectBase::PostInit - Character spawn completed."));
}

void UNN_CharacterObjectBase::AssembleRuntimeSpawnContext(
	ANN_CharacterBase* Character,
	const FNN_CharacterRuntimeSpawnContext& RuntimeCtx)
{
	if (!Character)
	{
		return;
	}

	if (RuntimeCtx.Ownership.Owner)
	{
		Character->SetOwner(RuntimeCtx.Ownership.Owner);
	}
}