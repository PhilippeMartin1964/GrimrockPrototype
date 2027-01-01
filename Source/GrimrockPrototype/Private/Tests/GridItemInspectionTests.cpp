#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include <limits>
#include "Runtime/Inspection/GridItemMeshPresentation.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "Runtime/GridItemActor.h"
#include "Runtime/GridEditorPreviewObjectActor.h"
#include "Runtime/GridEditorPreviewComponent.h"
#include "Runtime/GridLevelRuntimeActor.h"
#include "Core/GridLevelAsset.h"
#include "EngineUtils.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraEmitterInstance.h"
#include "Runtime/GridReadableContentAsset.h"
#include "../Runtime/Combat/GridEquippedAttackReadModel.h"
#include "Runtime/GridItemVisualEffectsComponent.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "UI/GridItemExaminationWidget.h"
#include "UI/GridItemExaminationActionWidget.h"
#include "UI/UILocalizationText.h"
#include "RPG/StatusEffects/GridStatusEffectDefinitionAsset.h"
#include "RPG/StatusEffects/GridStatusEffectPersistence.h"
#include "UI/GridItemExaminationStatWidget.h"
#include "UI/GridItemTooltipWeaponLineWidget.h"
#include "../UI/GridStatIconLookup.h"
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
	// Approved unfinished art only; a broken non-null reference is never exempt.
	const TSet<FName> DeferredArt = {
		TEXT("EmptyVial"), TEXT("GoblinKnife"), TEXT("Item_Antidote"), TEXT("Item_Bomb_Fire"), TEXT("Item_Bomb_Toxic"),
		TEXT("Item_DefensiveElixir_Fire"), TEXT("Item_DefensiveElixir_Ice"), TEXT("Item_DefensiveElixir_Lightning"),
		TEXT("Item_DefensiveElixir_Poison"), TEXT("Item_Flask_Acid"), TEXT("Item_Flask_CorrosiveCloud"),
		TEXT("Item_Panacea"), TEXT("Item_RatMeat"), TEXT("Item_RatTooth")
	};
	int32 DeferredMeshes = 0;
	const auto VerifyExaminationMesh = [this, &DeferredArt, &DeferredMeshes](const FGridItemInspectionView& View)
	{
		const FString Label = FString::Printf(TEXT("%s N%d"), *View.Item.ItemId.ToString(), View.Item.ItemLevel);
		if (!View.HasLevel() && View.Item.ItemLevel == 0 && View.Item.WorldMesh.IsNull() && DeferredArt.Contains(View.Item.ItemId))
		{
			++DeferredMeshes;
			AddInfo(Label + TEXT(" examination art deferred"));
			return;
		}
		UStaticMesh* Mesh = View.Item.WorldMesh.LoadSynchronous();
		if (TestNotNull(*(Label + TEXT(" examination world mesh loads")), Mesh))
		{
			TestTrue(*(Label + TEXT(" examination mesh has bounds")), Mesh->GetBounds().SphereRadius > 0.0);
		}
		if (!View.Item.OrnamentMesh.IsNull())
		{
			TestNotNull(*(Label + TEXT(" examination ornament mesh loads")), View.Item.OrnamentMesh.LoadSynchronous());
		}
	};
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
			for (int32 N = 1; N <= 5; ++N)
			{
				FGridResolvedItem Canonical;
				if (TestTrue(TEXT("Exact level resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, N, View)) &&
					TestTrue(TEXT("Canonical lookup agrees"), Fixture.Resolve(Id, N, Canonical)))
				{
					++ArmamentLevels;
					TestEqual(TEXT("Exact identity"), View.Item.ItemId, Id);
					TestEqual(TEXT("Exact level"), View.Item.ItemLevel, N);
					TestTrue(TEXT("Mesh and finish remain canonical"), View.Item.WorldMesh == Canonical.WorldMesh &&
						View.Item.WeaponFinish == Canonical.WeaponFinish);
					VerifyExaminationMesh(View);
				}
			}
			TestFalse(TEXT("ARM N0 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 0, View));
			TestFalse(TEXT("ARM N6 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 6, View));
		}
		else
		{
			++NonArmaments;
			TestEqual(TEXT("Non-ARM remains N0"), View.Item.ItemLevel, 0);
			VerifyExaminationMesh(View);
			TestFalse(TEXT("Non-ARM N1 is refused"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Id, 1, View));
		}
		TestFalse(TEXT("Invalid selection does not keep a previous image"), View.HasMeshReference());
	}
	TestEqual(TEXT("Twenty-two materialized ARM"), Armaments, 22);
	TestEqual(TEXT("110 exact ARM resolutions"), ArmamentLevels, 110);
	TestEqual(TEXT("26 non-ARM definitions"), NonArmaments, 26);
	AddInfo(FString::Printf(TEXT("Approved missing examination meshes: %d"), DeferredMeshes));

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
	FGridArmorReserveView DirectReserve;
	if (TestTrue(TEXT("Direct reserve read succeeds"), Fixture.Registry->ResolveArmorReserveForInstance(Shield, DirectReserve)))
	{
		TestEqual(TEXT("Projected and direct physical maximum agree"), View.PhysicalReserve.NominalPhysicalArmor, DirectReserve.NominalPhysicalArmor);
		TestEqual(TEXT("Projected and direct physical remaining agree"), View.PhysicalReserve.RemainingPhysicalArmor, DirectReserve.RemainingPhysicalArmor);
		TestEqual(TEXT("Projected and direct magical maximum agree"), View.PhysicalReserve.NominalMagicalArmor, DirectReserve.NominalMagicalArmor);
		TestEqual(TEXT("Projected and direct magical remaining agree"), View.PhysicalReserve.RemainingMagicalArmor, DirectReserve.RemainingMagicalArmor);
	}
	FGridItemInstance InvalidReserve = Shield;
	InvalidReserve.AbsorbedEquipmentPhysicalArmor = -1;
	if (TestTrue(TEXT("Invalid reserve does not invalidate the item definition"),
		FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), InvalidReserve, View)))
	{
		TestFalse(TEXT("Invalid reserve is not presented"), View.bHasPhysicalReserve);
		TestEqual(TEXT("Failed reserve clears previous physical amount"), View.PhysicalReserve.RemainingPhysicalArmor, 0);
	}
	TestTrue(TEXT("Simulated shield resolves independently"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Shield.ItemDefinitionId, 5, View));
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
	Readable.ReadTextOverride = FText::GetEmpty();
	Readable.ReadableContentAsset = NewObject<UGridReadableContentAsset>();
	Readable.ReadableContentAsset->BodyText = FText::FromString(TEXT("Inspection readable asset fixture"));
	if (TestTrue(TEXT("Instance with readable asset resolves"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Readable, View)))
	{
		TestTrue(TEXT("Instance readable asset is respected"), View.bCanRead);
	}
	Readable.ReadableContentAsset->BodyText = FText::GetEmpty();
	if (TestTrue(TEXT("Instance with empty readable asset resolves"), FGridItemInspectionReadModel::ResolvePhysical(Fixture.Registry.Get(), Readable, View)))
	{
		TestEqual(TEXT("Empty instance text falls back to canonical reading capability"),
			View.bCanRead, View.Item.bReadable || !View.Item.ReadText.IsEmpty());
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
	FInspectionTestWorld Game(EWorldType::Game);
	if (!TestTrue(TEXT("Production registry is configured"), Fixture.bReady) ||
		!TestNotNull(TEXT("Isolated preview world"), Host.World) ||
		!TestNotNull(TEXT("Isolated game world"), Game.World))
	{
		return false;
	}
	AGridItemPreviewActor* First = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemPreviewActor* Second = Host.World->SpawnActor<AGridItemPreviewActor>();
	AGridItemActor* Runtime = Game.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("First preview"), First) || !TestNotNull(TEXT("Second preview"), Second) || !TestNotNull(TEXT("Runtime projection"), Runtime))
	{
		return false;
	}
	const FName Sword(TEXT("Weapon_StraightSword_01"));
	FGridItemInspectionView View;
	if (!TestTrue(TEXT("N5 inspection"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Sword, 5, View)) ||
		!TestTrue(TEXT("N5 preview ready"), First->ApplyPreview(View) == EGridItemPreviewResult::Ready) ||
		!TestTrue(TEXT("Same runtime N5"), Runtime->InitializeFromItemInstance(MakePhysicalItem(Sword, 5), Fixture.Registry.Get())))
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
	TestTrue(TEXT("All MID instances are independent"), FirstMID != SecondMID && FirstMID != RuntimeMID && SecondMID != RuntimeMID);
	if (!View.Item.WeaponFinish.ProgressionMaterial.IsNull())
	{
		const FName Delta(TEXT("Blade_RoughnessDelta"));
		const float RuntimeDelta = RuntimeMID->K2_GetScalarParameterValue(Delta);
		const float SecondDelta = SecondMID->K2_GetScalarParameterValue(Delta);
		TestEqual(TEXT("Preview finish matches runtime"), FirstMID->K2_GetScalarParameterValue(Delta), RuntimeDelta);
		TestEqual(TEXT("N5 preview uses resolved delta"), SecondDelta, View.Item.WeaponFinish.BladeRoughnessDelta);
		FirstMID->SetScalarParameterValue(Delta, .5f);
		TestEqual(TEXT("Editing preview leaves runtime unchanged"), RuntimeMID->K2_GetScalarParameterValue(Delta), RuntimeDelta);
		TestEqual(TEXT("Editing preview leaves A/B neighbor unchanged"), SecondMID->K2_GetScalarParameterValue(Delta), SecondDelta);
		const FName Engraving(TEXT("EngravingHighlight"));
		const float RuntimeHighlight = RuntimeMID->K2_GetScalarParameterValue(Engraving);
		const float SecondHighlight = SecondMID->K2_GetScalarParameterValue(Engraving);
		TestEqual(TEXT("Preview engraving matches runtime"), FirstMID->K2_GetScalarParameterValue(Engraving), RuntimeHighlight);
		TestEqual(TEXT("N5 preview uses resolved engraving"), SecondHighlight, View.Item.WeaponFinish.EngravingHighlight);
		FirstMID->SetScalarParameterValue(Engraving, 2.f);
		TestEqual(TEXT("Editing preview engraving leaves runtime unchanged"), RuntimeMID->K2_GetScalarParameterValue(Engraving), RuntimeHighlight);
		TestEqual(TEXT("Editing preview engraving leaves neighbor unchanged"), SecondMID->K2_GetScalarParameterValue(Engraving), SecondHighlight);
		const FName Gold(TEXT("EngravingGoldAmount"));
		const float RuntimeGold = RuntimeMID->K2_GetScalarParameterValue(Gold);
		const float SecondGold = SecondMID->K2_GetScalarParameterValue(Gold);
		TestEqual(TEXT("Preview gold matches runtime"), FirstMID->K2_GetScalarParameterValue(Gold), RuntimeGold);
		TestEqual(TEXT("N5 preview uses resolved gold"), SecondGold, View.Item.WeaponFinish.EngravingGoldAmount);
		FirstMID->SetScalarParameterValue(Gold, RuntimeGold == 0.f ? 1.f : 0.f);
		TestEqual(TEXT("Editing preview gold leaves runtime unchanged"), RuntimeMID->K2_GetScalarParameterValue(Gold), RuntimeGold);
		TestEqual(TEXT("Editing preview gold leaves neighbor unchanged"), SecondMID->K2_GetScalarParameterValue(Gold), SecondGold);
	}
	else
	{
		const FName Tint(TEXT("BaseColorTint"));
		const FLinearColor RuntimeTint = RuntimeMID->K2_GetVectorParameterValue(Tint);
		const FLinearColor SecondTint = SecondMID->K2_GetVectorParameterValue(Tint);
		TestEqual(TEXT("Preview finish matches runtime"), FirstMID->K2_GetVectorParameterValue(Tint), RuntimeTint);
		FirstMID->SetVectorParameterValue(Tint, FLinearColor::Blue);
		TestEqual(TEXT("Editing preview leaves runtime unchanged"), RuntimeMID->K2_GetVectorParameterValue(Tint), RuntimeTint);
		TestEqual(TEXT("Editing preview leaves A/B neighbor unchanged"), SecondMID->K2_GetVectorParameterValue(Tint), SecondTint);
	}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridFittingsProgressionTest, "Grimrock.Items.Inspection.FittingsProgression", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridFittingsProgressionTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Production;
	auto* Source = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestTrue(TEXT("Native registry available"), Production.bReady && Source && Source->WeaponVisualCatalogue))
	{
		return false;
	}
	TStrongObjectPtr<UGridItemSystemAsset> Root(DuplicateObject<UGridItemSystemAsset>(Source, GetTransientPackage()));
	Root->WeaponVisualCatalogue = DuplicateObject<UGridWeaponVisualCatalogueAsset>(Source->WeaponVisualCatalogue.Get(), Root.Get());
	auto* Catalogue = Root->WeaponVisualCatalogue.Get();
	auto* Profile = Catalogue->VisualProfiles.FindByPredicate(
		[](const FGridWeaponVisual& Entry)
		{
			return Entry.VisualId == FName(TEXT("VIS_StraightSword_01"));
		});
	if (!TestNotNull(TEXT("Transient ARM014 profile"), Profile))
	{
		return false;
	}
	const FGridWeaponVisual Original = *Profile;
	UStaticMesh* Mesh = Profile->WorldMesh.LoadSynchronous();
	UMaterialInterface* Material = Profile->ProgressionMaterial.LoadSynchronous();
	if (!TestNotNull(TEXT("Native mesh"), Mesh) || !TestNotNull(TEXT("Native progression material"), Material))
	{
		return false;
	}
	struct FChannel
	{
		FName Name;
		float FGridWeaponVisual::* Endpoint;
		float FGridWeaponFinish::* Value;
		float Target;
	};
	const FChannel Channels[] = { { TEXT("GuardFinish"), &FGridWeaponVisual::GuardFinishN5, &FGridWeaponFinish::GuardFinish, .8f },
		{ TEXT("GripFinish"), &FGridWeaponVisual::GripFinishN5, &FGridWeaponFinish::GripFinish, .6f },
		{ TEXT("PommelFinish"), &FGridWeaponVisual::PommelFinishN5, &FGridWeaponFinish::PommelFinish, 1.f } };
	FGridWeaponVisual Neutral = Original;
	Neutral.BladeRoughnessDeltaN5 = 0.f;
	Neutral.EngravingHighlightN5 = 1.f;
	Neutral.EngravingGoldAmountN5 = 0.f;
	for (const auto& Channel : Channels)
	{
		Neutral.*Channel.Endpoint = 0.f;
		Profile->*Channel.Endpoint = Channel.Target;
	}

	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Owned;
	Component->SetStaticMesh(Mesh);
	const int32 Slot = Component->GetMaterialIndex(Profile->ProgressionMaterialSlot);
	if (!TestTrue(TEXT("Native slot"), Slot >= 0))
	{
		return false;
	}
	for (const auto& Channel : Channels)
	{
		float Native = -1.f;
		TestTrue(TEXT("Native scalar supported"), Material->GetScalarParameterValue(FMaterialParameterInfo(Channel.Name), Native));
		TestEqual(TEXT("Material default neutral"), Native, 0.f);
		FGridWeaponVisual Unconfigured;
		Unconfigured.*Channel.Endpoint = 1.f;
		TestTrue(TEXT("Channel requires opt-in"), Unconfigured.HasLocalizedProgression());
		TestFalse(TEXT("No material or slot rejected"), Unconfigured.IsLocalizedProgressionValid());
		for (float Invalid : { -.01f, 1.01f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
		{
			FGridWeaponVisual Bad = Neutral;
			Bad.*Channel.Endpoint = Invalid;
			TestFalse(TEXT("Invalid strength rejected"), Bad.IsLocalizedProgressionValid());
		}
		FGridWeaponVisual Isolated = Neutral;
		Isolated.*Channel.Endpoint = 1.f;
		TestTrue(TEXT("Isolated maximum valid"), Isolated.IsLocalizedProgressionValid());
		for (int32 Level = 1; Level <= 5; ++Level)
		{
			const FGridWeaponFinish Finish = Catalogue->ResolveEffectiveFinish(Isolated, Level);
			const float Alpha = (Level - 1) / 4.f;
			TestEqual(TEXT("Independent linear resolution"), Finish.*Channel.Value, Alpha);
			if (Level > 1)
			{
				TestFalse(TEXT("Channel contributes to finish equality"), Finish == Catalogue->ResolveEffectiveFinish(Neutral, Level));
			}
			FGridItemMeshPresentation::SetMesh(Component, Mesh, Finish, Owned);
			if (Level == 1)
			{
				TestEqual(TEXT("Exact N1 material"), Component->GetMaterial(Slot), Mesh->GetMaterial(Slot));
				continue;
			}
			auto* MID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(Slot));
			if (!TestNotNull(TEXT("Isolated channel creates MID"), MID))
			{
				return false;
			}
			for (const auto& Other : Channels)
			{
				TestEqual(TEXT("No cross-channel state"), MID->K2_GetScalarParameterValue(Other.Name), Other.Name == Channel.Name ? Alpha : 0.f);
			}
			TestEqual(TEXT("Blade remains neutral"), MID->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), 0.f);
			TestEqual(TEXT("Engraving remains neutral"), MID->K2_GetScalarParameterValue(TEXT("EngravingHighlight")), 1.f);
			TestEqual(TEXT("Gold remains neutral"), MID->K2_GetScalarParameterValue(TEXT("EngravingGoldAmount")), 0.f);
		}
		FGridWeaponFinish Unsupported = Catalogue->ResolveEffectiveFinish(Isolated, 5);
		Unsupported.ProgressionMaterial = Mesh->GetMaterial(Slot);
		FGridItemMeshPresentation::SetMesh(Component, Mesh, Unsupported, Owned);
		TestEqual(TEXT("Missing active parameter keeps base material"), Component->GetMaterial(Slot), Mesh->GetMaterial(Slot));
		TestTrue(TEXT("No partial MID"), Owned.IsEmpty());
	}
	TestTrue(TEXT("Combined profile valid"), Profile->IsLocalizedProgressionValid());

	// The canonical reader receives a copy of the catalogue only; never mutate a native asset.
	TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>());
	TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Transient catalogue registered"), Registry->RegisterItemSystem(Root.Get(), Errors)))
	{
		for (const auto& Error : Errors)
		{
			AddError(Error);
		}
		return false;
	}
	FInspectionTestWorld Host;
	FInspectionTestWorld Game(EWorldType::Game);
	if (!TestNotNull(TEXT("Preview world"), Host.World) || !TestNotNull(TEXT("Game world"), Game.World))
	{
		return false;
	}
	auto* Preview = Host.World->SpawnActor<AGridItemPreviewActor>();
	auto* Runtime = Game.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("Preview actor"), Preview) || !TestNotNull(TEXT("Runtime actor"), Runtime))
	{
		return false;
	}
	const FName Sword(TEXT("Weapon_StraightSword_01"));
	for (int32 Level : { 2, 3, 4, 5, 1 })
	{
		FGridItemInspectionView View;
		if (!TestTrue(TEXT("Exact inspection resolved"), FGridItemInspectionReadModel::ResolveExact(Registry.Get(), Sword, Level, View)) ||
			!TestTrue(TEXT("Preview ready"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready) ||
			!TestTrue(TEXT("Runtime item initialized"), Runtime->InitializeFromItemInstance(MakePhysicalItem(Sword, Level), Registry.Get())))
		{
			return false;
		}
		if (Level == 1)
		{
			TestEqual(TEXT("Preview restores original N1"), Preview->GetPreviewMesh()->GetMaterial(Slot), Mesh->GetMaterial(Slot));
			TestEqual(TEXT("Runtime restores original N1"), Runtime->MeshComponent->GetMaterial(Slot), Mesh->GetMaterial(Slot));
			continue;
		}
		auto* PreviewMID = Cast<UMaterialInstanceDynamic>(Preview->GetPreviewMesh()->GetMaterial(Slot));
		auto* RuntimeMID = Cast<UMaterialInstanceDynamic>(Runtime->MeshComponent->GetMaterial(Slot));
		if (!TestNotNull(TEXT("Preview MID"), PreviewMID) || !TestNotNull(TEXT("Runtime MID"), RuntimeMID))
		{
			return false;
		}
		TestTrue(TEXT("Independent preview and runtime MIDs"), PreviewMID != RuntimeMID);
		for (const auto& Channel : Channels)
		{
			const float Expected = Channel.Target * ((Level - 1) / 4.f);
			TestEqual(TEXT("Canonical resolved strength"), View.Item.WeaponFinish.*Channel.Value, Expected);
			TestEqual(TEXT("Preview MID strength"), PreviewMID->K2_GetScalarParameterValue(Channel.Name), Expected);
			TestEqual(TEXT("Runtime MID strength"), RuntimeMID->K2_GetScalarParameterValue(Channel.Name), Expected);
			PreviewMID->SetScalarParameterValue(Channel.Name, 0.f);
			TestEqual(TEXT("Runtime isolated from preview"), RuntimeMID->K2_GetScalarParameterValue(Channel.Name), Expected);
		}
	}
	FGridWeaponFinish Combined = Catalogue->ResolveEffectiveFinish(*Profile, 5);
	Component->SetMaterial(Slot, Mesh->GetMaterial(Slot));
	FGridItemMeshPresentation::SetMesh(Component, Mesh, Combined, Owned);
	TestEqual(TEXT("External override protected"), Component->GetMaterial(Slot), Mesh->GetMaterial(Slot));
	TestTrue(TEXT("External override has no owned MID"), Owned.IsEmpty());

	TArray<FName> ItemIds;
	Production.Registry->GetItemIds(ItemIds);
	int32 OtherArmaments = 0;
	for (FName Id : ItemIds)
	{
		FGridResolvedItem Before;
		FGridResolvedItem After;
		if (Id != Sword && Production.Resolve(Id, 5, Before) && Before.bIsArmament)
		{
			++OtherArmaments;
			TestTrue(TEXT("Other armament unaffected"), Registry->ResolveItem(Id, 5, After) && Before.WeaponFinish == After.WeaponFinish);
		}
	}
	TestEqual(TEXT("Other armaments compared"), OtherArmaments, 21);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridLongSwordProgressionTest, "Grimrock.Items.Inspection.LongSwordProgression", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridLongSwordProgressionTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Canonical registry"), Fixture.bReady))
	{
		return false;
	}
	const FName Sword(TEXT("Weapon_LongSword_01"));
	FInspectionTestWorld Host;
	FInspectionTestWorld Game(EWorldType::Game);
	if (!TestNotNull(TEXT("Preview world"), Host.World) || !TestNotNull(TEXT("Runtime world"), Game.World))
	{
		return false;
	}
	auto* Preview = Host.World->SpawnActor<AGridItemPreviewActor>();
	auto* Runtime = Game.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("Preview actor"), Preview) || !TestNotNull(TEXT("Runtime actor"), Runtime))
	{
		return false;
	}
	for (int32 Level : { 1, 2, 3, 4, 5, 1 })
	{
		FGridItemInspectionView View;
		if (!TestTrue(TEXT("Resolve ARM015"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), Sword, Level, View)) ||
			!TestTrue(TEXT("Preview ARM015"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready) ||
			!TestTrue(TEXT("Runtime ARM015"), Runtime->InitializeFromItemInstance(MakePhysicalItem(Sword, Level), Fixture.Registry.Get())))
		{
			return false;
		}
		const float Alpha = GridItemLevel::Progress(Level);
		const FGridWeaponFinish& Finish = View.Item.WeaponFinish;
		TestEqual(TEXT("Blade response"), Finish.BladeRoughnessDelta, -.22f * Alpha);
		TestEqual(TEXT("Guard response"), Finish.GuardFinish, Alpha);
		TestEqual(TEXT("Grip response"), Finish.GripFinish, Alpha);
		TestEqual(TEXT("Pommel response"), Finish.PommelFinish, Alpha);
		TestEqual(TEXT("No engraving"), Finish.EngravingHighlight, 1.f);
		TestEqual(TEXT("No engraving gold"), Finish.EngravingGoldAmount, 0.f);
		UStaticMesh* Mesh = View.Item.WorldMesh.LoadSynchronous();
		if (!TestNotNull(TEXT("ARM015 mesh"), Mesh))
		{
			return false;
		}
		TestEqual(TEXT("Preview canonical mesh"), Preview->GetPreviewMesh()->GetStaticMesh().Get(), Mesh);
		TestEqual(TEXT("Runtime canonical mesh"), Runtime->MeshComponent->GetStaticMesh().Get(), Mesh);
		if (Level == 1)
		{
			TestEqual(TEXT("Preview exact original N1 slot"), Preview->GetPreviewMesh()->GetMaterial(0), Mesh->GetMaterial(0));
			TestEqual(TEXT("Runtime exact original N1 slot"), Runtime->MeshComponent->GetMaterial(0), Mesh->GetMaterial(0));
			continue;
		}
		auto* A = Cast<UMaterialInstanceDynamic>(Preview->GetPreviewMesh()->GetMaterial(0));
		auto* B = Cast<UMaterialInstanceDynamic>(Runtime->MeshComponent->GetMaterial(0));
		if (!TestNotNull(TEXT("Preview MID"), A) || !TestNotNull(TEXT("Runtime MID"), B))
		{
			return false;
		}
		TestTrue(TEXT("Independent MIDs"), A != B);
		for (const FName Param : { FName(TEXT("GuardFinish")), FName(TEXT("GripFinish")), FName(TEXT("PommelFinish")) })
		{
			TestEqual(TEXT("Preview localized response"), A->K2_GetScalarParameterValue(Param), Alpha);
			TestEqual(TEXT("Runtime localized response"), B->K2_GetScalarParameterValue(Param), Alpha);
		}
		TestEqual(TEXT("Preview blade response"), A->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), Finish.BladeRoughnessDelta);
		TestEqual(TEXT("Runtime blade response"), B->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), Finish.BladeRoughnessDelta);
		A->SetScalarParameterValue(TEXT("GripFinish"), 0.f);
		TestEqual(TEXT("Runtime grip unaffected"), B->K2_GetScalarParameterValue(TEXT("GripFinish")), Alpha);
	}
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
	if (!TestTrue(TEXT("N5 catalyst resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), TEXT("Weapon_FireWand_01"), 5, View)))
	{
		return false;
	}
	TestTrue(TEXT("Ordinary game world is refused"), WrongHost->ApplyPreview(View) == EGridItemPreviewResult::InvalidHost);
	TestNull(TEXT("No gameplay mesh created"), WrongHost->GetPreviewMesh()->GetStaticMesh());
	if (!TestTrue(TEXT("N5 preview ready"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready))
	{
		return false;
	}
	TestEqual(TEXT("N5 config carries the existing persistent effect"), Preview->GetPreviewEffects()->GetConfiguredEffectCount(), 1);
	TWeakObjectPtr<UNiagaraComponent> Previous(Preview->GetPreviewEffects()->GetEffectComponent(0));
	if (TestTrue(TEXT("N4 catalyst resolves"), FGridItemInspectionReadModel::ResolveExact(Fixture.Registry.Get(), TEXT("Weapon_FireWand_01"), 4, View)))
	{
		TestTrue(TEXT("N4 preview ready"), Preview->ApplyPreview(View) == EGridItemPreviewResult::Ready);
		TestEqual(TEXT("N4 has no persistent effect"), Preview->GetPreviewEffects()->GetConfiguredEffectCount(), 0);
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
	TestFalse(TEXT("Existing default is disabled"), Profile.HasOrnamentAtLevel(5));
	Profile.OrnamentMinimumItemLevel = 5;
	TestFalse(TEXT("Below threshold"), Profile.HasOrnamentAtLevel(4));
	TestTrue(TEXT("Exact threshold"), Profile.HasOrnamentAtLevel(5));
	TestTrue(TEXT("N5"), Profile.HasOrnamentAtLevel(5));
	TestFalse(TEXT("N6"), Profile.HasOrnamentAtLevel(6));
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
	TestTrue(TEXT("Single non-stackable sword displays quantity"), Data.HasRelevantQuantity());
	TestFalse(TEXT("Single item has no total weight row"), Data.HasTotalWeight());
	TestEqual(TEXT("Physical quantity is one"), Data.View.Quantity, 1);
	if (TestEqual(TEXT("Sword has one resolved authored action"), Data.Actions.Num(), 1))
	{
		const FGridCombatActionDefinition& Action = Data.Actions[0];
		TestEqual(TEXT("Sword action identity"), Action.ActionId, Data.View.Item.AvailableActions[0].ActionId);
		TestEqual(TEXT("Exact N5 attack cost"), Action.ActionPointCost, Data.View.Item.Weapon.ActionPointCost);
		TestEqual(TEXT("Exact N5 attack range"), Action.RangeCells, Data.View.Item.Weapon.RangeCells);
		const FGridItemExaminationActionText Text = FGridItemExaminationActionText::Build(Action);
		TestFalse(TEXT("Dedicated attack effects"), Text.Effects.IsEmpty());
		TestTrue(TEXT("Attack title does not repeat the object"), !FGridItemExaminationActionText::BuildName(Action, Data.View.Item).EqualTo(Data.View.Item.DisplayName));
		const FText MeleeTitle = FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Melee"));
		TestFalse(TEXT("Localized melee title is materialized"), MeleeTitle.IsEmpty());
		TestTrue(TEXT("Melee title matches the functional action"), FGridItemExaminationActionText::BuildName(Action, Data.View.Item).EqualTo(MeleeTitle));
		// Presentation-only fixtures: do not register or execute these actions.
		FGridCombatActionDefinition Example = Action;
		Example.DisplayName = Data.View.Item.DisplayName;
		Example.ActionType = EGridCombatActionType::RangedAttack;
		const FText RangedTitle = FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Ranged"));
		TestFalse(TEXT("Localized ranged title is materialized"), RangedTitle.IsEmpty());
		TestTrue(TEXT("Ranged action receives its own title"), FGridItemExaminationActionText::BuildName(Example, Data.View.Item).EqualTo(RangedTitle));
		Example.ActionType = EGridCombatActionType::Ability;
		Example.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
		Example.ResolutionProfile = EGridCombatActionResolutionProfile::Effect;
		const FText UseTitle = FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Use"));
		TestFalse(TEXT("Localized use title is materialized"), UseTitle.IsEmpty());
		TestTrue(TEXT("Compact quick item receives the use title"), FGridItemExaminationActionText::BuildName(Example, Data.View.Item).EqualTo(UseTitle));
		Example.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
		const FText GenericTitle = FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Generic"));
		TestFalse(TEXT("Localized generic title is materialized"), GenericTitle.IsEmpty());
		TestTrue(TEXT("Other action without a distinct title remains generic"), FGridItemExaminationActionText::BuildName(Example, Data.View.Item).EqualTo(GenericTitle));
		Example.DisplayName = FText::FromString(TEXT("Distinct action title"));
		Example.Description = FText::FromString(TEXT("Distinct action description"));
		TestTrue(TEXT("Distinct authored action title retained"), FGridItemExaminationActionText::BuildName(Example, Data.View.Item).EqualTo(Example.DisplayName));
		TestTrue(TEXT("Distinct authored action description retained"), FGridItemExaminationActionText::BuildDescription(Example, Data.View.Item).EqualTo(Example.Description));
		TestTrue(TEXT("Duplicate object description suppressed"), FGridItemExaminationActionText::BuildDescription(Action, Data.View.Item).IsEmpty());
		TestTrue(TEXT("Action cost has a label separator"), Text.Cost.ToString().Contains(TEXT(":")));
		TestTrue(TEXT("Damage fact has a label separator"), Text.Effects.ToString().Contains(TEXT(":")));
		TestEqual(TEXT("Line of sight is shown only when required"), !Text.Conditions.IsEmpty(), Action.bRequiresLineOfSight);
		TestTrue(TEXT("Canonical action icon, not object icon"), !Action.Icon.IsNull() &&
			Action.Icon == Fixture.Registry->FindEquippedActionIcon(EGridEquippedWeaponActionIconKind::MeleeOneHand));
		FGridItemInstance Equipped = Sword;
		Equipped.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Equipped.EquipmentSlot = EGridEquipmentSlot::MainHand;
		Equipped.OwnerGuid = FGuid::NewGuid();
		Equipped.OwnerCharacterIndex = 0;
		FGridCombatActionDefinition Runtime;
		if (TestTrue(TEXT("Same N5 attack resolves for actual equipment context"), FGridEquippedAttackReadModel::TryResolve(
			Fixture.Registry.Get(), Equipped, EGridEquipmentSlot::MainHand, Action.ActionId, Runtime)))
		{
			TestTrue(TEXT("Inspection and runtime share the full attack projection"),
				FGridCombatActionDefinition::StaticStruct()->CompareScriptStruct(&Action, &Runtime, 0));
		}
	}
	TestTrue(TEXT("Attack facts available"), Data.Facts.ContainsByPredicate([](const FGridWeaponTooltipFact& Fact)
	{
		return Fact.StatId == TEXT("WeaponDice");
	}));
	FGridItemInstance Shield = MakePhysicalItem(TEXT("Weapon_RoundShield_01"), 1);
	Shield.AbsorbedEquipmentPhysicalArmor = 3;
	if (TestTrue(TEXT("Physical shield resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), Shield, Data)))
	{
		TestTrue(TEXT("Passive shield has no invented action"), Data.Actions.IsEmpty());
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
	if (TestTrue(TEXT("Healing potion resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(),
		MakePhysicalItem(TEXT("Item_Potion_Healing_01"), 0), Data)) &&
		TestEqual(TEXT("Potion has one exact action"), Data.Actions.Num(), 1))
	{
		const FGridCombatActionDefinition& Action = Data.Actions[0];
		FGridCombatActionDefinition Canonical;
		if (TestTrue(TEXT("Exact authored potion action"), Fixture.Registry->ResolveDetailedNonArmAction(
			Data.View.Item, Action.ActionId, Canonical)))
		{
			TestTrue(TEXT("All authored fields, effects and requirements preserved"),
				FGridCombatActionDefinition::StaticStruct()->CompareScriptStruct(&Action, &Canonical, 0));
		}
		TestEqual(TEXT("Potion costs one AP"), Action.ActionPointCost, 1);
		TestEqual(TEXT("Potion consumes one unit"), Action.ResourceCosts.SourceItemQuantityCost, 1);
		TestEqual(TEXT("Potion heals 20"), Action.EffectProfile.RestoreHealth, 20);
		const FGridItemExaminationActionText Text = FGridItemExaminationActionText::Build(Action);
		TestFalse(TEXT("Dedicated action cost"), Text.Cost.IsEmpty());
		TestFalse(TEXT("Dedicated action usage"), Text.Usage.IsEmpty());
		TestTrue(TEXT("Dedicated action displays canonical healing"), Text.Effects.ToString().Contains(TEXT("+20")));
		TestTrue(TEXT("Potion does not invent a line of sight condition"), Text.Conditions.IsEmpty());
	}
	// Deferred visual assets still have complete canonical mechanics.
	if (TestTrue(TEXT("Fire elixir data resolves without a mesh"), FGridItemExaminationData::Build(
		Fixture.Registry.Get(), MakePhysicalItem(TEXT("Item_DefensiveElixir_Fire"), 0), Data)) &&
		TestEqual(TEXT("Fire elixir action"), Data.Actions.Num(), 1))
	{
		const FGridCombatActionDefinition& Action = Data.Actions[0];
		const FGridItemExaminationActionText Text = FGridItemExaminationActionText::Build(Action);
		TestFalse(TEXT("Applied status text includes duration"), Text.Effects.IsEmpty());
		TestTrue(TEXT("Applied status uses authored duration formatting"), Text.Effects.ToString().Contains(TEXT(" | ")));
	}
	TestTrue(TEXT("Stone resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), MakePhysicalItem(TEXT("Stone"), 0), Data));
	TestTrue(TEXT("Stone has no stale actions"), Data.Actions.IsEmpty());
	TestFalse(TEXT("Non-arm has no level badge"), Data.View.HasLevel());
	TestTrue(TEXT("Stone has no stale combat facts"), Data.Facts.IsEmpty());
	TestTrue(TEXT("Single stone quantity is displayed"), Data.HasRelevantQuantity());
	FGridItemInstance Stack = MakePhysicalItem(TEXT("Stone"), 0);
	if (Data.View.Item.MaxStack > 1)
	{
		Stack.Quantity = 2;
		if (TestTrue(TEXT("Physical stone stack resolves"), FGridItemExaminationData::Build(Fixture.Registry.Get(), Stack, Data)))
		{
			TestTrue(TEXT("Multi-unit stack has meaningful quantity"), Data.HasRelevantQuantity());
			TestEqual(TEXT("Actual stack quantity retained"), Data.View.Quantity, 2);
			TestTrue(TEXT("Stack displays total weight"), Data.HasTotalWeight());
			TestTrue(TEXT("Total weight follows the same resolved unit weight"), FMath::IsNearlyEqual(Data.GetTotalWeightKg(), Data.View.Item.WeightKg * 2.0f));
		}
	}
	TestFalse(TEXT("Invalid physical instance refused"), FGridItemExaminationData::Build(Fixture.Registry.Get(), FGridItemInstance(), Data));
	TestFalse(TEXT("Invalid read clears prior view"), Data.View.IsValid());
	TestFalse(TEXT("Invalid read has no meaningful quantity"), Data.HasRelevantQuantity());
	TestTrue(TEXT("Invalid read clears facts"), Data.Facts.IsEmpty());
	TestTrue(TEXT("Invalid read clears actions"), Data.Actions.IsEmpty());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemExaminationAlchemyTextTest, "Grimrock.UI.Items.Inspection.AlchemyText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemExaminationAlchemyTextTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry configured"), Fixture.bReady)) return false;
	FGridItemExaminationData Data;
	const auto Read = [&](const TCHAR* ItemId)
	{
		return TestTrue(ItemId, FGridItemExaminationData::Build(Fixture.Registry.Get(), MakePhysicalItem(ItemId, 0), Data)) &&
			TestEqual(TEXT("Canonical bound action"), Data.Actions.Num(), 1);
	};
	if (Read(TEXT("Item_Flask_Oil")))
	{
		const FString Effects = FGridItemExaminationActionText::Build(Data.Actions[0]).Effects.ToString();
		TestTrue(TEXT("Oil surface named"), Effects.Contains(FUILocalizationText::Get(TEXT("Item.Examination.Action.Surface.Oil")).ToString()));
		TestTrue(TEXT("Oil traversal projected"), Effects.Contains(FText::FormatNamed(
			FUILocalizationText::Get(TEXT("Item.Examination.Action.SurfaceTraversal")), TEXT("Amount"),
			Data.Actions[0].SurfaceEffects[0].TraversalCostModifier).ToString()));
	}
	if (Read(TEXT("Item_Flask_Acid")))
	{
		const FString Effects = FGridItemExaminationActionText::Build(Data.Actions[0]).Effects.ToString();
		TestTrue(TEXT("Acid shows scaling formula"), Effects.Contains(TEXT("6 + 2")));
	}
	if (Read(TEXT("Item_Panacea")))
	{
		const FString Effects = FGridItemExaminationActionText::Build(Data.Actions[0]).Effects.ToString();
		TestTrue(TEXT("Panacea shows scaled recovery"), Effects.Contains(TEXT("10 + 2")));
		const FGridCombatActionDefinition& Action = Data.Actions[0];
		if (TestEqual(TEXT("Panacea has one authored removal profile"), Action.StatusRemovals.Num(), 1))
		{
			const FGridCombatStatusRemovalProfile& Removal = Action.StatusRemovals[0];
			TestEqual(TEXT("Canonical removal limit"), Removal.MaximumRemovals, 3);
			TestTrue(TEXT("Panacea removal is filtered"), !Removal.EffectIds.IsEmpty() || !Removal.AnyStatusTags.IsEmpty());
		}
		const FString Placeholder = TEXT("__STATUS_NAMES__");
		const FString Pattern = FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.RemoveStatus")),
			TEXT("Count"), 3, TEXT("Names"), FText::FromString(Placeholder)).ToString();
		FString Prefix, Suffix;
		if (TestTrue(TEXT("Localized removal pattern has a name slot"), Pattern.Split(Placeholder, &Prefix, &Suffix)))
		{
			TestTrue(TEXT("Panacea shows filtered removal limit"), Effects.Contains(Prefix));
			const UGridStatusEffectDefinitionAsset* Poison = FGridStatusEffectPersistence::ResolveDefinitionByEffectId(TEXT("Status_Poison"));
			if (TestNotNull(TEXT("Canonical poison status"), Poison))
				TestTrue(TEXT("Panacea shows eligible poison name"), Effects.Contains(Poison->DisplayName.ToString()));
		}
		TestFalse(TEXT("Panacea does not promise to remove any debuff"), Effects.Contains(FText::FormatNamed(
			FUILocalizationText::Get(TEXT("Item.Examination.Action.RemoveDebuffs")), TEXT("Count"), 3).ToString()));
	}
	if (Read(TEXT("Item_Flask_CorrosiveCloud")))
	{
		const FString Effects = FGridItemExaminationActionText::Build(Data.Actions[0]).Effects.ToString();
		TestTrue(TEXT("Corrosive cloud surface named"), Effects.Contains(FUILocalizationText::Get(
			TEXT("Item.Examination.Action.Surface.PoisonCloud")).ToString()));
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridItemExaminationStatRowContractTest, "Grimrock.UI.Items.Inspection.StatRowContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridItemExaminationStatRowContractTest::RunTest(const FString&)
{
	TestFalse(TEXT("Dedicated stat row has no tooltip widget inheritance"),
		UGridItemExaminationStatWidget::StaticClass()->IsChildOf(UGridItemTooltipWeaponLineWidget::StaticClass()));
	TStrongObjectPtr<UTexture2D> Armor(NewObject<UTexture2D>());
	TStrongObjectPtr<UTexture2D> Exact(NewObject<UTexture2D>());
	TMap<FName, TObjectPtr<UTexture2D>> Icons;
	Icons.Add(TEXT("Armor"), Armor.Get());
	TestTrue(TEXT("Existing physical armor icon also applies to remaining armor"),
		GridStatIconLookup::Find(Icons, TEXT("WeaponPhysicalArmorRemaining")) == Armor.Get());
	Icons.Add(TEXT("WeaponPhysicalArmorRemaining"), Exact.Get());
	TestTrue(TEXT("Explicit icon wins over shared armor alias"),
		GridStatIconLookup::Find(Icons, TEXT("WeaponPhysicalArmorRemaining")) == Exact.Get());
	TestNull(TEXT("No fabricated icon for an unmapped characteristic"),
		GridStatIconLookup::Find(Icons, TEXT("Strength")));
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
	Live.ItemLevel = 4;
	TestFalse(TEXT("Changed physical level refused"), UGridInventoryWidget::IsSameExaminationSource(Original, Live));
	TestFalse(TEXT("Empty slot refused"), UGridInventoryWidget::IsSameExaminationSource(Original, FGridItemInstance()));
	return !HasAnyErrors();
}
namespace
{
	struct FPlacedArmamentFixture
	{
		// Not EditorPreview: this is the same world type as dungeon editing.
		FInspectionTestWorld Host{EWorldType::Editor};
		AGridLevelRuntimeActor* Runtime = nullptr;
		UGridLevelAsset* Level = nullptr;
		UGridEditorPreviewComponent* Preview = nullptr;

		FPlacedArmamentFixture()
		{
			if (!Host.World) return;
			Runtime = Host.World->SpawnActor<AGridLevelRuntimeActor>();
			if (!Runtime) return;
			Level = NewObject<UGridLevelAsset>(Runtime);
			Level->Width = 8;
			Level->Height = 8;
			Level->EnsureCellCount();
			for (FGridLevelCellData& Cell : Level->Cells)
			{
				Cell.CellType = EGridCellType::Floor;
				Cell.bBlocksOccupancy = false;
			}
			Runtime->LevelAsset = Level;
			Preview = Runtime->FindComponentByClass<UGridEditorPreviewComponent>();
			Preview->Initialize(Runtime);
		}

		~FPlacedArmamentFixture()
		{
			if (Preview) Preview->ClearPreviewObjects();
		}

		FGuid Add(FName Id, int32 ItemLevel, int32 X, int32 Y = 1)
		{
			FGridLooseItemInstance& Item = Level->LooseItemInstances.AddDefaulted_GetRef();
			Item.InstanceId = FGuid::NewGuid();
			Item.ItemId = Id;
			Item.ItemLevel = ItemLevel;
			Item.CellX = X;
			Item.CellY = Y;
			return Item.InstanceId;
		}

		AGridEditorPreviewObjectActor* Find(FGuid Id, int32* Count = nullptr) const
		{
			if (Count) *Count = 0;
			AGridEditorPreviewObjectActor* Found = nullptr;
			for (TActorIterator<AGridEditorPreviewObjectActor> It(Host.World); It; ++It)
			{
				if (IsValid(*It) && It->ObjectId == Id)
				{
					Found = *It;
					if (Count) ++*Count;
				}
			}
			return Found;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorArmamentParity, "Grimrock.Editor.Items.ArmamentPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorArmamentParity::RunTest(const FString&)
{
	FPlacedArmamentFixture F;
	const FGridCanonicalRegistryFixture Registry;
	if (!TestNotNull(TEXT("Editor preview component"), F.Preview) || !TestTrue(TEXT("Configured canonical registry"), Registry.bReady))
		return false;

	const FName Sword(TEXT("Weapon_StraightSword_01"));
	for (int32 N = 1; N <= 5; ++N)
		F.Add(Sword, N, N);
	F.Add(TEXT("Weapon_Dagger_01"), 5, 0);
	F.Add(TEXT("Item_Arrows_01"), 0, 0, 2);
	const FName LongSword(TEXT("Weapon_LongSword_01"));
	for (int32 N = 1; N <= 5; ++N)
		F.Add(LongSword, N, N, 3);
	F.Preview->RebuildPreviewObjects();
	TSet<UMaterialInstanceDynamic*> IndependentMIDs;
	for (const FGridLooseItemInstance& Placed : F.Level->LooseItemInstances)
	{
		FGridResolvedItem Canonical;
		if (!TestTrue(TEXT("Canonical physical item"), Registry.Resolve(Placed.ItemId, Placed.ItemLevel, Canonical)))
			continue;
		int32 Count = 0;
		AGridEditorPreviewObjectActor* Actor = F.Find(Placed.InstanceId, &Count);
		if (!TestNotNull(TEXT("Placed item exists"), Actor))
			continue;
		TestEqual(TEXT("Exactly one preview actor"), Count, 1);
		UStaticMeshComponent* Mesh = Actor->MeshComponent;
		TestEqual(TEXT("Exact world mesh"), Mesh->GetStaticMesh().Get(), Canonical.WorldMesh.LoadSynchronous());
		TestTrue(TEXT("Canonical world transform"), Mesh->GetRelativeTransform().Equals(Canonical.WorldVisualTransform));
		TestEqual(TEXT("Preview has no collision"), Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		TestTrue(TEXT("Hidden in game"), Actor->IsHidden());
		auto* Effects = Actor->FindComponentByClass<UGridItemVisualEffectsComponent>();
		if (!TestNotNull(TEXT("Preview effect executor"), Effects))
			continue;
		TestEqual(TEXT("Canonical effects count"), Effects->GetConfiguredEffectCount(), Canonical.VisualEffects.Effects.Num());

		if (Placed.ItemId != Sword && Placed.ItemId != LongSword)
			continue;
		const int32 Slot = Mesh->GetMaterialIndex(Canonical.WeaponFinish.ProgressionMaterialSlot);
		if (!TestTrue(TEXT("Sword progression slot"), Slot >= 0))
			continue;
		if (Placed.ItemLevel == 1)
		{
			TestEqual(TEXT("N1 keeps exact native material"), Mesh->GetMaterial(Slot), Mesh->GetStaticMesh()->GetMaterial(Slot));
			if (Placed.ItemId == Sword)
				TestNull(TEXT("N1 has no Niagara"), Effects->GetEffectComponent(0));
			continue;
		}
		auto* MID = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (TestNotNull(TEXT("Progressive MID"), MID))
		{
			IndependentMIDs.Add(MID);
			const FGridWeaponFinish& Finish = Canonical.WeaponFinish;
			TestEqual(TEXT("Blade"), MID->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), Finish.BladeRoughnessDelta);
			TestEqual(TEXT("Engraving"), MID->K2_GetScalarParameterValue(TEXT("EngravingHighlight")), Finish.EngravingHighlight);
			TestEqual(TEXT("Gold"), MID->K2_GetScalarParameterValue(TEXT("EngravingGoldAmount")), Finish.EngravingGoldAmount);
			TestEqual(TEXT("Guard"), MID->K2_GetScalarParameterValue(TEXT("GuardFinish")), Finish.GuardFinish);
			TestEqual(TEXT("Grip"), MID->K2_GetScalarParameterValue(TEXT("GripFinish")), Finish.GripFinish);
			TestEqual(TEXT("Pommel"), MID->K2_GetScalarParameterValue(TEXT("PommelFinish")), Finish.PommelFinish);
		}
		if (Placed.ItemId != Sword)
			continue;
		if (UNiagaraComponent* Niagara = Effects->GetEffectComponent(0); TestNotNull(TEXT("N2-N5 attached aura"), Niagara))
		{
			TestTrue(TEXT("Aura attaches directly to physical mesh"), Niagara->GetAttachParent() == Mesh);
			TestEqual(TEXT("Aura strength"),
				Niagara->GetOverrideParameters().GetParameterValue<float>(
					FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), FGridItemNiagaraEffectConfig::PrestigeParameter())),
				GridItemLevel::Progress(Placed.ItemLevel));
		}
	}
	TestEqual(TEXT("Eight independent sword MIDs"), IndependentMIDs.Num(), 8);
	// ARM015 manipulation uses the editor's real placement data and preview rebuild.
	FGridLooseItemInstance& LongPlacement = F.Level->LooseItemInstances.Last();
	const FGuid LongId = LongPlacement.InstanceId;
	AGridEditorPreviewObjectActor* LongActor = F.Find(LongId);
	if (!TestNotNull(TEXT("ARM015 N5 placed"), LongActor))
		return false;
	UStaticMesh* LongMesh = LongActor->MeshComponent->GetStaticMesh();
	F.Preview->SetSelectedObject(LongId);
	TestEqual(TEXT("ARM015 selected stencil"), LongActor->MeshComponent->CustomDepthStencilValue, 2);
	const FVector OriginalLocation = LongActor->GetActorLocation();
	LongPlacement.CellX = 6;
	LongPlacement.CellY = 4;
	LongPlacement.LocalOffset = FVector(15., -10., 0.);
	LongPlacement.LocalYaw = 90.f;
	F.Preview->RebuildPreviewObjects();
	LongActor = F.Find(LongId);
	if (!TestNotNull(TEXT("ARM015 after move/rotation"), LongActor))
		return false;
	const FVector ExpectedLocation = F.Runtime->GetCellCenterWorld(6, 4, 12.f) + LongPlacement.LocalOffset;
	TestTrue(TEXT("ARM015 moved to expected cell and offset"),
		LongActor->GetActorLocation().Equals(ExpectedLocation) && !LongActor->GetActorLocation().Equals(OriginalLocation));
	TestTrue(TEXT("ARM015 rotated without altering the local mesh"),
		LongActor->GetActorQuat().Equals(FRotator(0., 90., 0.).Quaternion()) && LongActor->MeshComponent->GetStaticMesh() == LongMesh &&
			LongActor->MeshComponent->GetRelativeTransform().Equals(FTransform::Identity));
	const int32 LongSlot = LongActor->MeshComponent->GetMaterialIndex(TEXT("Material_001"));
	if (!TestTrue(TEXT("ARM015 material slot"), LongSlot >= 0))
		return false;
	auto* LongMID = Cast<UMaterialInstanceDynamic>(LongActor->MeshComponent->GetMaterial(LongSlot));
	if (!TestNotNull(TEXT("ARM015 moved N5 retains MID"), LongMID))
		return false;
	TestEqual(TEXT("ARM015 moved retains N5 blade"), LongMID->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), -.22f);
	TestEqual(TEXT("ARM015 moved retains N5 grip"), LongMID->K2_GetScalarParameterValue(TEXT("GripFinish")), 1.f);
	LongPlacement.ItemLevel = 1;
	F.Preview->RebuildPreviewObjects();
	LongActor = F.Find(LongId);
	if (!TestNotNull(TEXT("ARM015 after return to N1"), LongActor))
		return false;
	TestEqual(TEXT("ARM015 N1 material restored"), LongActor->MeshComponent->GetMaterial(LongSlot), LongMesh->GetMaterial(LongSlot));
	F.Level->LooseItemInstances.Pop();
	F.Preview->RebuildPreviewObjects();
	TestNull(TEXT("ARM015 deleted preview"), F.Find(LongId));

	const FGuid HighId = F.Level->LooseItemInstances[4].InstanceId;
	AGridEditorPreviewObjectActor* High = F.Find(HighId);
	if (!TestNotNull(TEXT("N5 lifecycle fixture"), High)) return false;
	auto* Effects = High->FindComponentByClass<UGridItemVisualEffectsComponent>();
	if (!TestNotNull(TEXT("Effect executor"), Effects)) return false;
	TWeakObjectPtr<UNiagaraComponent> Original(Effects->GetEffectComponent(0));
	const int32 Slot = High->MeshComponent->GetMaterialIndex(TEXT("Material_001"));
	UMaterialInterface* Material = High->MeshComponent->GetMaterial(Slot);
	F.Preview->SetSelectedObject(HighId);
	TestEqual(TEXT("Selection stencil preserved"), High->MeshComponent->CustomDepthStencilValue, 2);
	F.Preview->SetShowItemEffects(false);
	TestTrue(TEXT("Aura masked"), !Original.IsValid() || !Original->IsVisible());
	TestEqual(TEXT("Mask never alters MID"), High->MeshComponent->GetMaterial(Slot), Material);
	F.Preview->SetShowItemEffects(true);
	TestTrue(TEXT("Aura visible without duplicating component"), Original.IsValid() &&
		Original.Get() == Effects->GetEffectComponent(0) && Original->IsVisible());

	F.Preview->SetShowItemEffects(false);
	F.Preview->RebuildPreviewObjects();
	TestFalse(TEXT("Global mask survives rebuild"), F.Preview->GetShowItemEffects());
	TestTrue(TEXT("Previous particle component unregistered"), !Original.IsValid() || !Original->IsRegistered());
	High = F.Find(HighId);
	if (!TestNotNull(TEXT("Rebuilt N5"), High)) return false;
	Effects = High->FindComponentByClass<UGridItemVisualEffectsComponent>();
	TestNull(TEXT("Hidden rebuild does not allocate Niagara"), Effects->GetEffectComponent(0));
	F.Preview->SetShowItemEffects(true);
	TestNotNull(TEXT("Re-enable creates aura"), Effects->GetEffectComponent(0));
	TWeakObjectPtr<UNiagaraComponent> Rebuilt(Effects->GetEffectComponent(0));
	F.Level->LooseItemInstances[4].ItemLevel = 1;
	F.Preview->RebuildPreviewObjects();
	High = F.Find(HighId);
	if (!TestNotNull(TEXT("Placement restored to N1"), High)) return false;
	TestEqual(TEXT("Exact N1 restored"), High->MeshComponent->GetMaterial(Slot), High->MeshComponent->GetStaticMesh()->GetMaterial(Slot));
	TestNull(TEXT("No N1 aura"), High->FindComponentByClass<UGridItemVisualEffectsComponent>()->GetEffectComponent(0));
	TestTrue(TEXT("Replaced aura removed"), !Rebuilt.IsValid() || !Rebuilt->IsRegistered());
	F.Level->LooseItemInstances.RemoveAt(4);
	F.Preview->RebuildPreviewObjects();
	TestNull(TEXT("Deleted placement has no actor"), F.Find(HighId));
	F.Preview->ClearPreviewObjects();
	TestNull(TEXT("Clear removes remaining placement"), F.Find(F.Level->LooseItemInstances[0].InstanceId));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorArmamentGPU, "Game.UI.Items.Inspection.EditorPlacementGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridEditorArmamentGPU::RunTest(const FString&)
{
	const auto F = MakeShared<FPlacedArmamentFixture>();
	if (!TestNotNull(TEXT("Actual Editor world preview"), F->Preview)) return false;
	const FGuid Id = F->Add(TEXT("Weapon_StraightSword_01"), 5, 1);
	F->Preview->RebuildPreviewObjects();
	AGridEditorPreviewObjectActor* Actor = F->Find(Id);
	if (!TestNotNull(TEXT("Placed ARM014"), Actor)) return false;
	auto* Effects = Actor->FindComponentByClass<UGridItemVisualEffectsComponent>();
	if (!TestNotNull(TEXT("Effect executor"), Effects)) return false;
	UNiagaraComponent* Aura = Effects->GetEffectComponent(0);
	if (!TestNotNull(TEXT("Production aura"), Aura)) return false;

	// Niagara advances at most once per engine frame; a synchronous loop would
	// repeatedly tick the same GFrameCounter and never emit the authored particles.
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, F, Aura = TWeakObjectPtr<UNiagaraComponent>(Aura), Frame = 0]() mutable
		{
			F->Host.World->Tick(LEVELTICK_ViewportsOnly, 1.f / 60.f);
			if (++Frame < 120) return false;
			if (!TestTrue(TEXT("Aura survives editor viewport simulation"), Aura.IsValid())) return true;
			const auto Controller = Aura->GetSystemInstanceController();
			if (!TestTrue(TEXT("Editor world has an active solo Niagara simulation"), Aura->IsActive() &&
				Controller.IsValid() && Controller->IsValid() && Controller->IsSolo())) return true;
			Controller->WaitForConcurrentTickAndFinalize();
			const FNiagaraSystemInstance* Instance = Controller->GetSoloSystemInstance();
			if (TestNotNull(TEXT("Editor world Niagara instance"), Instance))
			{
				uint32 Spawned = 0;
				for (const auto& Emitter : Instance->GetEmitters()) Spawned += Emitter->GetTotalSpawnedParticles();
				AddInfo(FString::Printf(TEXT("ARMEMENT-EDITOR01 N5: age %.2f, particles spawned %u"), Instance->GetAge(), Spawned));
				TestTrue(TEXT("Actual particle emission in dungeon world type"), Spawned > 0);
			}
			return true;
		}));
	return true;
}
#endif
