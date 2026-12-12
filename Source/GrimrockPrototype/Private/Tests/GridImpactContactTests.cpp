#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Runtime/Combat/GridImpactContact.h"

#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridImpactContactFrameTest, "Grimrock.Combat.SpatialRef01.ContactFrame", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridImpactContactFrameTest::RunTest(const FString&)
{
	const FVector Point(273., -147., 61.);
	const FVector Normals[] = { FVector::ForwardVector, FVector::BackwardVector, FVector::RightVector, FVector::LeftVector, FVector(3., 2., 1.).GetSafeNormal(),
		FVector(.000001, 0., 1.).GetSafeNormal(), FVector::DownVector };
	for (const FVector& Normal : Normals)
	{
		FTransform Frame;
		if (!TestTrue(TEXT("Valid cardinal, sloped or near-vertical normal"), GridImpactContact::MakeFrame(Point, Normal, Frame)))
			continue;
		const FVector X = Frame.GetUnitAxis(EAxis::X);
		const FVector Y = Frame.GetUnitAxis(EAxis::Y);
		const FVector Z = Frame.GetUnitAxis(EAxis::Z);
		TestTrue(TEXT("+X is the outward normal"), X.Equals(Normal));
		TestTrue(TEXT("Right-handed orthonormal axes"), FVector::CrossProduct(X, Y).Equals(Z));
		TestTrue(TEXT("Unit contact scale"), Frame.GetScale3D().Equals(FVector::OneVector));
		if (FMath::Abs(Normal.Z) < .999)
			TestTrue(TEXT("+Z is world up projected onto the tangent plane"), Z.Equals(FVector::VectorPlaneProject(FVector::UpVector, Normal).GetSafeNormal()));
		const FRotator LocalRotation(27., 41., -13.);
		const FVector Scale(2., 3., 4.);
		Frame.SetScale3D(FVector(4., 2., 3.));
		const FTransform Cue = GridImpactContact::Compose(Frame, FVector(5., 2., -3.), LocalRotation, Scale);
		TestTrue(TEXT("Offsets are physical centimetres without parent scale"), Cue.GetLocation().Equals(Point + 5. * X + 2. * Y - 3. * Z));
		TestTrue(TEXT("Niagara has independent scale"), Cue.GetScale3D().Equals(Scale));
		TestTrue(TEXT("Local rotation precedes the contact rotation"),
			Cue.GetRotation().GetForwardVector().Equals(Frame.TransformVectorNoScale(LocalRotation.Vector())));
	}
	FTransform Invalid;
	TestFalse(TEXT("Zero normal rejected"), GridImpactContact::MakeFrame(Point, FVector::ZeroVector, Invalid));
	FVector NonfinitePoint = Point;
	NonfinitePoint.X = std::numeric_limits<double>::infinity();
	TestFalse(TEXT("Nonfinite point rejected"), GridImpactContact::MakeFrame(NonfinitePoint, FVector::ForwardVector, Invalid));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridImpactContactSurfaceTest, "Grimrock.Combat.SpatialRef01.PosedSurface", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridImpactContactSurfaceTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Transient world"), World))
		return false;
	AActor* Owner = World->SpawnActor<AActor>();
	USkeletalMeshComponent* Mesh = NewObject<USkeletalMeshComponent>(Owner);
	Owner->SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->RegisterComponent();
	FTransform Frame;
	using GridImpactContact::ESurface;
	TestEqual(TEXT("No visual geometry"), GridImpactContact::ResolveMelee(*Mesh, FVector::ForwardVector * 200., Frame), ESurface::Unavailable);

	const TCHAR* MeshPaths[] = { TEXT("/Game/GrimrockPrototype/Monsters/RatGiant/Meshes/SK_RatGiant.SK_RatGiant"),
		TEXT("/Game/GrimrockPrototype/Monsters/GoblinThrower/Meshes/SK_GoblinThrower.SK_GoblinThrower") };
	for (const TCHAR* Path : MeshPaths)
	{
		USkeletalMesh* Asset = LoadObject<USkeletalMesh>(nullptr, Path);
		if (!TestNotNull(TEXT("Production mesh"), Asset))
			continue;
		Mesh->SetSkeletalMesh(Asset);
		Mesh->SetWorldTransform(FTransform(FRotator(7., 37., -4.), FVector(217., 411., 27.), FVector(1.2, .9, 1.1)));
		Mesh->RefreshBoneTransforms();
		Mesh->UpdateBounds();
		const FVector Origin = Mesh->Bounds.Origin;
		const FVector Directions[] = { FVector::ForwardVector, FVector::RightVector, FVector::BackwardVector, FVector::LeftVector };
		for (const FVector& Direction : Directions)
		{
			const FVector Source = Origin + Direction * 400. + FVector(0., 0., 23.);
			const ESurface Quality = GridImpactContact::ResolveMelee(*Mesh, Source, Frame);
			if (!TestTrue(TEXT("Posed target resolved with collision disabled"), Quality != ESurface::Unavailable))
				continue;
			TestTrue(TEXT("Contact is on the source side"), FVector::DotProduct(Frame.GetLocation() - Origin, Direction) > 0.);
			TestFalse(TEXT("Contact is distinct from the component pivot"), Frame.GetLocation().Equals(Mesh->GetComponentLocation()));
			const FTransform Cue = GridImpactContact::Compose(Frame, FVector(5., 0., 0.), FRotator::ZeroRotator, FVector::OneVector);
			TestTrue(TEXT("Cue moves toward the viewer"), FVector::DistSquared(Source, Cue.GetLocation()) < FVector::DistSquared(Source, Frame.GetLocation()));
		}
	}
	Mesh->SetPhysicsAsset(NewObject<UPhysicsAsset>(Mesh), true);
	const FVector Origin = Mesh->Bounds.Origin;
	TestEqual(TEXT("Visual bounds fallback without usable Physics Asset"), GridImpactContact::ResolveMelee(*Mesh, Origin + FVector::RightVector * 400., Frame),
		ESurface::VisualBounds);
	TestTrue(TEXT("Fallback uses the near visual face"), Frame.GetLocation().Equals(Origin + FVector::RightVector * Mesh->Bounds.BoxExtent.Y));
	TestEqual(TEXT("No direction at visual centre"), GridImpactContact::ResolveMelee(*Mesh, Origin, Frame), ESurface::Unavailable);
	World->DestroyWorld(false);
	return !HasAnyErrors();
}

#endif
