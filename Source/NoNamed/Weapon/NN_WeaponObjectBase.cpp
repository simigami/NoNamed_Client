#include "NN_WeaponObjectBase.h"
#include "NN_WeaponDataAsset.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

#include "Net/UnrealNetwork.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NoNamed/Subsystem/NN_CombatSubsystem.h"
#include "NoNamed/types.h"
#include "NoNamed/Weapon/NN_WeaponActor.h"

void UNN_WeaponObjectBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(UNN_WeaponObjectBase, bCanFireWeapon);
	DOREPLIFETIME(UNN_WeaponObjectBase, bCanReload);
	DOREPLIFETIME(UNN_WeaponObjectBase, CurrentAmmo);
	DOREPLIFETIME(UNN_WeaponObjectBase, MaxReserveAmmo);
}

void UNN_WeaponObjectBase::SetDataAsset(UNN_DataAsset* InDataAsset)
{
	Super::SetDataAsset(InDataAsset);
	
	if (const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(InDataAsset))
	{
		CurrentAmmo = WeaponData->MagazineSize;
		MaxReserveAmmo = WeaponData->MaxReserveAmmo;
	}
}

ENN_WeaponClass UNN_WeaponObjectBase::GetWeaponClass() const
{
	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	return WeaponData ? WeaponData->WeaponClass : ENN_WeaponClass::None;
}

ENN_WeaponFireMode UNN_WeaponObjectBase::GetWeaponFireMode() const
{
	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	return WeaponData ? WeaponData->FireMode : ENN_WeaponFireMode::None;
}

int32 UNN_WeaponObjectBase::GetWeaponSemiAutoCount() const
{
	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	if (WeaponData && WeaponData->FireMode == ENN_WeaponFireMode::SemiAuto)
	{
		return WeaponData->SemiAutoCount;
	}
	
	return 0;
}

void UNN_WeaponObjectBase::DropToWorld(const FVector& Location, const FRotator& Rotation)
{
}

bool UNN_WeaponObjectBase::CanStartFire() const
{
	return Cast<UNN_WeaponDataAsset>(DataAsset) != nullptr && GetWorld() != nullptr;
}

bool UNN_WeaponObjectBase::TryStartFire()
{
	if (!CanStartFire())
	{
		FallbackStartFire();
		return false;
	}

	HandleStartFire();
	return true;
}

void UNN_WeaponObjectBase::FallbackStartFire()
{
}

void UNN_WeaponObjectBase::HandleStartFire()
{
	bCanFireWeapon = true;
	
	if (UWorld* World = GetWorld())
	{
		FirePressTime = World->GetTimeSeconds();
	}
	
	UE_LOG(LogTemp, Log, TEXT("UNN_WeaponObjectBase::HandleStartFire - Fire started. Magazine: %d, Reserve: %d"), CurrentAmmo, MaxReserveAmmo);
	StartFire();
}

void UNN_WeaponObjectBase::StartFire()
{
	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	if (!WeaponData)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TryFireShot();

	if (WeaponData->FireMode != ENN_WeaponFireMode::Single)
	{
		// TODO: IOCP, Replace timer-driven auto fire with server-authoritative fire cadence.
		const float Interval = 60.0f / WeaponData->FireRateRPM;
		
		GetWorld()->GetTimerManager().SetTimer(FireTimerHandle, FTimerDelegate::CreateLambda([this]() 
			{
				bool bResult = TryFireShot();
				if (!bResult)
				{
					FallbackFireShot();
				}
			}), Interval, true);
	}
}

bool UNN_WeaponObjectBase::CanStopFire() const
{
	return true;
}

bool UNN_WeaponObjectBase::TryStopFire()
{
	if (!CanStopFire())
	{
		FallbackStopFire();
		return false;
	}

	HandleStopFire();
	return true;
}

void UNN_WeaponObjectBase::FallbackStopFire()
{
}

void UNN_WeaponObjectBase::HandleStopFire()
{
	StopFire();
}

void UNN_WeaponObjectBase::StopFire()
{
	bCanFireWeapon = false;

	if (GetWeaponFireMode() == ENN_WeaponFireMode::SemiAuto)
	{
		SemiAutoShotCount = 0;
	}

	FirePressTime = -1.0;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FireTimerHandle);
	}
}

