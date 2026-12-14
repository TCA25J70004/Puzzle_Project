#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LaserEmitter.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

UCLASS()
class PUZZLE_PROJECT_API ALaserEmitter : public AActor
{
	GENERATED_BODY()

public:
	ALaserEmitter();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Laser")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 每一段光线的最大长度（厘米） */
	UPROPERTY(EditAnywhere, Category = "Laser")
	float MaxRange = 5000.f;

	/** 最多经过几个折射方块，防止两个方块互相对射导致死循环 */
	UPROPERTY(EditAnywhere, Category = "Laser")
	int32 MaxRedirects = 8;

	/** 光束粗细（厘米） */
	UPROPERTY(EditAnywhere, Category = "Laser|Visual")
	float BeamThickness = 4.f;

	UPROPERTY(EditAnywhere, Category = "Laser|Visual")
	TObjectPtr<UStaticMesh> BeamMesh;

	UPROPERTY(EditAnywhere, Category = "Laser|Visual")
	TObjectPtr<UMaterialInterface> BeamMaterial;

private:
	void ComputeBeamPath(TArray<FVector>& OutPoints, AActor*& OutFinalTarget) const;
	void UpdateBeamVisual(const TArray<FVector>& Points);
	void UpdateTarget(AActor* NewTarget);
	UStaticMeshComponent* CreateBeamSegment();
	FVector GetMuzzleLocation() const;

	/** 光束分段的对象池；必须是 UPROPERTY，否则会被垃圾回收 */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BeamSegments;

	/** 当前光线最终照到的目标 */
	TWeakObjectPtr<AActor> CurrentTarget;
};