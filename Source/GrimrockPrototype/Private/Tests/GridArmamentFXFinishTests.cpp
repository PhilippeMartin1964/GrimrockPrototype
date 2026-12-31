#if WITH_DEV_AUTOMATION_TESTS

#include "GridCanonicalWeightTestWorld.h"
#include "Misc/AutomationTest.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Runtime/Inspection/GridItemMeshPresentation.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Runtime/GridItemActor.h"
#include "Runtime/GridItemVisualEffectsComponent.h"
#include "Tests/GridCanonicalRegistryFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridArmamentFXFinishTest, "Grimrock.RPG.ARMEMENT.FX01.LevelFinishes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentFXFinishTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry loaded"), Fixture.bReady))
	{
		return false;
	}
	const FName Names[] = { TEXT("Brut"), TEXT("Soigne"), TEXT("Grave"), TEXT("Magistral"), TEXT("Mythique") };
	TArray<FName> Items;
	Fixture.Registry->GetItemIds(Items);
	int32 Armaments = 0;
	for (FName Item : Items)
	{
		FGridResolvedItem ItemProfile;
		if (!Fixture.Resolve(Item, 1, ItemProfile) || !ItemProfile.bIsArmament)
		{
			continue;
		}
		++Armaments;
		for (int32 Level = 1; Level <= 5; ++Level)
		{
			if (TestTrue(TEXT("A physical level resolves"), Fixture.Resolve(Item, Level, ItemProfile)))
			{
				TestEqual(TEXT("The level selects the authored finish"), ItemProfile.WeaponFinish.FinishId, Names[Level - 1]);
			}
		}
		TestFalse(TEXT("An armament at N0 never acquires a finish"), Fixture.Registry->ResolveItem(Item, 0, ItemProfile));
	}
	TestEqual(TEXT("All materialized armaments use five finishes"), Armaments, 22);

	FGridItemInstance First;
	First.ItemDefinitionId = TEXT("Weapon_StraightSword_01");
	First.RuntimeObjectId = FGuid::NewGuid();
	First.Quantity = 1;
	First.ItemLevel = 2;
	FGridItemInstance Second = First;
	Second.RuntimeObjectId = FGuid::NewGuid();
	Second.ItemLevel = 5;
	FGridCanonicalWeightTestWorld World({});
	if (!TestNotNull(TEXT("Isolated item world"), World.World)) return false;
	auto* FirstActor = World.World->SpawnActor<AGridItemActor>();
	auto* SecondActor = World.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("N2 actor"), FirstActor) || !TestNotNull(TEXT("N5 actor"), SecondActor)) return false;
	if (!TestTrue(TEXT("Two physical swords initialize independently"),
			FirstActor->InitializeFromItemInstance(First, Fixture.Registry.Get()) && SecondActor->InitializeFromItemInstance(Second, Fixture.Registry.Get())))
	{
		return false;
	}
	TestEqual(TEXT("Both finishes use the same mesh"), FirstActor->MeshComponent->GetStaticMesh(), SecondActor->MeshComponent->GetStaticMesh());
	auto* FirstMaterial = Cast<UMaterialInstanceDynamic>(FirstActor->MeshComponent->GetMaterial(0));
	auto* SecondMaterial = Cast<UMaterialInstanceDynamic>(SecondActor->MeshComponent->GetMaterial(0));
	if (!TestNotNull(TEXT("N2 material instance"), FirstMaterial) || !TestNotNull(TEXT("N5 material instance"), SecondMaterial))
	{
		return false;
	}
	FGridResolvedItem SwordFinish;
	if (!TestTrue(TEXT("Canonical ARM014 N5 finish resolves"), Fixture.Resolve(Second.ItemDefinitionId, 5, SwordFinish)))
	{
		return false;
	}
	TestFalse(TEXT("The authored ARM014 progression material survives package loading"), SwordFinish.WeaponFinish.ProgressionMaterial.IsNull());
	TestEqual(TEXT("The ARM014 package retains the authored N5 roughness"), SwordFinish.WeaponFinish.BladeRoughnessDelta, -0.3f);
	TestEqual(TEXT("The ARM014 package retains the authored N5 engraving"), SwordFinish.WeaponFinish.EngravingHighlight, 1.75f);
	TestEqual(TEXT("The ARM014 package retains the approved N5 gold"), SwordFinish.WeaponFinish.EngravingGoldAmount, 1.f);
	// ARM014.09.3: the native package is the source of these authored production endpoints.
	for (int32 Level = 1; Level <= 5; ++Level)
	{
		FGridResolvedItem LevelView;
		if (TestTrue(TEXT("ARM014 production level resolves"), Fixture.Resolve(Second.ItemDefinitionId, Level, LevelView)))
		{
			const float Strength = (Level - 1) / 4.f;
			TestEqual(TEXT("Native guard progression"), LevelView.WeaponFinish.GuardFinish, Strength);
			TestEqual(TEXT("Native grip progression"), LevelView.WeaponFinish.GripFinish, Strength);
			TestEqual(TEXT("Native pommel progression"), LevelView.WeaponFinish.PommelFinish, Strength);
		}
	}
	for (const FName Parameter : { FName(TEXT("GuardFinish")), FName(TEXT("GripFinish")), FName(TEXT("PommelFinish")) })
	{
		TestEqual(TEXT("Physical N2 fittings MID"), FirstMaterial->K2_GetScalarParameterValue(Parameter), .25f);
		TestEqual(TEXT("Physical N5 fittings MID"), SecondMaterial->K2_GetScalarParameterValue(Parameter), 1.f);
	}

	const FName Delta(TEXT("Blade_RoughnessDelta"));
	const float SecondDelta = SecondMaterial->K2_GetScalarParameterValue(Delta);
	TestNotEqual(TEXT("The two levels have distinct blade roughness"), FirstMaterial->K2_GetScalarParameterValue(Delta), SecondDelta);
	FirstMaterial->SetScalarParameterValue(Delta, 0.5f);
	TestEqual(TEXT("Editing one actor leaves the other material untouched"), SecondMaterial->K2_GetScalarParameterValue(Delta), SecondDelta);

	First.ItemLevel = 1;
	if (TestTrue(TEXT("Reinitialization applies N1"), FirstActor->InitializeFromItemInstance(First, Fixture.Registry.Get())))
	{
		TestFalse(TEXT("N1 restores the material from the mesh slot"), FirstActor->MeshComponent->GetMaterial(0)->IsA<UMaterialInstanceDynamic>());
	}
	TestEqual(TEXT("World projection retains the source GUID"), SecondActor->GetRuntimeObjectId(), Second.RuntimeObjectId);
	TestEqual(TEXT("World projection retains the source level"), SecondActor->WorldItemLevel, Second.ItemLevel);

	const FName Catalysts[] = { TEXT("Weapon_ArcaneWand_01"), TEXT("Weapon_FireWand_01"), TEXT("Weapon_ElementalStaff_01"), TEXT("Weapon_HolyScepter_01"),
		TEXT("Weapon_ArcaneOrb_01") };
	for (const FName Catalyst : Catalysts)
	{
		FGridResolvedItem Magistral, Mythic;
		if (TestTrue(TEXT("Both finish levels resolve"), Fixture.Resolve(Catalyst, 4, Magistral) && Fixture.Resolve(Catalyst, 5, Mythic)))
		{
			TestTrue(TEXT("The lower band has no persistent glint"), Magistral.VisualEffects.Effects.IsEmpty());
			if (TestEqual(TEXT("The Mythic band resolves one object effect"), Mythic.VisualEffects.Effects.Num(), 1))
			{
				const FGridItemNiagaraEffectConfig& Effect = Mythic.VisualEffects.Effects[0];
				TestEqual(TEXT("The effect is independent of the item light state"), Effect.ActivationMode, EGridItemVfxActivationMode::Always);
				TestNotNull(TEXT("The authored persistent weapon Niagara is loadable"), Effect.NiagaraSystem.LoadSynchronous());
			}
			TestTrue(TEXT("Both levels retain the same mesh"), Magistral.WorldMesh == Mythic.WorldMesh);
		}
	}
	First.ItemDefinitionId = TEXT("Weapon_FireWand_01");
	First.ItemLevel = 4;
	Second.ItemDefinitionId = First.ItemDefinitionId;
	Second.ItemLevel = 5;
	FGridCanonicalWeightTestWorld EffectWorld({});
	if (!TestNotNull(TEXT("World for persistent Niagara components"), EffectWorld.World))
	{
		return false;
	}
	AGridItemActor* MagistralWand = EffectWorld.World->SpawnActor<AGridItemActor>();
	AGridItemActor* MythicWand = EffectWorld.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("Live N4 actor"), MagistralWand) || !TestNotNull(TEXT("Live N5 actor"), MythicWand))
	{
		return false;
	}
	if (TestTrue(TEXT("Two physical wands initialize independently"),
			MagistralWand->InitializeFromItemInstance(First, Fixture.Registry.Get()) && MythicWand->InitializeFromItemInstance(Second, Fixture.Registry.Get())))
	{
		TestEqual(TEXT("N4 never has the glint"), MagistralWand->VisualEffectsComponent->GetConfiguredEffectCount(), 0);
		TestEqual(TEXT("N5 glint is instance-local"), MythicWand->VisualEffectsComponent->GetConfiguredEffectCount(), 1);
		Second.ItemLevel = 4;
		TestTrue(TEXT("Reinitialization resolves the physical item's level"), MythicWand->InitializeFromItemInstance(Second, Fixture.Registry.Get()));
		TestEqual(TEXT("Reinitialization clears the inapplicable glint"), MythicWand->VisualEffectsComponent->GetConfiguredEffectCount(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridLocalizedWeaponFinishTest, "Grimrock.Items.Inspection.LevelFinish",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridLocalizedWeaponFinishTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	FGridResolvedItem N1;
	if (!TestTrue(TEXT("Production sword resolves"), Fixture.Resolve(TEXT("Weapon_StraightSword_01"), 1, N1)))
	{
		return false;
	}
	UStaticMesh* Mesh = N1.WorldMesh.LoadSynchronous();
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/GrimrockPrototype/Art/Materials/Instances/Weapons/MI_StraightSword_Progression.MI_StraightSword_Progression"));
	if (!TestNotNull(TEXT("Reference mesh"), Mesh) || !TestNotNull(TEXT("Published progression material"), Material))
	{
		return false;
	}
	const FName Delta(TEXT("Blade_RoughnessDelta"));
	const FName Engraving(TEXT("EngravingHighlight"));
	float DefaultHighlight = 0.f;
	TestTrue(TEXT("Native engraving parameter exists"), Material->GetScalarParameterValue(FMaterialParameterInfo(Engraving), DefaultHighlight));
	TestEqual(TEXT("Native engraving default is neutral"), DefaultHighlight, 1.f);
	const FName Gold(TEXT("EngravingGoldAmount"));
	float DefaultGold = -1.f;
	TestTrue(TEXT("Native gold parameter exists"), Material->GetScalarParameterValue(FMaterialParameterInfo(Gold), DefaultGold));
	TestEqual(TEXT("Native gold default is neutral"), DefaultGold, 0.f);
	float DefaultDelta = 0.f;
	TestTrue(TEXT("Native material exposes the authored parameter"), Material->GetScalarParameterValue(FMaterialParameterInfo(Delta), DefaultDelta));

	UGridWeaponVisualCatalogueAsset* Catalogue = NewObject<UGridWeaponVisualCatalogueAsset>();
	FGridWeaponFinish Band;
	Band.FinishId = TEXT("TestBand");
	Band.RoughnessScale = .8f;
	Band.Tint = FLinearColor::Blue;
	Catalogue->Finishes.Add(Band);
	FGridWeaponVisual Profile;
	Profile.WorldMesh = Mesh;
	Profile.LevelFinishIds.Init(Band.FinishId, 5);
	TestTrue(TEXT("Unconfigured profile is valid"), Profile.IsLocalizedProgressionValid());
	TestTrue(TEXT("Old band remains unchanged"), Catalogue->ResolveEffectiveFinish(Profile, 5) == Band);
	Profile.ProgressionMaterial = Material;
	TestFalse(TEXT("Partial configuration is invalid"), Profile.IsLocalizedProgressionValid());
	Profile.ProgressionMaterialSlot = TEXT("Material_001");
	Profile.BladeRoughnessDeltaN5 = -.3f;
	Profile.EngravingHighlightN5 = 1.75f;
	Profile.EngravingGoldAmountN5 = 1.f;
	TestTrue(TEXT("Complete configuration is valid"), Profile.IsLocalizedProgressionValid());
	FGridWeaponVisual Invalid = Profile;
	Invalid.ProgressionMaterialSlot = NAME_None;
	TestFalse(TEXT("Missing slot is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = FGridWeaponVisual();
	Invalid.BladeRoughnessDeltaN5 = -.3f;
	TestFalse(TEXT("Offset without material is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = Profile;
	Invalid.BladeRoughnessDeltaN5 = -.6f;
	TestFalse(TEXT("Negative out-of-range delta is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid.BladeRoughnessDeltaN5 = .6f;
	TestFalse(TEXT("Positive out-of-range delta is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = Profile;
	Invalid.EngravingHighlightN5 = 0.9f;
	TestFalse(TEXT("Engraving below range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid.EngravingHighlightN5 = 2.1f;
	TestFalse(TEXT("Engraving above range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = FGridWeaponVisual();
	Invalid.EngravingHighlightN5 = 1.75f;
	TestFalse(TEXT("Engraving without material is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = Profile;
	Invalid.EngravingGoldAmountN5 = -.01f;
	TestFalse(TEXT("Gold below range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid.EngravingGoldAmountN5 = 1.01f;
	TestFalse(TEXT("Gold above range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = FGridWeaponVisual();
	Invalid.EngravingGoldAmountN5 = 1.f;
	TestFalse(TEXT("Gold without material is invalid"), Invalid.IsLocalizedProgressionValid());
	FGridWeaponVisual Neutral = Profile;
	Neutral.BladeRoughnessDeltaN5 = 0.f;
	Neutral.EngravingHighlightN5 = 1.f;
	Neutral.EngravingGoldAmountN5 = 0.f;
	TestTrue(TEXT("Zero endpoint is valid"), Neutral.IsLocalizedProgressionValid());
	TestEqual(TEXT("Zero endpoint stays neutral at N5"), Catalogue->ResolveEffectiveFinish(Neutral, 5).BladeRoughnessDelta, 0.f);
	TestEqual(TEXT("N1 exact neutral endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 1).BladeRoughnessDelta, 0.f);
	TestEqual(TEXT("N5 exact authored endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 5).BladeRoughnessDelta, -.3f);
	TestEqual(TEXT("N1 engraving neutral"), Catalogue->ResolveEffectiveFinish(Profile, 1).EngravingHighlight, 1.f);
	TestEqual(TEXT("N5 engraving endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 5).EngravingHighlight, 1.75f);
	TestEqual(TEXT("N1 gold neutral"), Catalogue->ResolveEffectiveFinish(Profile, 1).EngravingGoldAmount, 0.f);
	TestEqual(TEXT("N5 gold endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 5).EngravingGoldAmount, 1.f);
	FGridWeaponVisual Positive = Profile;
	Positive.BladeRoughnessDeltaN5 = .5f;
	TestTrue(TEXT("Positive boundary is valid"), Positive.IsLocalizedProgressionValid());
	TestEqual(TEXT("Positive endpoint"), Catalogue->ResolveEffectiveFinish(Positive, 5).BladeRoughnessDelta, .5f);
	// Equivalent float expressions and consecutive subtraction can differ by a few ULPs.
	constexpr float LinearTolerance = 1.e-7f;
	float PreviousDelta = 0.f;

	for (int32 Level = 1; Level <= 5; ++Level)
	{
		const FGridWeaponFinish Finish = Catalogue->ResolveEffectiveFinish(Profile, Level);
		TestTrue(*FString::Printf(TEXT("N%d linear level offset"), Level), FMath::IsNearlyEqual(Finish.BladeRoughnessDelta, -.3f * (Level - 1) / 4.f, LinearTolerance));
		if (Level > 1)
		{
			TestTrue(*FString::Printf(TEXT("N%d to N%d constant step"), Level - 1, Level), FMath::IsNearlyEqual(Finish.BladeRoughnessDelta - PreviousDelta, -.3f / 4.f, LinearTolerance));
		}
		PreviousDelta = Finish.BladeRoughnessDelta;
		TestTrue(*FString::Printf(TEXT("N%d linear engraving highlight"), Level), FMath::IsNearlyEqual(Finish.EngravingHighlight, 1.f + .75f * (Level - 1) / 4.f, 2.e-7f));
		TestEqual(*FString::Printf(TEXT("N%d linear gold amount"), Level), Finish.EngravingGoldAmount, (Level - 1) / 4.f);
		TestEqual(TEXT("Band identity preserved"), Finish.FinishId, Band.FinishId);
		TestTrue(TEXT("Global finish is neutral"), Finish.RoughnessScale == 1.f && Finish.NormalScale == 1.f && Finish.Tint == FLinearColor::White);
		TestTrue(TEXT("Deterministic resolution"), Finish == Catalogue->ResolveEffectiveFinish(Profile, Level));
	}
	TestTrue(TEXT("N0 cannot acquire localized finish"), Catalogue->ResolveEffectiveFinish(Profile, 0).ProgressionMaterial.IsNull());
	TestTrue(TEXT("N6 cannot acquire localized finish"), Catalogue->ResolveEffectiveFinish(Profile, 6).ProgressionMaterial.IsNull());
	const FGridWeaponFinish F2 = Catalogue->ResolveEffectiveFinish(Profile, 2);
	const FGridWeaponFinish F3 = Catalogue->ResolveEffectiveFinish(Profile, 3);
	TestTrue(TEXT("Same band different effective finish"), F2.FinishId == F3.FinishId && !(F2 == F3));
	auto* A = NewObject<UStaticMeshComponent>();
	auto* B = NewObject<UStaticMeshComponent>();
	TArray<TObjectPtr<UMaterialInstanceDynamic>> AMaterials, BMaterials;
	FGridItemMeshPresentation::SetMesh(A, Mesh, F2, AMaterials);
	FGridItemMeshPresentation::SetMesh(B, Mesh, F3, BMaterials);
	const int32 Slot = A->GetMaterialIndex(Profile.ProgressionMaterialSlot);
	if (!TestTrue(TEXT("Authored slot exists"), Slot >= 0))
	{
		return false;
	}
	auto* AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	auto* BMID = Cast<UMaterialInstanceDynamic>(B->GetMaterial(Slot));
	if (!TestNotNull(TEXT("N2 MID"), AMID) || !TestNotNull(TEXT("N3 MID"), BMID))
	{
		return false;
	}
	TestTrue(TEXT("Independent MIDs"), AMID != BMID);
	TestEqual(TEXT("N2 effective delta"), AMID->K2_GetScalarParameterValue(Delta), F2.BladeRoughnessDelta);
	TestEqual(TEXT("N3 effective delta"), BMID->K2_GetScalarParameterValue(Delta), F3.BladeRoughnessDelta);
	TestEqual(TEXT("N2 engraving"), AMID->K2_GetScalarParameterValue(Engraving), F2.EngravingHighlight);
	TestEqual(TEXT("N3 engraving"), BMID->K2_GetScalarParameterValue(Engraving), F3.EngravingHighlight);
	TestEqual(TEXT("N2 gold"), AMID->K2_GetScalarParameterValue(Gold), .25f);
	TestEqual(TEXT("N3 gold"), BMID->K2_GetScalarParameterValue(Gold), .5f);
	FGridItemMeshPresentation::SetMesh(A, Mesh, F3, AMaterials);
	AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Same-band update MID"), AMID))
	{
		return false;
	}
	TestEqual(TEXT("Same-band update"), AMID->K2_GetScalarParameterValue(Delta), F3.BladeRoughnessDelta);
	AMID->SetScalarParameterValue(Delta, .5f);
	TestEqual(TEXT("Neighbor unchanged"), BMID->K2_GetScalarParameterValue(Delta), F3.BladeRoughnessDelta);
	AMID->SetScalarParameterValue(Engraving, 2.f);
	TestEqual(TEXT("Neighbor engraving unchanged"), BMID->K2_GetScalarParameterValue(Engraving), F3.EngravingHighlight);
	AMID->SetScalarParameterValue(Gold, 1.f);
	TestEqual(TEXT("Neighbor gold unchanged"), BMID->K2_GetScalarParameterValue(Gold), F3.EngravingGoldAmount);
	FGridWeaponVisual EngravingOnly = Profile;
	EngravingOnly.BladeRoughnessDeltaN5 = 0.f;
	EngravingOnly.EngravingGoldAmountN5 = 0.f;
	const FGridWeaponFinish E2 = Catalogue->ResolveEffectiveFinish(EngravingOnly, 2);
	const FGridWeaponFinish E3 = Catalogue->ResolveEffectiveFinish(EngravingOnly, 3);
	TestTrue(TEXT("Engraving alone changes effective finish within band"), E2.FinishId == E3.FinishId && !(E2 == E3));
	FGridItemMeshPresentation::SetMesh(A, Mesh, E2, AMaterials);
	AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Engraving-only MID"), AMID))
	{
		return false;
	}
	TestEqual(TEXT("Engraving-only leaves roughness neutral"), AMID->K2_GetScalarParameterValue(Delta), 0.f);
	TestEqual(TEXT("Engraving-only applies highlight"), AMID->K2_GetScalarParameterValue(Engraving), E2.EngravingHighlight);
	TestEqual(TEXT("Engraving-only clears gold"), AMID->K2_GetScalarParameterValue(Gold), 0.f);
	FGridWeaponVisual BladeOnly = Profile;
	BladeOnly.EngravingHighlightN5 = 1.f;
	BladeOnly.EngravingGoldAmountN5 = 0.f;
	FGridItemMeshPresentation::SetMesh(A, Mesh, Catalogue->ResolveEffectiveFinish(BladeOnly, 2), AMaterials);
	AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Blade-only MID"), AMID))
	{
		return false;
	}
	TestEqual(TEXT("Blade-only leaves engraving neutral"), AMID->K2_GetScalarParameterValue(Engraving), 1.f);
	TestEqual(TEXT("Blade-only applies roughness"), AMID->K2_GetScalarParameterValue(Delta), F2.BladeRoughnessDelta);
	TestEqual(TEXT("Blade-only leaves gold neutral"), AMID->K2_GetScalarParameterValue(Gold), 0.f);
	FGridWeaponVisual GoldOnly = Neutral;
	GoldOnly.EngravingGoldAmountN5 = 1.f;
	const FGridWeaponFinish G2 = Catalogue->ResolveEffectiveFinish(GoldOnly, 2);
	const FGridWeaponFinish G3 = Catalogue->ResolveEffectiveFinish(GoldOnly, 3);
	TestTrue(TEXT("Gold alone changes effective finish"), G2.FinishId == G3.FinishId && !(G2 == G3));
	FGridItemMeshPresentation::SetMesh(A, Mesh, G2, AMaterials);
	AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Gold-only MID"), AMID))
	{
		return false;
	}
	TestEqual(TEXT("Gold-only applies amount"), AMID->K2_GetScalarParameterValue(Gold), .25f);
	TestEqual(TEXT("Gold-only roughness neutral"), AMID->K2_GetScalarParameterValue(Delta), 0.f);
	TestEqual(TEXT("Gold-only engraving neutral"), AMID->K2_GetScalarParameterValue(Engraving), 1.f);
	FGridItemMeshPresentation::SetMesh(A, Mesh, Catalogue->ResolveEffectiveFinish(Profile, 1), AMaterials);
	TestEqual(TEXT("N1 restores original slot"), A->GetMaterial(Slot), Mesh->GetMaterial(Slot));
	A->SetMaterial(Slot, Material);
	FGridItemMeshPresentation::SetMesh(A, Mesh, F2, AMaterials);
	TestEqual(TEXT("Explicit external override preserved"), A->GetMaterial(Slot), Material);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentPhysicalPrestige, "Grimrock.RPG.ARMEMENT.Aura01.ProjectionAndLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentPhysicalPrestige::RunTest(const FString&)
{
	const FName Sword = TEXT("Weapon_StraightSword_01");
	const FGridCanonicalRegistryFixture Production;
	if (!TestTrue(TEXT("Production registry"), Production.bReady)) return false;
	TArray<FName> Ids;
	Production.Registry->GetItemIds(Ids);
	for (FName Id : Ids)
	{
		FGridResolvedItem Resolved;
		int32 Level = INDEX_NONE;
		if (!Production.Registry->TryGetDefaultItemLevel(Id, Level)) continue;
		for (int32 PhysicalLevel = Level > 0 ? 1 : 0; PhysicalLevel <= (Level > 0 ? 5 : 0); ++PhysicalLevel)
		{
			if (!TestTrue(*FString::Printf(TEXT("Canonical %s N%d resolves"), *Id.ToString(), PhysicalLevel),
				Production.Resolve(Id, PhysicalLevel, Resolved))) continue;
			TestEqual(TEXT("Only ARM014 has an active prestige endpoint"), Resolved.PhysicalPrestige.StrengthN5, Id == Sword ? 1.f : 0.f);
			TestEqual(TEXT("Only ARM014 has a prestige system"), !Resolved.PhysicalPrestige.System.IsNull(), Id == Sword);
			int32 PrestigeCount = 0;
			for (const auto& Effect : Resolved.VisualEffects.Effects)
			{
				if (!Effect.IsPhysicalPrestige()) continue;
				++PrestigeCount;
				TestEqual(TEXT("Canonical prestige strength"), Effect.PrestigeStrength, GridItemLevel::Progress(PhysicalLevel));
			}
			TestEqual(TEXT("Canonical prestige only ARM014 N2-N5"), PrestigeCount, Id == Sword && PhysicalLevel > 1 ? 1 : 0);
		}
	}
	FGridResolvedItem Pilot;
	if (!TestTrue(TEXT("ARM014 resolves"), Production.Resolve(Sword, 5, Pilot))) return false;
	UNiagaraSystem* System = Pilot.PhysicalPrestige.System.LoadSynchronous();
	if (!TestNotNull(TEXT("Native prestige system"), System)) return false;
	const FNiagaraVariable Parameter(FNiagaraTypeDefinition::GetFloatDef(), FGridItemNiagaraEffectConfig::PrestigeParameter());
	TestTrue(TEXT("Native system exposes required parameter"), System->GetExposedParameters().IndexOf(Parameter) != INDEX_NONE);

	FGridWeaponPrestige Invalid = Pilot.PhysicalPrestige;
	Invalid.StrengthN5 = 1.1f;
	TestFalse(TEXT("Out of range endpoint rejected"), Invalid.IsValid());
	Invalid.StrengthN5 = 1.f;
	Invalid.System.Reset();
	TestFalse(TEXT("Positive unconfigured endpoint rejected"), Invalid.IsValid());

	FGridCanonicalWeightTestWorld World({}, [](UGridItemSystemAsset& Root)
	{
		Root.WeaponVisualCatalogue = DuplicateObject<UGridWeaponVisualCatalogueAsset>(Root.WeaponVisualCatalogue, &Root);
		for (auto& Profile : Root.WeaponVisualCatalogue->VisualProfiles)
			if (Profile.VisualId == TEXT("VIS_StraightSword_01"))
				Profile.PhysicalPrestige.StrengthN5 = .8f;
	});
	if (!TestTrue(TEXT("Isolated active catalogue"), World.Scope.Registry && World.Scope.Registry->IsConfigured())) return false;
	for (int32 Level = 1; Level <= 5; ++Level)
	{
		FGridResolvedItem View;
		if (!TestTrue(TEXT("Isolated level resolves"), World.Scope.Registry->ResolveItem(Sword, Level, View))) continue;
		TestEqual(TEXT("Level interpolation"), View.PhysicalPrestige.ResolveStrength(Level), .8f * GridItemLevel::Progress(Level));
		if (TestEqual(TEXT("N1 absent, other levels one effect"), View.VisualEffects.Effects.Num(), Level == 1 ? 0 : 1) && Level > 1)
			TestEqual(TEXT("Resolved Niagara strength"), View.VisualEffects.Effects[0].PrestigeStrength, .8f * GridItemLevel::Progress(Level));
	}
	FGridItemInstance Item;
	Item.ItemDefinitionId = Sword;
	Item.ItemLevel = 5;
	Item.RuntimeObjectId = FGuid::NewGuid();
	AGridItemActor* Actor = World.World->SpawnActor<AGridItemActor>();
	AGridItemActor* Other = World.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("First world actor"), Actor) || !TestNotNull(TEXT("Second world actor"), Other)) return false;
	if (!TestTrue(TEXT("First actor resolves"), Actor->InitializeFromItemInstance(Item, World.Scope.Registry))) return false;
	Item.RuntimeObjectId = FGuid::NewGuid();
	Item.ItemLevel = 2;
	if (!TestTrue(TEXT("Second actor resolves"), Other->InitializeFromItemInstance(Item, World.Scope.Registry))) return false;
	UNiagaraComponent* A = Actor->VisualEffectsComponent->GetEffectComponent(0);
	UNiagaraComponent* B = Other->VisualEffectsComponent->GetEffectComponent(0);
	if (!TestNotNull(TEXT("N5 effect component"), A) || !TestNotNull(TEXT("N2 effect component"), B)) return false;
	TestTrue(TEXT("Direct attachment for mesh DI"), A->GetAttachParent() == Actor->MeshComponent);
	TestTrue(TEXT("Instances independent"), A != B);
	TestEqual(TEXT("N5 parameter"), A->GetOverrideParameters().GetParameterValue<float>(Parameter), .8f);
	TestEqual(TEXT("N2 parameter"), B->GetOverrideParameters().GetParameterValue<float>(Parameter), .2f);
	Item.ItemLevel = 4;
	TestTrue(TEXT("Level refresh succeeds"), Other->ApplyResolvedWorldVisual(Item));
	TestTrue(TEXT("Component reused"), Other->VisualEffectsComponent->GetEffectComponent(0) == B);
	TestEqual(TEXT("N4 refresh changes parameter"), B->GetOverrideParameters().GetParameterValue<float>(Parameter), .6f);
	TestEqual(TEXT("Other instance unchanged"), A->GetOverrideParameters().GetParameterValue<float>(Parameter), .8f);
	Other->OnRemovedFromWorld();
	TestFalse(TEXT("Removal hides direct attachment"), B->IsVisible());
	Other->OnPlacedInWorld();
	TestTrue(TEXT("Placement restores direct attachment"), B->IsVisible());
	Item.ItemLevel = 1;
	TestTrue(TEXT("N1 refresh succeeds"), Other->ApplyResolvedWorldVisual(Item));
	TestEqual(TEXT("N1 removes component config"), Other->VisualEffectsComponent->GetConfiguredEffectCount(), 0);
	TestNull(TEXT("N1 removes component"), Other->VisualEffectsComponent->GetEffectComponent(0));
	return !HasAnyErrors();
}

#endif
