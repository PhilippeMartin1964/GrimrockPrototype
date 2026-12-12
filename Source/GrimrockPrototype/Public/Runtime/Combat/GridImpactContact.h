#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;
struct FClosestPointOnPhysicsAsset;

namespace GridImpactContact
{
	enum class ESurface : uint8
	{
		Unavailable,
		PhysicsAsset,
		VisualBounds
	};

	// Shared query only. Each caller chooses its approach and fallback policy.
	GRIMROCKPROTOTYPE_API bool FindPhysicsSurface(const USkeletalMeshComponent& Mesh, const FVector& QueryWorld, FClosestPointOnPhysicsAsset& Out);
	GRIMROCKPROTOTYPE_API ESurface ResolveMelee(const USkeletalMeshComponent& Mesh, const FVector& SourceWorld, FTransform& ContactToWorld);
	GRIMROCKPROTOTYPE_API bool MakeFrame(const FVector& PointWorld, const FVector& NormalWorld, FTransform& ContactToWorld);
	GRIMROCKPROTOTYPE_API FTransform Compose(const FTransform& ContactToWorld, const FVector& LocalOffset, const FRotator& LocalRotation, const FVector& Scale);
}
