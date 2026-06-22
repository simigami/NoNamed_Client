#include "NN_CombatSubsystem.h"

#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Character/NN_CharacterObjectBase.h"
#include "NoNamed/Core/NN_PlayerState.h"
#include "NoNamed/Weapon/NN_WeaponDataAsset.h"

void UNN_CombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNN_CombatSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UNN_CombatSubsystem::TryResolveCombat(FNN_CombatContext* CombatContext)
{
	if (!CombatContext)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] TryResolveCombat skipped - CombatContext is null."));
		return;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] TryResolveCombat skipped - client world."));
		return;
	}

	HandleTryResolveCombat(CombatContext);
}

void UNN_CombatSubsystem::HandleTryResolveCombat(const FNN_CombatContext* CombatContext)
{
	if (!CombatContext)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] HandleTryResolveCombat skipped - CombatContext is null."));
		return;
	}

	if (!CombatContext->Instigator || !CombatContext->Victim)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat] HandleTryResolveCombat skipped - Instigator=%s Victim=%s"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()));
		return;
	}

	if (CombatContext->Victim->IsDead())
	{
		return;
	}

	const UNN_WeaponDataAsset* WeaponData = CombatContext->CombatInfo.AttackedWeaponData;
	if (!WeaponData)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat] HandleTryResolveCombat skipped - WeaponData is null. Instigator=%s Victim=%s"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()));
		return;
	}

	const EBulletHitPart HitPart = CombatContext->CombatInfo.BulletHitPart;
	const int32 BaseDamage = WeaponData->Damage;
	int32 FinalDamage = BaseDamage;

	switch (HitPart)
	{
	case EBulletHitPart::Head:
		FinalDamage = FMath::RoundToInt(static_cast<float>(BaseDamage) * WeaponData->HeadshotMultiplier);
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Head] Instigator=%s Victim=%s BaseDamage=%d Multiplier=%.2f FinalDamage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			BaseDamage,
			WeaponData->HeadshotMultiplier,
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	case EBulletHitPart::Chest:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Chest] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	case EBulletHitPart::Arm:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Arm] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	case EBulletHitPart::Hand:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Hand] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	case EBulletHitPart::Leg:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Leg] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	case EBulletHitPart::Feet:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Feet] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	default:
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][None] Instigator=%s Victim=%s Damage=%d VictimHp=%d"),
			*GetNameSafe(CombatContext->Instigator.Get()),
			*GetNameSafe(CombatContext->Victim.Get()),
			FinalDamage,
			CombatContext->Victim->GetHp());
		break;
	}

	const int32 VictimHpBefore = CombatContext->Victim->GetHp();
	CombatContext->Victim->RequestApplyDamage(FinalDamage);
	const int32 VictimHpAfter = CombatContext->Victim->GetHp();

	UE_LOG(LogTemp, Warning,
		TEXT("[Combat][%s] Applied damage. Instigator=%s Victim=%s Damage=%d Hp %d -> %d"),
		NNCombatTypes::GetHitPartName(HitPart),
		*GetNameSafe(CombatContext->Instigator.Get()),
		*GetNameSafe(CombatContext->Victim.Get()),
		FinalDamage,
		VictimHpBefore,
		VictimHpAfter);

	// TODO: Assist
	if (VictimHpBefore > 0 && VictimHpAfter <= 0)
	{
		HandleKill(*CombatContext);
	}
}

void UNN_CombatSubsystem::HandleKill(const FNN_CombatContext& CombatContext)
{
	ANN_CharacterBase* InstigatorCharacter = CombatContext.Instigator.Get();
	ANN_CharacterBase* VictimCharacter = CombatContext.Victim.Get();
	
	if (!InstigatorCharacter || !VictimCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat][Kill] skipped - invalid instigator or victim."));
		return;
	}

	UNN_CharacterObjectBase* VictimObject = Cast<UNN_CharacterObjectBase>(VictimCharacter->GetSourceObject());
	if (!VictimObject)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Combat][Kill] skipped - victim object missing. Victim=%s"),
			*GetNameSafe(VictimCharacter));
		return;
	}

	if (VictimObject->IsDead())
	{
		return;
	}
	
	ANN_PlayerState* InstigatorPS = InstigatorCharacter->GetPlayerState<ANN_PlayerState>();
	ANN_PlayerState* VictimPS = VictimCharacter->GetPlayerState<ANN_PlayerState>();
	
	const bool bSuicide = InstigatorCharacter == VictimCharacter || InstigatorPS == VictimPS;
	
	if (VictimPS)
	{
		++VictimPS->DeathCount;
	}

	if (InstigatorPS && !bSuicide)
	{
		++InstigatorPS->KillCount;
	}

	VictimObject->HandleCharacterDeath();
	
	UE_LOG(LogTemp, Warning,
	TEXT("[Combat][Kill] skipped - victim is dead. Victim=%s"),
	*GetNameSafe(VictimCharacter));
}