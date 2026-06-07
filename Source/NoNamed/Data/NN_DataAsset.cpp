#include "NN_DataAsset.h"
#include "NoNamed/Core/NN_ObjectBase.h"

void UNN_DataAsset::BuildSpawnContext(FNN_ObjectSpawnContext& OutContext) const
{
	OutContext.IdentityCtx = Identity;
	OutContext.MeshCtx = Mesh;
}

UNN_ObjectBase* UNN_DataAsset::CreateInstance(UObject* Outer)
{
	if (!Outer)
	{
		return nullptr;
	}

	TSubclassOf<UNN_ObjectBase> TargetClass = ObjectClass;
	if (!TargetClass)
	{
		TargetClass = UNN_ObjectBase::StaticClass();
	}

	UNN_ObjectBase* NewObjectInstance = NewObject<UNN_ObjectBase>(Outer, TargetClass);
	if (NewObjectInstance)
	{
		NewObjectInstance->SetDataAsset(this);
	}

	return NewObjectInstance;
}

UNN_ObjectBase* UNN_DataAsset::CreateInstance(UNN_ObjectBase* ParentObject)
{
	if (!ParentObject)
	{
		return nullptr;
	}

	// Call the virtual CreateInstance(UObject* Outer) to create the object with ParentObject as Outer
	UNN_ObjectBase* NewInstance = CreateInstance(Cast<UObject>(ParentObject));
	if (NewInstance)
	{
		NewInstance->SetParentObject(ParentObject);
		ParentObject->SetChildObject(NewInstance->GetFName(), NewInstance);
	}

	return NewInstance;
}
