#pragma once

#include "CoreMinimal.h"
#include "SwitchBase.h"
#include "LaserPuzzle/LaserTarget.h"
#include "LaserReceiver.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class PUZZLE_PROJECT_API ALaserReceiver : public ASwitchBase, public ILaserTarget
{
	GENERATED_BODY()

public:
	ALaserReceiver();

	virtual void OnLaserHitChanged(AActor* Source, bool bHit) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnStateChanged() override;

	// 状态由"是否被照到"决定，和压力板一样，不从旗标恢复
	virtual bool ShouldRestoreFromFlag() const override { return false; }

	UPROPERTY(VisibleAnywhere, Category = "Laser Receiver")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Laser Receiver|Visual")
	TObjectPtr<UMaterialInterface> OnMaterial;

	UPROPERTY(EditAnywhere, Category = "Laser Receiver|Visual")
	TObjectPtr<UMaterialInterface> OffMaterial;

	/** 光线离开后延迟多久才熄灭（秒），防止移动方块时光线闪烁导致门反复开关 */
	UPROPERTY(EditAnywhere, Category = "Laser Receiver")
	float ReleaseDelay = 0.2f;

private:
	void UpdateVisual();
	void OnReleaseTimerExpired();

	/** 当前正在照射自己的所有发射器 */
	TSet<TWeakObjectPtr<AActor>> LitSources;

	FTimerHandle ReleaseTimerHandle;
};