bool UNN_WeaponObjectBase::CanFireShot() const
{
	if (!bCanFireWeapon)
	{
		return false;
	}

	// TODO: IOCP, Move authoritative fire-state validation to the server.
	if (CurrentAmmo <= 0)
	{
		return false;
	}

	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	if (!WeaponData || WeaponData->FireRateRPM <= 0.0f)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// TODO: IOCP, Server owns fire cadence; client RPM gate is temporary prediction only.
	const double CurrentTime = World->GetTimeSeconds();
	const double Cooldown = 60.0 / WeaponData->FireRateRPM;
	if (CurrentTime - LastFireTime < Cooldown)
	{
		return false;
	}

	if (GetWeaponFireMode() == ENN_WeaponFireMode::SemiAuto)
	{
		if (SemiAutoShotCount >= GetWeaponSemiAutoCount())
		{
			return false;
		}
	}

	return true;
}

bool UNN_WeaponObjectBase::TryFireShot()
{
	if (!CanFireShot())
	{
		FallbackFireShot();
		return false;
	}

	HandleFireShot();
	return true;
}

void UNN_WeaponObjectBase::FallbackFireShot()
{
	TryStopFire();
}

void UNN_WeaponObjectBase::HandleFireShot()
{
	FireShot();
}

void UNN_WeaponObjectBase::FireShot()
{
	// TODO: IOCP, Server should own ammo consumption and shot creation.
	const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset);
	if (CurrentAmmo <= 0 || !WeaponData || WeaponData->FireRateRPM <= 0.0f)
	{
		TryStopFire();
		return;
	}

	const UWorld* World = GetWorld();
	const double CurrentTime = World ? World->GetTimeSeconds() : 0.0;
	const double Cooldown = 60.0 / WeaponData->FireRateRPM;
	if (World && CurrentTime - LastFireTime < Cooldown)
	{
		// TODO: IOCP, Server owns fire cadence; skip this tick without ending hold-to-fire.
		return;
	}
	
	if (GetWeaponFireMode() == ENN_WeaponFireMode::SemiAuto)
	{
		++SemiAutoShotCount;
	}

	CurrentAmmo--;
	LastFireTime = CurrentTime;
	UE_LOG(LogTemp, Log, TEXT("UNN_WeaponObjectBase::FireShot - Fired. Magazine: %d, Reserve: %d"), CurrentAmmo, MaxReserveAmmo);
	ExecuteLineTrace();
}

bool UNN_WeaponObjectBase::CanReload() const
{
	// TODO: IOCP, Validate reload state on the server.
	if (!bCanReload)
	{
		return false;
	}
	
	if (MaxReserveAmmo == 0)
	{
		return false;
	}
	
	if (const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset))
	{
		if (CurrentAmmo == WeaponData->MagazineSize)
		{
			return false;
		}
	}

	return true;
}

bool UNN_WeaponObjectBase::TryReload()
{
	if (!CanReload())
	{
		FallbackReload();
		return false;
	}

	HandleReload();
	return true;
}

void UNN_WeaponObjectBase::FallbackReload()
{
}

void UNN_WeaponObjectBase::HandleReload()
{
	if (const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset))
	{
		PreparedReloadTime = WeaponData->ReloadTime;
	}

	UE_LOG(LogTemp, Log, TEXT("UNN_WeaponObjectBase::HandleReload - Reload prepared (%.2fs). Magazine: %d, Reserve: %d"),
		PreparedReloadTime, CurrentAmmo, MaxReserveAmmo);
	
	Reload();
}

void UNN_WeaponObjectBase::Reload()
{
	// TODO: IOCP, Implement authoritative reload timing and ammo transfer on the server.
	StopFire();
	
	bCanReload = false;
	bCanFireWeapon = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ReloadTimerHandle, this, &UNN_WeaponObjectBase::FinishReload, PreparedReloadTime, false);
	}
}

void UNN_WeaponObjectBase::FinishReload()
{
	if (const UNN_WeaponDataAsset* WeaponData = Cast<UNN_WeaponDataAsset>(DataAsset))
	{
		const int32 AmmoToFullMagazine = WeaponData->MagazineSize - CurrentAmmo;
		const int32 NextAmmo = MaxReserveAmmo >= AmmoToFullMagazine 
		? AmmoToFullMagazine 
		: MaxReserveAmmo;
		
		CurrentAmmo += NextAmmo;
		MaxReserveAmmo -= NextAmmo;
		
		bCanReload = true;
		bCanFireWeapon = true;

		UE_LOG(LogTemp, Log, TEXT("UNN_WeaponObjectBase::FinishReload - Reload complete. Loaded: %d, Magazine: %d, Reserve: %d"),
			NextAmmo, CurrentAmmo, MaxReserveAmmo);
	}
}

