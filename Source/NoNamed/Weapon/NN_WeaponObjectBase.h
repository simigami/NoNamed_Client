#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Item/NN_ItemObjectBase.h"
#include "NoNamed/Weapon/NN_WeaponDataAsset.h" // For ENN_WeaponClass
#include "NoNamed/Interface/NN_CombatWeaponInterface.h"
#include "NN_WeaponObjectBase.generated.h"

/**
 * Base UObject logic instance for weapons.
 */
UCLASS(Blueprintable)
class NONAMED_API UNN_WeaponObjectBase : public UNN_ItemObjectBase, public INN_CombatWeaponInterface
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void SetDataAsset(UNN_DataAsset* InDataAsset) override;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	ENN_WeaponClass GetWeaponClass() const;
	
	UFUNCTION(BlueprintPure, Category = "Weapon")
	ENN_WeaponFireMode GetWeaponFireMode() const;
	
	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetWeaponSemiAutoCount() const;
	
	UFUNCTION(Blueprintable, Category = "Drop")
	void DropToWorld(const FVector& Location, const FRotator& Rotation);
	
	//~ Begin INN_CombatWeaponInterface interface
	virtual bool CanStartFire() const override;
	virtual bool TryStartFire() override;
	virtual void FallbackStartFire() override;
	virtual void HandleStartFire() override;
	virtual void StartFire() override;

	virtual bool CanStopFire() const override;
	virtual bool TryStopFire() override;
	virtual void FallbackStopFire() override;
	virtual void HandleStopFire() override;
	virtual void StopFire() override;

	virtual bool CanFireShot() const override;
	virtual bool TryFireShot() override;
	virtual void FallbackFireShot() override;
	virtual void HandleFireShot() override;
	virtual void FireShot() override;

	virtual bool CanReload() const override;
	virtual bool TryReload() override;
	virtual void FallbackReload() override;
	virtual void HandleReload() override;
	virtual void Reload() override;
	virtual void FinishReload() override;
	//~ End INN_CombatWeaponInterface interface

protected:
	void ExecuteLineTrace();
	
	UPROPERTY(VisibleAnywhere, Replicated, Category = "Weapon|State")
	bool bCanFireWeapon = true;
	
	UPROPERTY(VisibleAnywhere, Replicated, Category = "Weapon|State")
	bool bCanReload = true;

	UPROPERTY(VisibleAnywhere, ReplicatedUsing=OnRep_AmmoChanged, Category = "Weapon|State")
	int32 MaxReserveAmmo = 0;
	
	UPROPERTY(VisibleAnywhere, ReplicatedUsing=OnRep_AmmoChanged, Category = "Weapon|State")
	int32 CurrentAmmo = 0;
	
	UFUNCTION()
	void OnRep_AmmoChanged();

	UPROPERTY(VisibleAnywhere, Category = "Weapon|State")
	uint8 SemiAutoShotCount = 0;
	
	UPROPERTY(VisibleAnywhere, Category = "Weapon|State")
	double LastFireTime = 0.0;

	/** World time when StartFire was called (-1 = not firing) */
	double FirePressTime = -1.0;

	float PreparedReloadTime = 0.0f;

	FTimerHandle FireTimerHandle;
	FTimerHandle ReloadTimerHandle;
};
