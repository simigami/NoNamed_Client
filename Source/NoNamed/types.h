#pragma once

#include "CoreMinimal.h"
#include "types.generated.h"

class ANN_CharacterBase;
class ANN_WeaponActor;
class UNN_WeaponDataAsset;

UENUM(BlueprintType)
enum class EBulletHitPart : uint8
{
	None = 0,
	Head,
	Chest,
	Arm,
	Hand,
	Leg,
	Feet,
};

USTRUCT()
struct FNN_CombatInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ANN_WeaponActor> AttackedWeapon = nullptr;

	UPROPERTY()
	TObjectPtr<UNN_WeaponDataAsset> AttackedWeaponData = nullptr;

	UPROPERTY()
	EBulletHitPart BulletHitPart = EBulletHitPart::None;
};

USTRUCT()
struct FNN_CombatContext
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ANN_CharacterBase> Instigator = nullptr;

	UPROPERTY()
	TObjectPtr<ANN_CharacterBase> Victim = nullptr;

	UPROPERTY()
	FNN_CombatInfo CombatInfo;
};

namespace NNBoneHitPartNames
{
	inline const TCHAR* const Head[] = { TEXT("head"), TEXT("neck") };
	inline const TCHAR* const Chest[] = { TEXT("spine"), TEXT("pelvis"), TEXT("clavicle") };
	inline const TCHAR* const Arm[] = { TEXT("upperarm"), TEXT("lowerarm") };
	inline const TCHAR* const Hand[] = { TEXT("hand") };
	inline const TCHAR* const Leg[] = { TEXT("thigh"), TEXT("calf") };
	inline const TCHAR* const Feet[] = { TEXT("foot"), TEXT("ball") };
}

namespace NNCombatTypes
{
	inline const TCHAR* GetHitPartName(EBulletHitPart HitPart)
	{
		switch (HitPart)
		{
		case EBulletHitPart::Head: return TEXT("Head");
		case EBulletHitPart::Chest: return TEXT("Chest");
		case EBulletHitPart::Arm: return TEXT("Arm");
		case EBulletHitPart::Hand: return TEXT("Hand");
		case EBulletHitPart::Leg: return TEXT("Leg");
		case EBulletHitPart::Feet: return TEXT("Feet");
		default: return TEXT("None");
		}
	}

	inline bool ContainsAnyBoneName(const FString& BoneNameLower, const TCHAR* const* Names, int32 NameCount)
	{
		for (int32 Index = 0; Index < NameCount; ++Index)
		{
			if (BoneNameLower.Contains(Names[Index]))
			{
				return true;
			}
		}

		return false;
	}

	inline EBulletHitPart ResolveHitPartFromBone(const FName& BoneName)
	{
		const FString BoneNameLower = BoneName.ToString().ToLower();

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Head, UE_ARRAY_COUNT(NNBoneHitPartNames::Head)))
		{
			return EBulletHitPart::Head;
		}

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Chest, UE_ARRAY_COUNT(NNBoneHitPartNames::Chest)))
		{
			return EBulletHitPart::Chest;
		}

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Arm, UE_ARRAY_COUNT(NNBoneHitPartNames::Arm)))
		{
			return EBulletHitPart::Arm;
		}

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Hand, UE_ARRAY_COUNT(NNBoneHitPartNames::Hand)))
		{
			return EBulletHitPart::Hand;
		}

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Leg, UE_ARRAY_COUNT(NNBoneHitPartNames::Leg)))
		{
			return EBulletHitPart::Leg;
		}

		if (ContainsAnyBoneName(BoneNameLower, NNBoneHitPartNames::Feet, UE_ARRAY_COUNT(NNBoneHitPartNames::Feet)))
		{
			return EBulletHitPart::Feet;
		}

		return EBulletHitPart::None;
	}
}
