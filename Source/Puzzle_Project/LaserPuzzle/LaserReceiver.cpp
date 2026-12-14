#include "LaserReceiver.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ALaserReceiver::ALaserReceiver()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ReceiverFinder(
		TEXT("/Game/Mesh/SM/SM_LaserReceiver.SM_LaserReceiver"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackFinder(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	if (ReceiverFinder.Succeeded())
	{
		Mesh->SetStaticMesh(ReceiverFinder.Object);
	}
	else if (FallbackFinder.Succeeded())
	{
		Mesh->SetStaticMesh(FallbackFinder.Object);
		Mesh->SetRelativeScale3D(FVector(0.5f));
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OnFinder(
		TEXT("/Game/Mesh/SM/mat/M_LaserReceiver_On.M_LaserReceiver_On"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OffFinder(
		TEXT("/Game/Mesh/SM/mat/M_LaserReceiver_Off.M_LaserReceiver_Off"));
	if (OnFinder.Succeeded()) { OnMaterial = OnFinder.Object; }
	if (OffFinder.Succeeded()) { OffMaterial = OffFinder.Object; }
}

void ALaserReceiver::BeginPlay()
{
	Super::BeginPlay();
	UpdateVisual();
}

void ALaserReceiver::OnLaserHitChanged(AActor* Source, bool bHit)
{
	FTimerManager& TimerManager = GetWorldTimerManager();

	if (bHit)
	{
		LitSources.Add(Source);
		TimerManager.ClearTimer(ReleaseTimerHandle);
		SetIsOn(true);
	}
	else
	{
		LitSources.Remove(Source);
		if (LitSources.Num() == 0)
		{
			TimerManager.SetTimer(ReleaseTimerHandle, this, &ALaserReceiver::OnReleaseTimerExpired, ReleaseDelay, false);
		}
	}
}

void ALaserReceiver::OnReleaseTimerExpired()
{
	if (LitSources.Num() == 0)
	{
		SetIsOn(false);
	}
}

void ALaserReceiver::OnStateChanged()
{
	UpdateVisual();
}

void ALaserReceiver::UpdateVisual()
{
	UMaterialInterface* Mat = bIsOn ? OnMaterial : OffMaterial;
	if (!Mat)
	{
		return;
	}

	// 优先只替换名为 Indicator 的材质槽；没有这个槽时（比如还在用占位模型），替换第 0 个槽
	static const FName IndicatorSlot(TEXT("Indicator"));
	if (Mesh->GetMaterialIndex(IndicatorSlot) != INDEX_NONE)
	{
		Mesh->SetMaterialByName(IndicatorSlot, Mat);
	}
	else
	{
		Mesh->SetMaterial(0, Mat);
	}
}