void UNN_WeaponObjectBase::ExecuteLineTrace()
{
	// TODO: IOCP, Replace local hit detection with server-authoritative trace validation.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	FVector TraceDir = FVector::ForwardVector;

	ACharacter* Character = nullptr;
	if (UNN_ObjectBase* ParentObj = Cast<UNN_ObjectBase>(GetOuter()))
	{
		Character = Cast<ACharacter>(ParentObj->SpawnedActor);
	}
	else
	{
		Character = Cast<ACharacter>(GetOuter());
	}
	
	if (!Character || !Character->HasAuthority())
	{
		return;
	}

	if (Character)
	{
		if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
		{
			FRotator CameraRotation;
			PC->GetPlayerViewPoint(Start, CameraRotation);
			TraceDir = CameraRotation.Vector();
			End = Start + (TraceDir * 5000.0f);
		}
	}

	if (Start.IsNearlyZero() && SpawnedActor)
	{
		Start = SpawnedActor->GetActorLocation();
		TraceDir = SpawnedActor->GetActorForwardVector();
		End = Start + (TraceDir * 5000.0f);
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	if (SpawnedActor)
	{
		Params.AddIgnoredActor(SpawnedActor);
		if (SpawnedActor->GetOwner())
		{
			Params.AddIgnoredActor(SpawnedActor->GetOwner());
		}
	}
	if (Character)
	{
		Params.AddIgnoredActor(Character);
	}
	
	World->LineTraceSingleByChannel(Hit, Start, End, ECC_Pawn, Params);

	if (Hit.bBlockingHit)
	{
		if (ANN_CharacterBase* HitCharacter = Cast<ANN_CharacterBase>(Hit.GetActor()))
		{
			if (USkeletalMeshComponent* HitMesh = HitCharacter->GetMesh())
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[CombatDebug][%s] LineTraceHitCharacter Target=%s Comp=%s Bone=%s Impact=%s MeshWorldLoc=%s MeshRelLoc=%s MeshRelRot=%s"),
					*GetNameSafe(this),
					*GetNameSafe(HitCharacter),
					*GetNameSafe(Hit.GetComponent()),
					*Hit.BoneName.ToString(),
					*Hit.ImpactPoint.ToString(),
					*HitMesh->GetComponentLocation().ToString(),
					*HitMesh->GetRelativeLocation().ToString(),
					*HitMesh->GetRelativeRotation().ToString());
				
				const EBulletHitPart HitPart = NNCombatTypes::ResolveHitPartFromBone(Hit.BoneName);
				UE_LOG(LogTemp, Warning,
					TEXT("[Combat][%s] Bone=%s Instigator=%s Victim=%s Weapon=%s"),
					NNCombatTypes::GetHitPartName(HitPart),
					*Hit.BoneName.ToString(),
					*GetNameSafe(Cast<ANN_CharacterBase>(Character)),
					*GetNameSafe(HitCharacter),
					*GetNameSafe(SpawnedActor));

				FNN_CombatContext CombatContext;
				CombatContext.Instigator = Character ? Cast<ANN_CharacterBase>(Character) : nullptr;
				CombatContext.Victim = HitCharacter ? HitCharacter : nullptr;
				CombatContext.CombatInfo.AttackedWeapon = SpawnedActor ? Cast<ANN_WeaponActor>(SpawnedActor) : nullptr;
				CombatContext.CombatInfo.AttackedWeaponData = DataAsset ? Cast<UNN_WeaponDataAsset>(DataAsset) : nullptr;
				CombatContext.CombatInfo.BulletHitPart = HitPart;
				
				UNN_CombatSubsystem* CombatSubsystem = World->GetGameInstance()->GetSubsystem<UNN_CombatSubsystem>();
				if (CombatSubsystem)
				{
					CombatSubsystem->TryResolveCombat(&CombatContext);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("[Combat] CombatSubsystem is null. HitPart=%s Victim=%s"),
						NNCombatTypes::GetHitPartName(HitPart),
						*GetNameSafe(HitCharacter));
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[CombatDebug][%s] LineTraceHitCharacter Target=%s Impact=%s Mesh=None"),
					*GetNameSafe(this),
					*GetNameSafe(HitCharacter),
					*Hit.ImpactPoint.ToString());
			}
		}
	}
	
	DrawDebugLine(World, Start, Hit.bBlockingHit ? Hit.ImpactPoint : End, FColor::Red, false, 0.1f, 0, 2.0f);
}

void UNN_WeaponObjectBase::OnRep_AmmoChanged()
{
}
