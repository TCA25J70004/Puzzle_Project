// BrokenLampActor.cpp

#include "BrokenLampActor.h"
#include "FlickerLightComponent.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogBrokenLamp, Log, All);

ABrokenLampActor::ABrokenLampActor()
{
	// 闪烁和火花全部由计时器/事件驱动，不需要 Tick
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	LampMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LampMesh"));
	LampMesh->SetupAttachment(SceneRoot);

	LampLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampLight"));
	LampLight->SetupAttachment(LampMesh);
	LampLight->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	LampLight->SetMobility(EComponentMobility::Movable);

	// 闪烁组件：开局不闪，由 StartMalfunction() 控制
	FlickerComponent = CreateDefaultSubobject<UFlickerLightComponent>(TEXT("FlickerComponent"));
	FlickerComponent->SetStartActive(false);

	SparkPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SparkPoint"));
	SparkPoint->SetupAttachment(LampMesh);
	SparkPoint->SetRelativeLocation(FVector(0.f, 0.f, -15.f));

	SparkComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SparkComponent"));
	SparkComponent->SetupAttachment(SparkPoint);
	SparkComponent->SetAutoActivate(false);

	TriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerVolume"));
	TriggerVolume->SetupAttachment(SceneRoot);
	TriggerVolume->SetBoxExtent(FVector(300.f, 300.f, 200.f));
	TriggerVolume->SetCollisionProfileName(TEXT("Trigger"));
}

void ABrokenLampActor::BeginPlay()
{
	// Super::BeginPlay() 里会调用各组件的 BeginPlay，
	// FlickerComponent 在那时收集 LampLight 并记住原本亮度
	Super::BeginPlay();

	if (SparkSystem)
	{
		SparkComponent->SetAsset(SparkSystem);
	}
	else
	{
		UE_LOG(LogBrokenLamp, Warning, TEXT("%s: SparkSystem 未设置，火花不会显示"), *GetName());
	}

	if (LampMesh->GetNumMaterials() > BulbMaterialIndex)
	{
		BulbMID = LampMesh->CreateAndSetMaterialInstanceDynamic(BulbMaterialIndex);
		SetBulbEmissive(1.f);
	}

	// 监听闪烁组件：闪烁开始 → 冒火花；亮度变化 → 同步灯罩自发光
	FlickerComponent->OnBurstStarted.AddUObject(this, &ABrokenLampActor::HandleFlickerBurst);
	FlickerComponent->OnBrightnessChanged.AddUObject(this, &ABrokenLampActor::HandleBrightnessChanged);

	TriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ABrokenLampActor::OnTriggerBeginOverlap);

	if (bStartMalfunctionOnBeginPlay)
	{
		StartMalfunction();
	}
}

void ABrokenLampActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

void ABrokenLampActor::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bStartOnPlayerEnterTrigger || LampState != ELampState::Normal)
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		StartMalfunction();
	}
}

// ───────────────────────── 状态控制 ─────────────────────────

void ABrokenLampActor::StartMalfunction()
{
	if (LampState != ELampState::Normal)
	{
		return;
	}

	LampState = ELampState::Malfunction;
	FlickerComponent->SetFlickerActive(true);

	// 一进入故障就先“啪”一下，让玩家立刻注意到
	EmitSparks(1.f);

	if (bBurnoutAfterDuration)
	{
		GetWorldTimerManager().SetTimer(AutoBurnoutTimer, this, &ABrokenLampActor::TriggerBurnout, BurnoutDelay, false);
	}
}

void ABrokenLampActor::StopMalfunction()
{
	if (LampState != ELampState::Malfunction)
	{
		return;
	}

	LampState = ELampState::Normal;
	GetWorldTimerManager().ClearTimer(AutoBurnoutTimer);
	FlickerComponent->SetFlickerActive(false); // 组件会自己恢复正常亮度
}

