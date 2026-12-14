#pragma once

#include "CoreMinimal.h"
#include "PickupActor.h"
#include "LaserPuzzle/LaserTarget.h"
#include "LaserRedirectCube.generated.h"

UCLASS()
class PUZZLE_PROJECT_API ALaserRedirectCube : public APickupActor, public ILaserTarget
{
	GENERATED_BODY()

public:
	ALaserRedirectCube();

	virtual bool RedirectLaser(const FHitResult& Hit, const FVector& InDirection,
		FVector& OutOrigin, FVector& OutDirection) const override;
};