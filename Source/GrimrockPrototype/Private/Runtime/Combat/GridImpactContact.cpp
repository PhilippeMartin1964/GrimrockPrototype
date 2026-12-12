#include "Runtime/Combat/GridImpactContact.h"

#include "Components/SkeletalMeshComponent.h"
#include "Math/RotationMatrix.h"

bool GridImpactContact::FindPhysicsSurface(const USkeletalMeshComponent& Mesh, const FVector& QueryWorld, FClosestPointOnPhysicsAsset& Out)
{
	return !QueryWorld.ContainsNaN() && Mesh.GetSkeletalMeshAsset() && Mesh.GetClosestPointOnPhysicsAsset(QueryWorld, Out, false) &&
		!Out.ClosestWorldPosition.ContainsNaN() && Mesh.GetBoneIndex(Out.BoneName) != INDEX_NONE;
}

GridImpactContact::ESurface GridImpactContact::ResolveMelee(const USkeletalMeshComponent& Mesh, const FVector& SourceWorld, FTransform& ContactToWorld)
{
	const FBoxSphereBounds& Bounds = Mesh.Bounds;
	if (!Mesh.GetSkeletalMeshAsset() || !Mesh.IsVisible() || SourceWorld.ContainsNaN() || Bounds.Origin.ContainsNaN() || Bounds.BoxExtent.ContainsNaN() ||
		Bounds.BoxExtent.GetMin() <= UE_SMALL_NUMBER)
	{
		return ESurface::Unavailable;
	}
	const FVector TowardSource = (SourceWorld - Bounds.Origin).GetSafeNormal();
	if (TowardSource.IsNearlyZero())
	{
		return ESurface::Unavailable;
	}

	// Start outside the posed bounds on the attacker's side, even when the camera is close.
	const double Support = FVector::DotProduct(TowardSource.GetAbs(), Bounds.BoxExtent);
	const FVector QueryWorld = Bounds.Origin + TowardSource * (Support + 1.0);
	FClosestPointOnPhysicsAsset Surface;
	if (FindPhysicsSurface(Mesh, QueryWorld, Surface) && FVector::DotProduct(Surface.ClosestWorldPosition - Bounds.Origin, TowardSource) > 0.0 &&
		FVector::DotProduct(Surface.Normal, SourceWorld - Surface.ClosestWorldPosition) > 0.0 &&
		MakeFrame(Surface.ClosestWorldPosition, Surface.Normal, ContactToWorld))
	{
		return ESurface::PhysicsAsset;
	}

	// The centre-to-source ray meets the near face at the first limiting axis.
	const FVector Extent = Bounds.BoxExtent;
	const FVector UnitBoxRay = TowardSource / Extent;
	const double NearFace = 1.0 / UnitBoxRay.GetAbsMax();
	return MakeFrame(Bounds.Origin + TowardSource * NearFace, TowardSource, ContactToWorld) ? ESurface::VisualBounds : ESurface::Unavailable;
}

bool GridImpactContact::MakeFrame(const FVector& PointWorld, const FVector& NormalWorld, FTransform& ContactToWorld)
{
	if (PointWorld.ContainsNaN() || NormalWorld.ContainsNaN())
	{
		return false;
	}
	const FVector X = NormalWorld.GetSafeNormal();
	if (X.IsNearlyZero())
	{
		return false;
	}
	const FVector Up = FMath::Abs(X.Z) < 0.999 ? FVector::UpVector : FVector::ForwardVector;
	ContactToWorld = FTransform(FRotationMatrix::MakeFromXZ(X, Up).ToQuat(), PointWorld);
	return true;
}

FTransform GridImpactContact::Compose(const FTransform& ContactToWorld, const FVector& LocalOffset, const FRotator& LocalRotation, const FVector& Scale)
{
	return FTransform(ContactToWorld.GetRotation() * LocalRotation.Quaternion(), ContactToWorld.TransformPositionNoScale(LocalOffset), Scale);
}