void ABrokenLampActor::TriggerBurnout()
{
	if (LampState == ELampState::BurnedOut)
	{
		return;
	}

	LampState = ELampState::BurnedOut;
	GetWorldTimerManager().ClearTimer(AutoBurnoutTimer);

	// 停止闪烁，再来一次特别强的闪光
	FlickerComponent->SetFlickerActive(false);
	FlickerComponent->PlayFlash(FlashBrightness * 1.5f, 0.12f);

	// 烧毁的大爆发：一次性生成，播完自动销毁
	UNiagaraSystem* SystemToSpawn = BurnoutSystem ? BurnoutSystem.Get() : SparkSystem.Get();
	if (SystemToSpawn)
	{
		UNiagaraComponent* Burst = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			SystemToSpawn,
			SparkPoint->GetComponentLocation(),
			SparkPoint->GetComponentRotation(),
			FVector(1.f),
			/*bAutoDestroy*/ true,
			/*bAutoActivate*/ false); // 参数写完再激活

		if (Burst)
		{
			ConfigureSparkParams(Burst, BurnoutSparkScale);
			Burst->Activate(true);
		}
	}

	PlaySparkSound(BurnoutSparkScale);

	// 闪光结束的同时彻底熄灭。
	// 用 SetVisibility(false) 关灯，和 CutsceneTrigger 的 Light On/Off 效果是同一个开关
	GetWorldTimerManager().SetTimer(BurnoutOffTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				bBulbDead = true;
				LampLight->SetVisibility(false);
				SetBulbEmissive(0.f);
				OnBurnedOut.Broadcast();
			}),
		0.12f, false);

	// 熄灭后的残余小火花
	GetWorldTimerManager().SetTimer(ResidualSparkTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				EmitSparks(0.3f);
			}),
		0.9f, false);
}

// ───────────────────────── 闪烁组件的回调 ─────────────────────────

void ABrokenLampActor::HandleFlickerBurst()
{
	if (LampState == ELampState::Malfunction && FMath::FRand() < SparkChancePerBurst)
	{
		EmitSparks(1.f);
	}
}

void ABrokenLampActor::HandleBrightnessChanged(float Ratio)
{
	// 烧毁后，闪光结束时组件还会再通知一次“恢复亮度”，这里要忽略掉
	if (bBulbDead)
	{
		return;
	}
	SetBulbEmissive(Ratio);
}

// ───────────────────────── 火花 ─────────────────────────

void ABrokenLampActor::EmitSparks(float CountScale)
{
	if (!SparkComponent || !SparkComponent->GetAsset())
	{
		return;
	}

	ConfigureSparkParams(SparkComponent, CountScale);
	SparkComponent->Activate(true); // 重置后重新播放（Niagara 侧 Loop Behavior = Once）

	PlaySparkSound(CountScale);

	// 短路闪光交给闪烁组件，它会在闪光结束后自动回到当前的暗/亮状态
	if (LampState == ELampState::Malfunction)
	{
		FlickerComponent->PlayFlash(FlashBrightness, FlashDuration);
	}
}

void ABrokenLampActor::ConfigureSparkParams(UNiagaraComponent* NiagaraComp, float CountScale) const
{
	if (!NiagaraComp)
	{
		return;
	}

	const float RandomCount = FMath::FRandRange(static_cast<float>(SparkCountMin), static_cast<float>(SparkCountMax));
	const int32 Count = FMath::Max(1, FMath::RoundToInt(RandomCount * CountScale));

	NiagaraComp->SetVariableInt(SparkCountParam, Count);
	NiagaraComp->SetVariableLinearColor(SparkColorParam, SparkColor);
	NiagaraComp->SetVariableFloat(SparkSpeedParam, SparkSpeed * FMath::FRandRange(0.8f, 1.2f));
}

void ABrokenLampActor::PlaySparkSound(float Scale) const
{
	if (!SparkSound)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		this,
		SparkSound,
		SparkPoint->GetComponentLocation(),
		FMath::Clamp(Scale, 0.5f, 1.5f),
		FMath::FRandRange(0.85f, 1.15f));
}

void ABrokenLampActor::SetBulbEmissive(float Ratio)
{
	if (BulbMID)
	{
		BulbMID->SetScalarParameterValue(EmissiveParamName, BaseEmissive * Ratio);
	}
}