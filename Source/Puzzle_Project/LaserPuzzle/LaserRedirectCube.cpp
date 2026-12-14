#include "LaserRedirectCube.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ALaserRedirectCube::ALaserRedirectCube()
{
	// 父类构造函数已经设置好了物理模拟、碰撞和 10kg 的质量，这里只需要换模型

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(
		TEXT("/Game/Mesh/SM/SM_LaserRedirectCube.SM_LaserRedirectCube"));
	if (CubeFinder.Succeeded())
	{
		Mesh->SetStaticMesh(CubeFinder.Object);
		Mesh->SetRelativeScale3D(FVector(1.f));   // 模型本身已经是 50cm，不需要父类的 0.5 倍缩放
	}

	// 锁定绕 X 轴和 Y 轴的旋转：方块可以水平转动，但永远不会翻倒
	Mesh->BodyInstance.bLockXRotation = true;
	Mesh->BodyInstance.bLockYRotation = true;
}

bool ALaserRedirectCube::RedirectLaser(const FHitResult& Hit, const FVector& InDirection,
	FVector& OutOrigin, FVector& OutDirection) const
{
	// 无论光线从哪里射入，都从方块正面（+X）水平射出
	FVector Forward = GetActorForwardVector();
	Forward.Z = 0.f;
	if (!Forward.Normalize())
	{
		return false;
	}

	OutOrigin = GetActorLocation();   // 从方块中心出发；发射器会忽略方块自身，所以光线会从正面穿出
	OutDirection = Forward;
	return true;
}