#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureCube.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"
#include "NiagaraComponent.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "Runtime/GridItemActor.h"
#include "Runtime/GridItemVisualEffectsComponent.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "Runtime/Inspection/GridItemRuntimePreview.h"
#include "UI/GridItemExaminationWidget.h"
#include "UI/GridInventoryWidget.h"
#include "Tests/GridCanonicalRegistryFixture.h"

namespace
{
	struct FInspectionTestWorld
	{
		UWorld* World = nullptr;

		explicit FInspectionTestWorld(EWorldType::Type Type = EWorldType::EditorPreview)
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(Type, false,
				FName(*FString::Printf(TEXT("Inspection_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits))),
				nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (World && GEngine)
			{
				GEngine->CreateNewWorldContext(Type).SetCurrentWorld(World);
			}
		}

		~FInspectionTestWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
				if (GEngine)
				{
					GEngine->DestroyWorldContext(World);
				}
			}
		}
	};

	FGridItemInstance MakePhysicalItem(FName ItemId, int32 Level)
	{
		FGridItemInstance Item;
		Item.ItemDefinitionId = ItemId;
		Item.ItemLevel = Level;
		Item.RuntimeObjectId = FGuid::NewGuid();
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemInspectionResolveTest, "Grimrock.Items.Inspection.Resolve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemInspectionResolveTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady))
	{
		return false;
	}
	TArray<FName> Ids;
	Fixture.Registry->GetItemIds(Ids);
	TestEqual(TEXT("All materialized definitions are enumerable"), Ids.Num(), 48);
	int32 Armaments = 0;
	int32 ArmamentLevels = 0;
	int32 NonArmaments = 0;
	for (FName Id : Ids)
	{
		FGridItemInspectionView View;
		if (!TestTrue(*FString::Printf(TEXT("Default selection resolves %s"), *Id.ToString()),
				FGridItemInspectionReadModel::ResolveDefault(Fixture.Registry.Get(), Id, View)))
		{
			continue;
		}
		TestFalse(TEXT("Catalogue selection is never a physical instance"), View.bPhysicalInstance);
		TestFalse(TEXT("Catalogue selection never exposes a remaining reserve"), View.bHasPhysicalReserve);
		if (View.HasLevel())
		{
			++Armaments;
			TestEqual(TEXT("ARM default is N1"), View.Item.ItemLevel, 1);
			for (int32 N = 1; N <= 20; ++N)
			{
				FGridResolvedItem Canonical;
				if (TestTrue(TEXT("Exact level resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, N, View)) &&
					TestTrue(TEXT("Canonical lookup agrees"), Fixture.Resolve(Id, N, Canonical)))
				{
					++ArmamentLevels;
					TestEqual(TEXT("Exact identity"), View.Item.ItemId, Id);
					TestEqual(TEXT("Exact level"), View.Item.ItemLevel, N);
					TestTrue(TEXT("Mesh and finish remain canonical"), View.Item.WorldMesh == Canonical.WorldMesh &&
						View.Item.WeaponFinish.FinishId == Canonical.WeaponFinish.FinishId);
				}
			}
			TestFalse(TEXT("ARM N0 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 0, View));
			TestFalse(TEXT("ARM N21 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 21, View));
		}
		else
		{
			++NonArmaments;
			TestEqual(TEXT("Non-ARM remains N0"), View.Item.ItemLevel, 0);
			TestFalse(TEXT("Non-ARM N1 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 1, View));
		}
		TestFalse(TEXT("Invalid selection does not keep a previous image"), View.HasMeshReference());
	}
	TestEqual(TEXT("Twenty-two materialized ARM"), Armaments, 22);
	TestEqual(TEXT("440 exact ARM resolutions"), ArmamentLevels, 440);
	TestEqual(TEXT("26 non-ARM definitions"), NonArmaments, 26);

	FGridItemInspectionView Unknown;
	TestFalse(TEXT("Unknown identity is refused"), FGridItemInspectionReadModel::ResolveDefault(Fixture.Registry.Get(), TEXT("Inspection_Unknown"), Unknown));
	TestTrue(TEXT("Unknown identity is diagnosed"), Unknown.Item.Error == EGridItemResolveError::UnknownItemId);
	TestFalse(TEXT("Unconfigured registry is refused"), FGridItemInspectionReadModel::ResolveDefault(nullptr, TEXT("Stone"), Unknown));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemInspectionCapabilitiesTest, "Grimrock.Items.Inspection.Capabilities",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemInspectionCapabilitiesTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady))
	{
		return false;
	}
	FGridItemInspectionView View;
	if (TestTrue(TEXT("Sword resolves"), FGridItemInspectionReadModel::ResolveDefault(Fixture.Registry.Get(), TEXT("Weapon_StraightSword_01"), View)))
	{
		TestTrue(TEXT("Sword shows level, equipment and attack data"), View.HasLevel() && View.HasEquipment() && View.HasAttackStats() && View.HasActionBindings());
	}
	FGridItemInstance Shield = MakePhysicalItem(TEXT("Weapon_RoundShield_01"), 1);
	Shield.AbsorbedEquipmentPhysicalArmor = 3;
	const FGuid OriginalGuid = Shield.RuntimeObjectId;
	if (TestTrue(TEXT("Shield resolves at its physical level"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Shield, View)))
	{
		TestTrue(TEXT("Shield is passive, with no fake attack"), View.HasLevel() && View.HasProtection() && !View.HasAttackStats());
		TestTrue(TEXT("Remaining reserve belongs to this instance"), View.bHasPhysicalReserve);
		TestEqual(TEXT("Spent reserve retained"), View.PhysicalReserve.SpentPhysicalArmor, 3);
		TestEqual(TEXT("Remaining reserve matches the actual nominal maximum"), View.PhysicalReserve.RemainingPhysicalArmor,
			FMath::Max(0, View.GetNominalPhysicalArmor() - 3));
	}
	TestEqual(TEXT("Physical GUID unchanged"), Shield.RuntimeObjectId, OriginalGuid);
	TestEqual(TEXT("Physical level unchanged"), Shield.ItemLevel, 1);
	TestEqual(TEXT("Spent armor unchanged"), Shield.AbsorbedEquipmentPhysicalArmor, 3);
	TestEqual(TEXT("Quantity unchanged"), Shield.Quantity, 1);
	TestTrue(TEXT("Simulated shield resolves independently"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Shield.ItemDefinitionId, 20, View));
	TestFalse(TEXT("Simulation never shows actual remaining reserve"), View.bHasPhysicalReserve);

	if (TestTrue(TEXT("Stone resolves at N0"), FGridItemInspectionReadModel::ResolveDefault(Fixture.Registry.Get(), TEXT("Stone"), View)))
	{
		TestFalse(TEXT("Stone has no level control"), View.HasLevel());
		TestFalse(TEXT("Stone has no ARM attack data"), View.HasAttackStats());
	}
	// The existing instance-readable contract also applies to examination.
	FGridItemInstance Readable = MakePhysicalItem(TEXT("Stone"), 0);
	Readable.ReadTextOverride = FText::FromString(TEXT("Inspection test only"));
	if (TestTrue(TEXT("Instance with readable override resolves"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Readable, View)))
	{
		TestTrue(TEXT("Readable override is respected"), View.bCanRead);
	}
	Readable.RuntimeObjectId.Invalidate();
	TestFalse(TEXT("Invalid physical identity is rejected"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Readable, View));
	TestTrue(TEXT("Invalid physical instance is diagnosed"), View.bInvalidPhysicalInstance);
	TestFalse(TEXT("Failed read does not keep previous reading capability"), View.bCanRead);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemInspectionPresentationTest, "Grimrock.Items.Inspection.PresentationParity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemInspectionPresentationTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	FInspectionTestWorld Host;
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady) || !TestNotNull(TEXT("Isolated preview world"), Host.World))
	{
		return false;
	}
	AGridItemPreviewActor* First = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemPreviewActor* Second = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemActor* Runtime = NewObject<AGridItemActor>();
	if (!TestNotNull(TEXT("First preview"), First) || !TestNotNull(TEXT("Second preview"), Second) || !TestNotNull(TEXT("Runtime projection"), Runtime))
	{
		return false;
	}
	const FName Sword(TEXT("Weapon_StraightSword_01"));
	FGridItemInspectionView View;
	if (!TestTrue(TEXT("N17 inspection"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Sword, 17, View)) ||
		!TestTrue(TEXT("N17 preview ready"), First->ApplyPreview(View) == EGridItemPreviewResult::Ready) ||
		!TestTrue(TEXT("Same runtime N17"), Runtime->InitializeFromItemInstance(MakePhysicalItem(Sword, 17), Fixture.Registry.Get())))
	{
		return false;
	}
	TestEqual(TEXT("Preview uses the exact runtime mesh"), First->GetPreviewMesh()->GetStaticMesh(), Runtime->MeshComponent->GetStaticMesh());
	TestTrue(TEXT("Authored transform preserved"), First->GetPreviewMesh()->GetRelativeTransform().Equals(Runtime->MeshComponent->GetRelativeTransform()));
	TestTrue(TEXT("Preview class is transient"), First->GetClass()->HasAnyClassFlags(CLASS_Transient));
	TestFalse(TEXT("Preview cannot participate in collision"), First->GetActorEnableCollision());
	TestFalse(TEXT("Preview is not an interactable pickup"), First->GetClass()->ImplementsInterface(UGridInteractableInterface::StaticClass()));
	if (!TestTrue(TEXT("N5 inspection"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Sword, 5, View)) ||
		!TestTrue(TEXT("Second preview ready"), Second->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	auto* FirstMID = Cast<UMaterialInstanceDynamic>(First->GetPreviewMesh()->GetMaterial(0));
	auto* SecondMID = Cast<UMaterialInstanceDynamic>(Second->GetPreviewMesh()->GetMaterial(0));
	auto* RuntimeMID = Cast<UMaterialInstanceDynamic>(Runtime->MeshComponent->GetMaterial(0));
	if (!TestNotNull(TEXT("First MID"), FirstMID) || !TestNotNull(TEXT("Second MID"), SecondMID) || !TestNotNull(TEXT("Runtime MID"), RuntimeMID))
	{
		return false;
	}
	const FName Tint(TEXT("BaseColorTint"));
	const FLinearColor RuntimeTint = RuntimeMID->K2_GetVectorParameterValue(Tint);
	const FLinearColor SecondTint = SecondMID->K2_GetVectorParameterValue(Tint);
	TestEqual(TEXT("Preview finish matches runtime"), FirstMID->K2_GetVectorParameterValue(Tint), RuntimeTint);
	TestTrue(TEXT("All MID instances are independent"), FirstMID != SecondMID && FirstMID != RuntimeMID && SecondMID != RuntimeMID);
	FirstMID->SetVectorParameterValue(Tint, FLinearColor::Blue);
	TestEqual(TEXT("Editing preview leaves runtime unchanged"), RuntimeMID->K2_GetVectorParameterValue(Tint), RuntimeTint);
	TestEqual(TEXT("Editing preview leaves A/B neighbor unchanged"), SecondMID->K2_GetVectorParameterValue(Tint), SecondTint);
	if (TestTrue(TEXT("N1 inspection"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Sword, 1, View)) &&
		TestTrue(TEXT("N1 preview ready"), First->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		TestFalse(TEXT("N1 restores the base material"), First->GetPreviewMesh()->GetMaterial(0)->IsA<UMaterialInstanceDynamic>());
	}
	View.Item.WorldMesh.Reset();
	TestTrue(TEXT("Missing mesh gives explicit fallback"), First->ApplyPreview(View) == EGridItemPreviewResult::MissingMesh);
	TestNull(TEXT("Missing mesh clears the prior image"), First->GetPreviewMesh()->GetStaticMesh());
	TestTrue(TEXT("Invalid selection clears safely"), First->ApplyPreview(FGridItemInspectionView()) == EGridItemPreviewResult::InvalidSelection);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemInspectionLifecycleTest, "Grimrock.Items.Inspection.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemInspectionLifecycleTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	FInspectionTestWorld Host;
	FInspectionTestWorld Game(EWorldType::Game);
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady) || !TestNotNull(TEXT("Preview world"), Host.World) ||
		!TestNotNull(TEXT("Ordinary world"), Game.World))
	{
		return false;
	}
	AGridItemPreviewActor* Preview = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemPreviewActor* WrongHost = Game.World->SpawnActor<AGridItemPreviewActor>();
	if (!TestNotNull(TEXT("Preview"), Preview) || !TestNotNull(TEXT("Unintended host"), WrongHost))
	{
		return false;
	}
	FGridItemInspectionView View;
	if (!TestTrue(TEXT("N17 catalyst resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), TEXT("Weapon_FireWand_01"), 17, View)))
	{
		return false;
	}
	TestTrue(TEXT("Ordinary game world is refused"), WrongHost->ApplyPreview(View) == EGridItemPreviewResult::InvalidHost);
	TestNull(TEXT("No gameplay mesh created"), WrongHost->GetPreviewMesh()->GetStaticMesh());
	if (!TestTrue(TEXT("N17 preview ready"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	TestEqual(TEXT("N17 config carries the existing persistent effect"), Preview->GetPreviewEffects()->GetConfiguredEffectCount(), 1);
	TWeakObjectPtr<UNiagaraComponent> Previous(Preview->GetPreviewEffects()->GetEffectComponent(0));
	if (TestTrue(TEXT("N16 catalyst resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), TEXT("Weapon_FireWand_01"), 16, View)))
	{
		TestTrue(TEXT("N16 preview ready"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready);
		TestEqual(TEXT("N16 has no persistent effect"), Preview->GetPreviewEffects()->GetConfiguredEffectCount(), 0);
		TestTrue(TEXT("Former effect is no longer registered"), !Previous.IsValid() || !Previous->IsRegistered());
	}
	Preview->ClearPreview();
	Preview->ClearPreview();
	TestNull(TEXT("Repeated cleanup releases mesh"), Preview->GetPreviewMesh()->GetStaticMesh());
	TestEqual(TEXT("Repeated cleanup releases configured effects"), Preview->GetPreviewEffects()->GetConfiguredEffectCount(), 0);
	TestTrue(TEXT("Preview actor can be destroyed"), Preview->Destroy());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemInspectionOrnamentTest, "Grimrock.Items.Inspection.OrnamentPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemInspectionOrnamentTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	FInspectionTestWorld Host;
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady) || !TestNotNull(TEXT("Preview host"), Host.World))
	{
		return false;
	}
	AGridItemPreviewActor* A = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemPreviewActor* B = Host.World->SpawnActor<AGridItemPreviewActor>();
	if (!TestNotNull(TEXT("Preview A"), A) || !TestNotNull(TEXT("Preview B"), B))
	{
		return false;
	}
	FGridItemInspectionView View;
	if (!TestTrue(TEXT("Resolve ARM014"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), TEXT("Weapon_StraightSword_01"), 1, View)))
	{
		return false;
	}
	FGridWeaponVisual Profile;
	Profile.WorldMesh = View.Item.WorldMesh;
	Profile.OrnamentMesh = View.Item.WorldMesh; // fixture only; no production ornament authored
	TestFalse(TEXT("Existing default is disabled"), Profile.HasOrnamentAtLevel(20));
	Profile.OrnamentMinimumItemLevel = 5;
	TestFalse(TEXT("Below threshold"), Profile.HasOrnamentAtLevel(4));
	TestTrue(TEXT("Exact threshold"), Profile.HasOrnamentAtLevel(5));
	TestTrue(TEXT("N20"), Profile.HasOrnamentAtLevel(20));
	TestFalse(TEXT("N21"), Profile.HasOrnamentAtLevel(21));
	TestFalse(TEXT("N0"), Profile.HasOrnamentAtLevel(0));

	if (!TestTrue(TEXT("Baseline ready"), A->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	TestNull(TEXT("N1 has no enabled ornament"), A->GetPreviewOrnament()->GetStaticMesh());
	View.Item.OrnamentMesh = Profile.OrnamentMesh;
	View.Item.OrnamentTransform = FTransform(FRotator::ZeroRotator, FVector(200.0, 0.0, 0.0), FVector(0.5));
	if (!TestTrue(TEXT("Decorated fixture ready"), B->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	UStaticMeshComponent* Child = B->GetPreviewOrnament();
	TestTrue(TEXT("Child mesh loaded"), Child->GetStaticMesh() != nullptr);
	TestTrue(TEXT("Attached to base mesh"), Child->GetAttachParent() == B->GetPreviewMesh());
	TestTrue(TEXT("Authored local transform retained"), Child->GetRelativeTransform().Equals(View.Item.OrnamentTransform));
	TestTrue(TEXT("No collision"), Child->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	TestFalse(TEXT("No overlaps"), Child->GetGenerateOverlapEvents());
	TestFalse(TEXT("No physics"), Child->IsSimulatingPhysics());
	TestNull(TEXT("A remains undecorated"), A->GetPreviewOrnament()->GetStaticMesh());
	const FBoxSphereBounds Combined = B->GetPresentationBounds();
	TestTrue(TEXT("Combined bounds cover ornament"), Combined.GetBox().IsInsideOrOn(Child->Bounds.Origin));
	TestTrue(TEXT("Combined bounds cover base"), Combined.GetBox().IsInsideOrOn(B->GetPreviewMesh()->Bounds.Origin));
	View.Item.OrnamentMesh.Reset();
	TestTrue(TEXT("Return to base"), B->ApplyPreview(View) == EGridItemPreviewResult::Ready);
	TestNull(TEXT("Ornament cleared on selection change"), Child->GetStaticMesh());
	TestTrue(TEXT("Ornament transform reset"), Child->GetRelativeTransform().Equals(FTransform::Identity));
	B->ClearPreview();
	B->ClearPreview();
	TestNull(TEXT("Repeated cleanup releases child"), Child->GetStaticMesh());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemRuntimePreviewTest, "Grimrock.UI.Items.Inspection.RuntimePreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemRuntimePreviewTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	FInspectionTestWorld Host(EWorldType::Game);
	if (!TestTrue(TEXT("Production registry configured"), Fixture.bReady) ||
		!TestTrue(TEXT("Host world available"), Host.World != nullptr))
	{
		return false;
	}
	FGridItemRuntimePreview Preview;
	FGridItemRuntimePreview Other;
	FGridItemStudioSettings Custom;
	Custom.ExposureBias = 0.5f;
	Custom.BloomIntensity = 0.25f;
	Custom.bShowBackdrop = true;
	Custom.BackdropMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	Custom.BackdropMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
	TestFalse(TEXT("Null player world refused"), Preview.Open(nullptr));
	if (!TestTrue(TEXT("Private runtime preview opens"), Preview.Open(Host.World)) ||
		!TestTrue(TEXT("Second private preview opens"), Other.Open(Host.World, Custom)))
	{
		return false;
	}
	TestTrue(TEXT("Runtime world type is GamePreview"), Preview.GetPreviewWorld()->WorldType == EWorldType::GamePreview);
	TestTrue(TEXT("World isolated from player"), Preview.GetPreviewWorld() != Host.World);
	TestTrue(TEXT("Sessions have distinct worlds"), Preview.GetPreviewWorld() != Other.GetPreviewWorld());
	TestTrue(TEXT("Preview actor belongs to private world"), Preview.GetPreviewActor()->GetWorld() == Preview.GetPreviewWorld());
	TestTrue(TEXT("Runtime studio environment asset available"), Preview.GetPreviewActor()->GetStudioCubemap() != nullptr);
	const USceneCaptureComponent2D* Capture = Preview.GetCaptureForTest();
	if (!TestTrue(TEXT("Capture exists"), Capture != nullptr)) return false;
	const FPostProcessSettings& Studio = Capture->PostProcessSettings;
	TestNull(TEXT("Default backdrop remains disabled"), Preview.GetBackdropForTest());
	const UStaticMeshComponent* CustomBackdrop = Other.GetBackdropForTest();
	if (TestNotNull(TEXT("Configured opaque backdrop is actual geometry"), CustomBackdrop))
	{
		TestTrue(TEXT("Backdrop belongs only to its studio"), CustomBackdrop->GetWorld() == Other.GetPreviewWorld());
		TestTrue(TEXT("Backdrop has no collision"), CustomBackdrop->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		TestTrue(TEXT("Backdrop has independent material instance"), Cast<UMaterialInstanceDynamic>(CustomBackdrop->GetMaterial(0)) != nullptr);
	}
	if (const USceneCaptureComponent2D* CustomCapture = Other.GetCaptureForTest())
	{
		TestEqual(TEXT("Configured exposure reaches isolated capture"), CustomCapture->PostProcessSettings.AutoExposureBias, 0.5f);
		TestEqual(TEXT("Configured bloom reaches isolated capture"), CustomCapture->PostProcessSettings.BloomIntensity, 0.25f);
	}
	TestEqual(TEXT("Default exposure unchanged in other studio"), Studio.AutoExposureBias, -0.75f);
	TestTrue(TEXT("Preview explicitly opts out of global Lumen GI"), Studio.bOverride_DynamicGlobalIlluminationMethod &&
		Studio.DynamicGlobalIlluminationMethod == EDynamicGlobalIlluminationMethod::None);
	TestTrue(TEXT("Preview explicitly opts out of global Lumen reflections"),
		Studio.bOverride_ReflectionMethod && Studio.ReflectionMethod == EReflectionMethod::None);
	TestFalse(TEXT("No engine-driven continuous capture"), Capture->bCaptureEveryFrame);
	TestTrue(TEXT("Temporal history for real-time antialiasing"), Capture->bAlwaysPersistRenderingState);
	TestFalse(TEXT("Engine host will not tick the studio a second time"), Preview.GetPreviewWorld()->ShouldTick());
	TestTrue(TEXT("Manual exposure without physical camera"),
		Studio.bOverride_AutoExposureMethod && Studio.AutoExposureMethod == AEM_Manual && Studio.bOverride_AutoExposureApplyPhysicalCameraExposure &&
			!Studio.AutoExposureApplyPhysicalCameraExposure);
	TestTrue(TEXT("Near plane matches detail zoom"),
		Capture->bOverride_CustomNearClippingPlane && FMath::IsNearlyEqual(Capture->CustomNearClippingPlane, float(FGridItemInspectionOrbit::NearClipCm)));
	TestTrue(TEXT("Linear tone-curve output for sRGB target"), Capture->CaptureSource == SCS_FinalToneCurveHDR);
	TestTrue(TEXT("Neutral local exposure"), Studio.bOverride_LocalExposureHighlightContrastScale &&
		Studio.bOverride_LocalExposureShadowContrastScale &&
		FMath::IsNearlyEqual(Studio.LocalExposureHighlightContrastScale, 1.0f) &&
		FMath::IsNearlyEqual(Studio.LocalExposureShadowContrastScale, 1.0f));

	FGridItemInspectionView View;
	const FGridItemInstance Sword = MakePhysicalItem(TEXT("Weapon_StraightSword_01"), 5);
	if (!TestTrue(TEXT("Resolve real N5 item"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Sword, View)) ||
		!TestTrue(TEXT("Preview ready"), Preview.Present(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	TestTrue(TEXT("Canonical mesh presented"), Preview.GetPreviewActor()->GetPreviewMesh()->GetStaticMesh() == View.Item.WorldMesh.Get());
	TestFalse(TEXT("Preview not interactive"), Preview.GetPreviewActor()->GetActorEnableCollision());
	TestTrue(TEXT("Orbit initialized"), Preview.GetOrbit().bReady);
	const FQuat InitialRotation = Preview.GetOrbit().Orientation;
	Preview.Drag(FVector2D(100.0, 20.0));
	TestFalse(TEXT("Orbit rotates"), Preview.GetOrbit().Orientation.Equals(InitialRotation));
	const double InitialDistance = Preview.GetOrbit().RequestedDistance;
	Preview.Zoom(1.0);
	TestTrue(TEXT("Zoom reduces requested distance"), Preview.GetOrbit().RequestedDistance < InitialDistance);
	Preview.Pan(FVector2D(10.0, 20.0), 512.0);
	TestFalse(TEXT("Pan changes offset"), Preview.GetOrbit().PanOffset.IsNearlyZero());
	Preview.Frame();
	TestTrue(TEXT("Recenter clears pan"), Preview.GetOrbit().PanOffset.IsNearlyZero());
	TestFalse(TEXT("Other session unaffected"), Other.GetOrbit().bReady);
	TestTrue(TEXT("No capture requested in NullRHI test"), Preview.GetRenderTarget() == nullptr);

	View.Item.WorldMesh.Reset();
	TestTrue(TEXT("Missing mesh diagnosed"), Preview.Present(View) == EGridItemPreviewResult::MissingMesh);
	TestFalse(TEXT("Missing mesh clears navigation"), Preview.GetOrbit().bReady);
	TestTrue(TEXT("Missing mesh cannot expose previous capture"), Preview.GetRenderTarget() == nullptr);
	TestNull(TEXT("Missing mesh clears actor"), Preview.GetPreviewActor()->GetPreviewMesh()->GetStaticMesh());
	Preview.Close();
	Preview.Close();
	TestFalse(TEXT("Close is idempotent"), Preview.IsOpen());
	TestTrue(TEXT("World released"), Preview.GetPreviewWorld() == nullptr);
	TestTrue(TEXT("Second session still open"), Other.IsOpen());
	TestTrue(TEXT("Can reopen"), Preview.Open(Host.World));
	Preview.Close();
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemExaminationDataTest, "Grimrock.UI.Items.Inspection.PlayerData",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemExaminationDataTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry configured"), Fixture.bReady))
	{
		return false;
	}
	FGridItemExaminationData Data;
	const FGridItemInstance Sword = MakePhysicalItem(TEXT("Weapon_StraightSword_01"), 5);
	if (!TestTrue(TEXT("Physical sword resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), Sword, Data)))
	{
		return false;
	}
	TestEqual(TEXT("Real level retained"), Data.View.Item.ItemLevel, 5);
	TestTrue(TEXT("Sword has a resolved authored action"), !Data.Actions.IsEmpty());
	TestTrue(TEXT("Attack facts available"), Data.Facts.ContainsByPredicate([](const FGridWeaponTooltipFact& Fact)
	{
		return Fact.StatId == TEXT("WeaponDice");
	}));
	FGridItemInstance Shield = MakePhysicalItem(TEXT("Weapon_RoundShield_01"), 1);
	Shield.AbsorbedEquipmentPhysicalArmor = 3;
	if (TestTrue(TEXT("Physical shield resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), Shield, Data)))
	{
		TestTrue(TEXT("No fictional attack"), !Data.Facts.ContainsByPredicate([](const FGridWeaponTooltipFact& Fact)
		{
			return Fact.StatId == TEXT("WeaponDice");
		}));
		TestTrue(TEXT("Remaining reserve shown"), Data.Facts.ContainsByPredicate([](const FGridWeaponTooltipFact& Fact)
		{
			return Fact.StatId == TEXT("WeaponPhysicalArmorRemaining") && Fact.ValueText.ToString() == TEXT("2/5");
		}));
	}
	TestEqual(TEXT("Shield reserve not mutated"), Shield.AbsorbedEquipmentPhysicalArmor, 3);
	TestTrue(TEXT("Stone resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), MakePhysicalItem(TEXT("Stone"), 0), Data));
	TestFalse(TEXT("Non-arm has no level badge"), Data.View.HasLevel());
	TestTrue(TEXT("Stone has no stale combat facts"), Data.Facts.IsEmpty());
	TestFalse(TEXT("Invalid physical instance refused"), FGridItemExaminationData::Build(Fixture.Registry.Get(), FGridItemInstance(), Data));
	TestFalse(TEXT("Invalid read clears prior view"), Data.View.IsValid());
	TestTrue(TEXT("Invalid read clears facts"), Data.Facts.IsEmpty());
	TestTrue(TEXT("Invalid read clears actions"), Data.Actions.IsEmpty());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemExaminationRouteTest, "Grimrock.UI.Items.Inspection.RouteIdentity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemExaminationRouteTest::RunTest(const FString&)
{
	TestNull(TEXT("Legacy examination Blueprint event removed"), UGridInventoryWidget::StaticClass()->FindFunctionByName(TEXT("PresentItemExamination")));
	TestNotNull(TEXT("Independent reading event remains"), UGridInventoryWidget::StaticClass()->FindFunctionByName(TEXT("PresentItemReading")));
	FGridItemInstance Original = MakePhysicalItem(TEXT("Weapon_StraightSword_01"), 5);
	Original.OwnerGuid = FGuid::NewGuid();
	Original.OwnerCharacterIndex = 0;
	FGridItemInstance Live = Original;
	TestTrue(TEXT("Exact physical source accepted"), UGridInventoryWidget::IsSameExaminationSource(Original, Live));
	Live.RuntimeObjectId = FGuid::NewGuid();
	TestFalse(TEXT("Identical definition in replacement slot refused"), UGridInventoryWidget::IsSameExaminationSource(Original, Live));
	Live = Original;
	Live.OwnerGuid = FGuid::NewGuid();
	TestFalse(TEXT("Changed owner refused"), UGridInventoryWidget::IsSameExaminationSource(Original, Live));
	Live = Original;
	Live.ItemLevel = 6;
	TestFalse(TEXT("Changed physical level refused"), UGridInventoryWidget::IsSameExaminationSource(Original, Live));
	TestFalse(TEXT("Empty slot refused"), UGridInventoryWidget::IsSameExaminationSource(Original, FGridItemInstance()));
	return !HasAnyErrors();
}
/** Explicit real-RHI gate, separate from the normal headless Grimrock suite.
 * Uses the same production mesh, lights, camera and render target as the WBP.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemStudioLightingGPUTest, "Game.UI.Items.Inspection.StudioLightingGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridItemStudioLightingGPUTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	const auto Host = MakeShared<FInspectionTestWorld>(EWorldType::Game);
	const auto Preview = MakeShared<FGridItemRuntimePreview>();
	FGridItemInspectionView View;
	if (!TestTrue(TEXT("Registry and host"), Fixture.bReady && Host->World != nullptr) || !TestTrue(TEXT("Open actual studio"), Preview->Open(Host->World)) ||
		!TestTrue(TEXT("Resolve user's long sword"),
			FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), MakePhysicalItem(TEXT("Weapon_LongSword_01"), 1), View)) ||
		!TestTrue(TEXT("Present production sword"), Preview->Present(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}

	const auto CheckImage = [this, Preview](const TCHAR* Label)
	{
		UTextureRenderTarget2D* Target = Preview->GetRenderTarget();
		if (!TestTrue(TEXT("sRGB render target"), Target && Target->RenderTargetFormat == RTF_RGBA8_SRGB && !Target->bForceLinearGamma))
		{
			return;
		}
		TestEqual(TEXT("Native square capture width"), Target->SizeX, FGridItemRuntimePreview::CaptureResolution);
		TestEqual(TEXT("Native square capture height"), Target->SizeY, FGridItemRuntimePreview::CaptureResolution);
		FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
		TArray<FColor> Pixels;
		if (!TestTrue(TEXT("GPU readback"), Resource && Resource->ReadPixels(Pixels) && Pixels.Num() == Target->SizeX * Target->SizeY))
		{
			return;
		}

		int32 NonBlack = 0;
		int32 Bright = 0;
		int32 Peak = 0;
		int32 MinAlpha = 255;
		for (const FColor& Pixel : Pixels)
		{
			const int32 Value = FMath::Max3(int32(Pixel.R), int32(Pixel.G), int32(Pixel.B));
			NonBlack += Value > 4 ? 1 : 0;
			Bright += Value >= 64 ? 1 : 0;
			Peak = FMath::Max(Peak, Value);
			MinAlpha = FMath::Min(MinAlpha, int32(Pixel.A));
		}
		AddInfo(FString::Printf(TEXT("%s: nonblack=%d bright=%d peak=%d"), Label, NonBlack, Bright, Peak));
		TestTrue(TEXT("Visible geometry, not a black image"), NonBlack >= 4000);
		TestTrue(TEXT("Significant lit surface, not a few isolated glints"), Bright >= FMath::Max(1200, NonBlack / 5));
		TestTrue(TEXT("Usable highlights"), Peak >= 100);
		TestEqual(TEXT("Opaque capture for UMG"), MinAlpha, 255);
		TestTrue(TEXT("Black corners"),
			Pixels[0] == FColor::Black && Pixels[Target->SizeX - 1] == FColor::Black && Pixels[Pixels.Num() - Target->SizeX] == FColor::Black &&
				Pixels.Last() == FColor::Black);
	};

	const auto HasAllTextureMips = [](UStaticMeshComponent* Component)
	{
		if (!Component) return false;
		TArray<UTexture*> Textures;
		Component->GetUsedTextures(Textures, EMaterialQualityLevel::Num);
		int32 TextureCount = 0;
		for (const UTexture* Texture : Textures)
		{
			const UTexture2D* Texture2D = Cast<UTexture2D>(Texture);
			if (!Texture2D) continue;
			++TextureCount;
			if (Texture2D->GetNumMips() <= 0 || Texture2D->GetNumResidentMips() < Texture2D->GetNumMips())
			{
				return false;
			}
		}
		return TextureCount > 0;
	};
	const auto CheckResidentMips = [this](const TCHAR* Label, UStaticMeshComponent* Component)
	{
		TArray<UTexture*> Textures;
		Component->GetUsedTextures(Textures, EMaterialQualityLevel::Num);
		int32 TextureCount = 0;
		for (const UTexture* Texture : Textures)
		{
			const UTexture2D* Texture2D = Cast<UTexture2D>(Texture);
			if (!Texture2D) continue;
			++TextureCount;
			AddInfo(FString::Printf(TEXT("%s %s mips=%d/%d"), Label, *Texture2D->GetName(),
				Texture2D->GetNumResidentMips(), Texture2D->GetNumMips()));
			TestTrue(FString::Printf(TEXT("%s texture has all cooked mips resident: %s"), Label, *Texture2D->GetName()),
				Texture2D->GetNumMips() > 0 && Texture2D->GetNumResidentMips() >= Texture2D->GetNumMips());
		}
		TestTrue(FString::Printf(TEXT("%s exposes 2D texture maps"), Label), TextureCount > 0);
	};

	const double Deadline = FPlatformTime::Seconds() + 90.0;
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Host, Preview, CheckImage, HasAllTextureMips, CheckResidentMips, Deadline, Pose = 0, IdleFrames = 0]() mutable
		{
			const double PreviousTime = Preview->GetPreviewWorld()->GetTimeSeconds();
			const bool bDetail = Pose == 5;
			const FIntPoint Size = bDetail ? FIntPoint(FGridItemRuntimePreview::CaptureResolution, 1200) :
				FIntPoint(FGridItemRuntimePreview::CaptureResolution);
			const EGridItemCaptureResult Result = Preview->RenderFrame(1.0f / 60.0f, Size);
			if (Result == EGridItemCaptureResult::WaitingForAssets && FPlatformTime::Seconds() < Deadline)
			{
				if (Pose == 0)
				{
					TestNull(TEXT("Pending geometry has no displayable target"), Preview->GetRenderTarget());
				}
				return false;
			}
			if (!TestTrue(TEXT("Studio ready after async asset preparation"), Result == EGridItemCaptureResult::Ready))
			{
				return true;
			}
			if (Pose == 0)
			{
				UStaticMeshComponent* Mesh = Preview->GetPreviewActor()->GetPreviewMesh();
				UStaticMeshComponent* Ornament = Preview->GetPreviewActor()->GetPreviewOrnament();
				if (!HasAllTextureMips(Mesh) || (Ornament->GetStaticMesh() && !HasAllTextureMips(Ornament)))
				{
					if (FPlatformTime::Seconds() >= Deadline)
					{
						AddError(TEXT("Sword texture mips did not become fully resident within 90 seconds"));
						return true;
					}
					return false;
				}
				// The production sword uses static surface materials. After mips
				// arrive and temporal history settles, idle frames must not tick.
				if (++IdleFrames <= 20)
				{
					if (FPlatformTime::Seconds() >= Deadline)
					{
						AddError(TEXT("Static studio did not complete its idle test within 90 seconds"));
						return true;
					}
					return false;
				}
				CheckResidentMips(TEXT("Sword"), Mesh);
				if (Ornament->GetStaticMesh()) CheckResidentMips(TEXT("Sword ornament"), Ornament);
				TestEqual(TEXT("Static sword stops ticking after settling"), Preview->GetPreviewWorld()->GetTimeSeconds(), PreviousTime);
			}
			const double Time = Preview->GetPreviewWorld()->GetTimeSeconds();
			if (Pose > 0) TestTrue(TEXT("Navigation resumes the studio tick"), Time > PreviousTime);
			Preview->RenderFrame(1.0f / 60.0f);
			TestEqual(TEXT("One preview tick per engine frame"), Preview->GetPreviewWorld()->GetTimeSeconds(), Time);
			if (bDetail)
			{
				UTextureRenderTarget2D* Detail = Preview->GetRenderTarget();
				TArray<FColor> Pixels;
				TestTrue(TEXT("Extreme zoom enters the optical range"), Preview->GetOrbit().ViewFov() <= 3.0);
				if (TestTrue(TEXT("Rectangular detail still captures"),
						Detail && Detail->SizeX == Size.X && Detail->SizeY == Size.Y &&
							Detail->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) && Pixels.Num() == Size.X * Size.Y))
				{
					TestTrue(TEXT("Near clip preserves the centre of the blade"),
						Pixels[Size.X * (Size.Y / 2) + Size.X / 2] != FColor::Black);
				}
				Preview->Close();
				TestNull(TEXT("Closed preview releases its render target"), Preview->GetRenderTarget());
				TestTrue(TEXT("Closed preview does not tick or capture"), Preview->RenderFrame(1.0f / 60.0f) == EGridItemCaptureResult::Unavailable);
				return true;
			}
			const TCHAR* Poses[] = { TEXT("Initial"), TEXT("Rotated"), TEXT("Zoom"), TEXT("Opposite"), TEXT("Panned") };
			CheckImage(Poses[Pose]);
			switch (++Pose)
			{
				case 1:
					Preview->Drag(FVector2D(230.0, 0.0));
					break;
				case 2:
					Preview->Frame(FRotator(-10, 75, 0));
					Preview->Zoom(2.0);
					break;
				case 3:
					Preview->Drag(FVector2D(515.0, 0.0));
					break;
				case 4:
					Preview->Pan(FVector2D(100.0, 35.0), 1024.0);
					break;
				default:
					Preview->Frame(FRotator(0.0, 90.0, 0.0));
					Preview->Zoom(20.0);
					Preview->Zoom(20.0);
					// Thin meshes can require a third clamped input to reach optical zoom.
					Preview->Zoom(20.0);
					break;
			}
			return false;
		}));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemStudioEffectsGPUTest, "Game.UI.Items.Inspection.StudioEffectsGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridItemStudioEffectsGPUTest::RunTest(const FString&)
{
	const auto Fixture = MakeShared<FGridCanonicalRegistryFixture>();
	const auto Host = MakeShared<FInspectionTestWorld>(EWorldType::Game);
	const auto Preview = MakeShared<FGridItemRuntimePreview>();
	if (!TestTrue(TEXT("Production registry and studio"), Fixture->bReady && Preview->Open(Host->World)))
	{
		return false;
	}

	const double Deadline = FPlatformTime::Seconds() + 90.0;
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Fixture, Host, Preview, Deadline, Index = 0, SampleAge = 0.0f, SampleHash = TOptional<uint32>()]() mutable
		{
			if (FPlatformTime::Seconds() >= Deadline)
			{
				AddError(TEXT("The authored effect or its full texture mip chain did not become ready"));
				return true;
			}
			if (!Preview->GetOrbit().bReady)
			{
				FGridItemInstance Item = MakePhysicalItem(Index == 0 ? TEXT("Item_Torch") : TEXT("Item_Potion_Healing_01"), 0);
				Item.bLightsEnabled = Index == 0;
				FGridItemInspectionView View;
				if (!TestTrue(TEXT("Present a canonical animated item"),
						FGridItemInspectionReadModel::ResolvePhysical(Fixture->Registry.Get(), Item, View) &&
							Preview->Present(View) == EGridItemPreviewResult::Ready))
				{
					return true;
				}
			}
			if (Preview->RenderFrame(1.0f / 60.0f, FIntPoint(1024)) != EGridItemCaptureResult::Ready)
			{
				return false;
			}
			UStaticMeshComponent* PreviewMesh = Preview->GetPreviewActor()->GetPreviewMesh();
			TArray<UTexture*> ItemTextures;
			PreviewMesh->GetUsedTextures(ItemTextures, EMaterialQualityLevel::Num);
			int32 Texture2DCount = 0;
			bool bAllMipsResident = true;
			for (const UTexture* Texture : ItemTextures)
			{
				if (const UTexture2D* Texture2D = Cast<UTexture2D>(Texture))
				{
					++Texture2DCount;
					bAllMipsResident &= Texture2D->GetNumMips() > 0 &&
						Texture2D->GetNumResidentMips() >= Texture2D->GetNumMips();
				}
			}
			if (Texture2DCount == 0 || !bAllMipsResident) return false;
			const UNiagaraComponent* Effect = Preview->GetPreviewActor()->GetPreviewEffects()->GetEffectComponent(0);
			if (!TestNotNull(TEXT("Authored Niagara component"), Effect))
			{
				return true;
			}
			const auto Controller = Effect->GetSystemInstanceController();
			const FNiagaraSystemInstance* Instance = Controller ? Controller->GetSystemInstance_Unsafe() : nullptr;
			if (!Instance || !Effect->IsActive() || Instance->GetAge() < SampleAge + 0.5f)
			{
				return false;
			}
			UTextureRenderTarget2D* Target = Preview->GetRenderTarget();
			TArray<FColor> Pixels;
			if (!TestTrue(TEXT("Read animated GPU frame"), Target && Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) && !Pixels.IsEmpty()))
			{
				return true;
			}
			const uint32 Hash = FCrc::MemCrc32(Pixels.GetData(), Pixels.Num() * sizeof(FColor));
			if (!SampleHash.IsSet())
			{
				SampleHash = Hash;
				SampleAge = Instance->GetAge();
				return false;
			}
			TestTrue(TEXT("Successive images differ without orbit input"), Hash != SampleHash.GetValue());
			const TWeakObjectPtr<const UNiagaraComponent> Previous(Effect);
			Preview->Clear();
			TestTrue(TEXT("Removed effect is no longer registered"), !Previous.IsValid() || !Previous->IsRegistered());
			SampleAge = 0.0f;
			SampleHash.Reset();
			return ++Index == 2;
		}));
	return true;
}

#endif
