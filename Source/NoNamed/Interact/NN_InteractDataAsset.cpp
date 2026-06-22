#include "NN_InteractDataAsset.h"

#include "NN_InteractObjectBase.h"
#include "NoNamed/Character/NN_PlayerController.h"

UNN_ObjectBase* UNN_InteractDataAsset::CreateInstance(UObject* Outer)
{
	if (!Outer)
	{
		return nullptr;
	}

	TSubclassOf<UNN_ObjectBase> TargetClass = ObjectClass;
	if (!TargetClass)
	{
		TargetClass = UNN_InteractObjectBase::StaticClass();
	}

	UNN_ObjectBase* NewInstance = NewObject<UNN_ObjectBase>(Outer, TargetClass);
	if (NewInstance)
	{
		NewInstance->SetDataAsset(this);
	}

	return NewInstance;
}

UInputAction* UNN_InteractDataAsset::ResolveInputAction(const FNN_InteractableObjectSpawnContext& Def,
	const ANN_PlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return nullptr;
	}

	switch (Def.InteractCtx.InputSlot)
	{
	case ENN_InteractInputSlot::Interact:
		return PlayerController->InteractAction;
	case ENN_InteractInputSlot::Use:
		return PlayerController->UseAction;
	case ENN_InteractInputSlot::Custom:
		return Def.InteractCtx.CustomInputAction;
	default:
		return nullptr;
	}
}