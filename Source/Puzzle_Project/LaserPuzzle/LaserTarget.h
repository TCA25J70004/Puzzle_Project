#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LaserTarget.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class ULaserTarget : public UInterface
{
	GENERATED_BODY()
};

class PUZZLE_PROJECT_API ILaserTarget
{
	GENERATED_BODY()

public:
	/**
	 * 光线撞到自己时调用。
	 * 返回 true 表示光线要继续前进，并通过 OutOrigin / OutDirection 给出新的起点和方向。
	 */
	virtual bool RedirectLaser(const FHitResult& Hit, const FVector& InDirection,
		FVector& OutOrigin, FVector& OutDirection) const
	{
		return false;
	}

	/** 被某个发射器的光线照到 / 不再照到时调用（只在变化时调用一次） */
	virtual void OnLaserHitChanged(AActor* Source, bool bHit) {}
};