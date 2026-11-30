// BrokenLampActor.h
// 坏掉的电灯：闪烁（交给 UFlickerLightComponent）+ Niagara 火花 + 最终烧毁

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BrokenLampActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UBoxComponent;
class USoundBase;
class UMaterialInstanceDynamic;
class UFlickerLightComponent;

UENUM()
enum class ELampState : uint8
{
	Normal,       // 正常点亮
	Malfunction,  // 故障中：闪烁 + 火花
	BurnedOut     // 已烧毁：熄灭
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLampBurnedOut);

UCLASS()
class PUZZLE_PROJECT_API ABrokenLampActor : public AActor
{
	GENERATED_BODY()

public:
	ABrokenLampActor();

	UFUNCTION(CallInEditor, Category = "Broken Lamp|Control")
	void StartMalfunction();

	UFUNCTION(CallInEditor, Category = "Broken Lamp|Control")
	void StopMalfunction();

	UFUNCTION(CallInEditor, Category = "Broken Lamp|Control")
	void TriggerBurnout();

	/** 立即喷一次火花。CountScale 用来放大/缩小火花数量 */
	void EmitSparks(float CountScale = 1.f);

	UFUNCTION(CallInEditor, Category = "Broken Lamp|Control")
	void DebugEmitSparks() { EmitSparks(1.f); }

	ELampState GetLampState() const { return LampState; }

	UPROPERTY(BlueprintAssignable, Category = "Broken Lamp")
	FOnLampBurnedOut OnBurnedOut;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// ───────── 组件 ─────────
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LampMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> LampLight;

	/** 闪烁交给已有的组件。闪烁节奏、DimRatio、滋滋声都在这个组件的 Details 里调 */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UFlickerLightComponent> FlickerComponent;

	/** 火花的发生位置（在视口里拖到灯泡/断线的位置） */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> SparkPoint;

	/** 常驻的 Niagara 组件：反复“重置+激活”来播放每一次火花 */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> SparkComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerVolume;

	// ───────── 资源 ─────────
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Assets")
	TObjectPtr<UNiagaraSystem> SparkSystem;

	/** 烧毁时用的 Niagara System。为空则用 SparkSystem */
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Assets")
	TObjectPtr<UNiagaraSystem> BurnoutSystem;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Assets")
	TObjectPtr<USoundBase> SparkSound;

	// ───────── 启动方式 ─────────
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Start")
	bool bStartMalfunctionOnBeginPlay = false;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Start")
	bool bStartOnPlayerEnterTrigger = true;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Start")
	bool bBurnoutAfterDuration = false;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Start", meta = (EditCondition = "bBurnoutAfterDuration", ClampMin = "0.5"))
	float BurnoutDelay = 8.f;

	// ───────── 火花 ─────────
	/** 每一轮闪烁开始时冒火花的概率（不是每次接触不良都打火花，更自然） */
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "0", ClampMax = "1"))
	float SparkChancePerBurst = 0.7f;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "1"))
	int32 SparkCountMin = 15;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "1"))
	int32 SparkCountMax = 40;

	/** HDR 颜色：数值大于 1 才会产生 Bloom 发光感 */
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks")
	FLinearColor SparkColor = FLinearColor(10.f, 4.f, 1.2f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "0"))
	float SparkSpeed = 350.f;

	/** 冒火花瞬间的短路闪光 */
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "0"))
	float FlashDuration = 0.06f;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "0"))
	float FlashBrightness = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Sparks", meta = (ClampMin = "1"))
	float BurnoutSparkScale = 3.0f;

	// ───────── Niagara User Parameter 名 ─────────
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Niagara Params")
	FName SparkCountParam = TEXT("SparkCount");

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Niagara Params")
	FName SparkColorParam = TEXT("SparkColor");

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Niagara Params")
	FName SparkSpeedParam = TEXT("SparkSpeed");

	// ───────── 灯泡自发光材质 ─────────
	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Emissive")
	int32 BulbMaterialIndex = 0;

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Emissive")
	FName EmissiveParamName = TEXT("EmissiveStrength");

	UPROPERTY(EditAnywhere, Category = "Broken Lamp|Emissive", meta = (ClampMin = "0"))
	float BaseEmissive = 20.f;

private:
	/** FlickerComponent 的事件回调 */
	void HandleFlickerBurst();
	void HandleBrightnessChanged(float Ratio);

	void ConfigureSparkParams(UNiagaraComponent* NiagaraComp, float CountScale) const;
	void PlaySparkSound(float Scale) const;
	void SetBulbEmissive(float Ratio);

	ELampState LampState = ELampState::Normal;

	/** 烧毁后灯泡已经“死”了，忽略之后的亮度通知 */
	bool bBulbDead = false;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BulbMID;

	FTimerHandle AutoBurnoutTimer;
	FTimerHandle BurnoutOffTimer;
	FTimerHandle ResidualSparkTimer;
};