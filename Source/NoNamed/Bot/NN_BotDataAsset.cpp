#include "NN_BotDataAsset.h"

#include "NN_BotObjectBase.h"
#include "NoNamed/Core/NN_ObjectBase.h"

UNN_ObjectBase* UNN_BotDataAsset::CreateInstance(UObject* Outer)
{
	if (!Outer)
	{
		return nullptr;
	}

	TSubclassOf<UNN_ObjectBase> TargetClass = ObjectClass;
	if (!TargetClass)
	{
		TargetClass = UNN_BotObjectBase::StaticClass();
	}

	UNN_ObjectBase* NewObjectInstance = NewObject<UNN_ObjectBase>(Outer, TargetClass);
	if (NewObjectInstance)
	{
		NewObjectInstance->SetDataAsset(this);
	}

	return NewObjectInstance;
}
