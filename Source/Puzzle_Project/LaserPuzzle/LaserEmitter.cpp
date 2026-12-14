#include "LaserEmitter.h"
#include "LaserPuzzle/LaserTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ALaserEmitter::ALaserEmitter()
{
	PrimaryActorTick.bCanEverTick = true;
	// 在物理模拟之后再计算光路，确保用的是方块这一帧移动后的位置
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> EmitterFinder(
		TEXT("/Game/Mesh/SM/SM_LaserEmitter.SM_LaserEmitter"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackFinder(
		TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (EmitterFinder.Succeeded())
	{
		Mesh->SetStaticMesh(EmitterFinder.Object);
	}
	else if (FallbackFinder.Succeeded())
	{
		// 模型还没做好时，先用一个小方块代替
		Mesh->SetStaticMesh(FallbackFinder.Object);
		Mesh->SetRelativeScale3D(FVector(0.4f));
	}

	// 光束：引擎自带的圆柱体（直径 100、高 100，原点在中心）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		BeamMesh = CylinderFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamMatFinder(
		TEXT("/Game/Mesh/SM/mat/M_LaserBeam.M_LaserBeam"));
	if (BeamMatFinder.Succeeded())
	{
		BeamMaterial = BeamMatFinder.Object;
	}
}

FVector ALaserEmitter::GetMuzzleLocation() const
{
	static const FName MuzzleSocket(TEXT("Muzzle"));
	if (Mesh->DoesSocketExist(MuzzleSocket))
	{
		return Mesh->GetSocketLocation(MuzzleSocket);
	}

	// 没有插槽时：从模型中心稍微往前的位置发射
	return GetActorLocation() + GetActorForwardVector() * 30.f;
}

void ALaserEmitter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TArray<FVector> Points;
	AActor* FinalTarget = nullptr;

	ComputeBeamPath(Points, FinalTarget);
	UpdateBeamVisual(Points);
	UpdateTarget(FinalTarget);
}

void ALaserEmitter::ComputeBeamPath(TArray<FVector>& OutPoints, AActor*& OutFinalTarget) const
{
	FVector Origin = GetMuzzleLocation();
	FVector Direction = GetActorForwardVector();
	OutPoints.Add(Origin);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(LaserTrace), false, this);

	for (int32 Bounce = 0; Bounce <= MaxRedirects; ++Bounce)
	{
		FHitResult Hit;
		const FVector End = Origin + Direction * MaxRange;

		if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params))
		{
			OutPoints.Add(End);   // 什么也没撞到，光线一直延伸到最大距离
			return;
		}

		OutPoints.Add(Hit.ImpactPoint);

		AActor* HitActor = Hit.GetActor();
		const ILaserTarget* Target = Cast<ILaserTarget>(HitActor);

		FVector NewOrigin, NewDirection;
		if (Target && Bounce < MaxRedirects && Target->RedirectLaser(Hit, Direction, NewOrigin, NewDirection))
		{
			// 光线被重定向：从新起点、新方向继续
			OutPoints.Add(NewOrigin);
			Params.AddIgnoredActor(HitActor);   // 下一段射线忽略这个方块，否则会从内部再次撞到它
			Origin = NewOrigin;
			Direction = NewDirection;
			continue;
		}

		// 光线在这里终止；如果撞到的是光线目标（比如接收器），就记录下来
		OutFinalTarget = Target ? HitActor : nullptr;
		return;
	}
}

UStaticMeshComponent* ALaserEmitter::CreateBeamSegment()
{
	UStaticMeshComponent* Segment = NewObject<UStaticMeshComponent>(this);
	Segment->SetStaticMesh(BeamMesh);
	Segment->SetMaterial(0, BeamMaterial);
	Segment->SetMobility(EComponentMobility::Movable);
	Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // 光束本身绝不能挡住射线
	Segment->SetCastShadow(false);

	// 挂在发射器下面（随发射器一起销毁），但使用世界坐标，不受父组件变换的影响
	Segment->SetupAttachment(RootComponent);
	Segment->SetUsingAbsoluteLocation(true);
	Segment->SetUsingAbsoluteRotation(true);
	Segment->SetUsingAbsoluteScale(true);

	Segment->RegisterComponent();   // 运行时创建的组件必须注册，才会被渲染
	return Segment;
}

void ALaserEmitter::UpdateBeamVisual(const TArray<FVector>& Points)
{
	const int32 NumSegments = Points.Num() - 1;

	// 段数不够时才创建新的；多出来的只隐藏，不销毁
	while (BeamSegments.Num() < NumSegments)
	{
		BeamSegments.Add(CreateBeamSegment());
	}

	for (int32 i = 0; i < BeamSegments.Num(); ++i)
	{
		UStaticMeshComponent* Segment = BeamSegments[i];

		if (i >= NumSegments)
		{
			Segment->SetVisibility(false);
			continue;
		}

		const FVector Start = Points[i];
		const FVector Delta = Points[i + 1] - Start;
		const float Length = Delta.Size();

		if (Length < KINDA_SMALL_NUMBER)
		{
			Segment->SetVisibility(false);
			continue;
		}

		// 把圆柱体的 Z 轴对准这一段的方向，放在两点的中间，并沿 Z 轴拉伸到对应长度
		Segment->SetVisibility(true);
		Segment->SetWorldLocationAndRotation(
			Start + Delta * 0.5f,
			FRotationMatrix::MakeFromZ(Delta / Length).Rotator());
		Segment->SetWorldScale3D(FVector(BeamThickness / 100.f, BeamThickness / 100.f, Length / 100.f));
	}
}

void ALaserEmitter::UpdateTarget(AActor* NewTarget)
{
	AActor* OldTarget = CurrentTarget.Get();
	if (OldTarget == NewTarget)
	{
		return;   // 目标没变，什么都不通知
	}

	if (ILaserTarget* Old = Cast<ILaserTarget>(OldTarget))
	{
		Old->OnLaserHitChanged(this, false);
	}
	if (ILaserTarget* New = Cast<ILaserTarget>(NewTarget))
	{
		New->OnLaserHitChanged(this, true);
	}

	CurrentTarget = NewTarget;
}

void ALaserEmitter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 发射器被销毁时，告诉目标"我不再照着你了"
	UpdateTarget(nullptr);
	Super::EndPlay(EndPlayReason);
}