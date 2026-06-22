#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Interact/NN_InteractActorBase.h"
#include "NN_InteractLadderActor.generated.h"

class UBoxComponent;
class ANN_CharacterBase;

/**
 * Ladder world actor with top/bottom exit volumes that trigger TryExit on overlap.
 */
UCLASS()
class NONAMED_API ANN_InteractLadderActor : public ANN_InteractActorBase
{
	GENERATED_BODY()

public:
	ANN_InteractLadderActor();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTopExitVolumeBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnBottomExitVolumeBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	void HandleExitVolumeOverlap(AActor* OtherActor);
	void ConfigureExitVolume(UBoxComponent* ExitVolume) const;

	UPROPERTY(VisibleAnywhere, Category = "Ladder|Exit")
	TObjectPtr<UBoxComponent> TopExitVolume;

	UPROPERTY(VisibleAnywhere, Category = "Ladder|Exit")
	TObjectPtr<UBoxComponent> BottomExitVolume;

	UPROPERTY(EditAnywhere, Category = "Ladder|Exit")
	FVector TopExitVolumeExtent = FVector(60.0f, 60.0f, 40.0f);

	UPROPERTY(EditAnywhere, Category = "Ladder|Exit")
	FVector TopExitVolumeOffset = FVector(0.0f, 0.0f, 200.0f);

	UPROPERTY(EditAnywhere, Category = "Ladder|Exit")
	FVector BottomExitVolumeExtent = FVector(60.0f, 60.0f, 40.0f);

	UPROPERTY(EditAnywhere, Category = "Ladder|Exit")
	FVector BottomExitVolumeOffset = FVector(0.0f, 0.0f, -200.0f);
};
