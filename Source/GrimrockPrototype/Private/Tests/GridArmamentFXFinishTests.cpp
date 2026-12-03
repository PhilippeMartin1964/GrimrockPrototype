#if WITH_DEV_AUTOMATION_TESTS

#include "GridCanonicalWeightTestWorld.h"
#include "Misc/AutomationTest.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Runtime/Inspection/GridItemMeshPresentation.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraSystem.h"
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
		for (int32 Level = 1; Level <= 20; ++Level)
		{
			if (TestTrue(TEXT("A physical level resolves"), Fixture.Resolve(Item, Level, ItemProfile)))
			{
				TestEqual(TEXT("The level selects the authored finish"), ItemProfile.WeaponFinish.FinishId, Names[(Level - 1) / 4]);
			}
		}
		TestFalse(TEXT("An armament at N0 never acquires a finish"), Fixture.Registry->ResolveItem(Item, 0, ItemProfile));
	}
	TestEqual(TEXT("All materialized armaments use five bands"), Armaments, 22);

	FGridItemInstance First;
	First.ItemDefinitionId = TEXT("Weapon_StraightSword_01");
	First.RuntimeObjectId = FGuid::NewGuid();
	First.Quantity = 1;
	First.ItemLevel = 5;
	FGridItemInstance Second = First;
	Second.RuntimeObjectId = FGuid::NewGuid();
	Second.ItemLevel = 17;
	auto* FirstActor = NewObject<AGridItemActor>();
	auto* SecondActor = NewObject<AGridItemActor>();
	if (!TestTrue(TEXT("Two physical swords initialize independently"),
			FirstActor->InitializeFromItemInstance(First, Fixture.Registry.Get()) && SecondActor->InitializeFromItemInstance(Second, Fixture.Registry.Get())))
	{
		return false;
	}
	TestEqual(TEXT("Both finishes use the same mesh"), FirstActor->MeshComponent->GetStaticMesh(), SecondActor->MeshComponent->GetStaticMesh());
	auto* FirstMaterial = Cast<UMaterialInstanceDynamic>(FirstActor->MeshComponent->GetMaterial(0));
	auto* SecondMaterial = Cast<UMaterialInstanceDynamic>(SecondActor->MeshComponent->GetMaterial(0));
	if (!TestNotNull(TEXT("N5 material instance"), FirstMaterial) || !TestNotNull(TEXT("N17 material instance"), SecondMaterial))
	{
		return false;
	}
	FGridResolvedItem SwordFinish;
	if (!TestTrue(TEXT("Canonical N5 finish resolves"), Fixture.Resolve(First.ItemDefinitionId, 5, SwordFinish)))
	{
		return false;
	}
	if (!SwordFinish.WeaponFinish.ProgressionMaterial.IsNull())
	{
		const FName Delta(TEXT("Blade_RoughnessDelta"));
		const float SecondDelta = SecondMaterial->K2_GetScalarParameterValue(Delta);
		TestNotEqual(TEXT("The two levels have distinct blade roughness"), FirstMaterial->K2_GetScalarParameterValue(Delta), SecondDelta);
		FirstMaterial->SetScalarParameterValue(Delta, 0.5f);
		TestEqual(TEXT("Editing one actor leaves the other material untouched"), SecondMaterial->K2_GetScalarParameterValue(Delta), SecondDelta);
	}
	else
	{
		const FName Tint(TEXT("BaseColorTint"));
		const FLinearColor SecondTint = SecondMaterial->K2_GetVectorParameterValue(Tint);
		TestNotEqual(TEXT("The two levels have distinct tint"), FirstMaterial->K2_GetVectorParameterValue(Tint), SecondTint);
		FirstMaterial->SetVectorParameterValue(Tint, FLinearColor::Blue);
		TestEqual(TEXT("Editing one actor leaves the other material untouched"), SecondMaterial->K2_GetVectorParameterValue(Tint), SecondTint);
	}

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
		if (TestTrue(TEXT("Both finish levels resolve"), Fixture.Resolve(Catalyst, 16, Magistral) && Fixture.Resolve(Catalyst, 17, Mythic)))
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
	First.ItemLevel = 16;
	Second.ItemDefinitionId = First.ItemDefinitionId;
	Second.ItemLevel = 17;
	FGridCanonicalWeightTestWorld EffectWorld({});
	if (!TestNotNull(TEXT("World for persistent Niagara components"), EffectWorld.World))
	{
		return false;
	}
	AGridItemActor* MagistralWand = EffectWorld.World->SpawnActor<AGridItemActor>();
	AGridItemActor* MythicWand = EffectWorld.World->SpawnActor<AGridItemActor>();
	if (!TestNotNull(TEXT("Live N16 actor"), MagistralWand) || !TestNotNull(TEXT("Live N17 actor"), MythicWand))
	{
		return false;
	}
	if (TestTrue(TEXT("Two physical wands initialize independently"),
			MagistralWand->InitializeFromItemInstance(First, Fixture.Registry.Get()) && MythicWand->InitializeFromItemInstance(Second, Fixture.Registry.Get())))
	{
		TestEqual(TEXT("N16 never has the glint"), MagistralWand->VisualEffectsComponent->GetConfiguredEffectCount(), 0);
		TestEqual(TEXT("N17 glint is instance-local"), MythicWand->VisualEffectsComponent->GetConfiguredEffectCount(), 1);
		Second.ItemLevel = 16;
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
	Profile.BladeRoughnessDeltaN20 = -.3f;
	Profile.EngravingHighlightN20 = 1.75f;
	TestTrue(TEXT("Complete configuration is valid"), Profile.IsLocalizedProgressionValid());
	FGridWeaponVisual Invalid = Profile;
	Invalid.ProgressionMaterialSlot = NAME_None;
	TestFalse(TEXT("Missing slot is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = FGridWeaponVisual();
	Invalid.BladeRoughnessDeltaN20 = -.3f;
	TestFalse(TEXT("Offset without material is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = Profile;
	Invalid.BladeRoughnessDeltaN20 = -.6f;
	TestFalse(TEXT("Negative out-of-range delta is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid.BladeRoughnessDeltaN20 = .6f;
	TestFalse(TEXT("Positive out-of-range delta is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = Profile;
	Invalid.EngravingHighlightN20 = 0.9f;
	TestFalse(TEXT("Engraving below range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid.EngravingHighlightN20 = 2.1f;
	TestFalse(TEXT("Engraving above range is invalid"), Invalid.IsLocalizedProgressionValid());
	Invalid = FGridWeaponVisual();
	Invalid.EngravingHighlightN20 = 1.75f;
	TestFalse(TEXT("Engraving without material is invalid"), Invalid.IsLocalizedProgressionValid());
	FGridWeaponVisual Neutral = Profile;
	Neutral.BladeRoughnessDeltaN20 = 0.f;
	Neutral.EngravingHighlightN20 = 1.f;
	TestTrue(TEXT("Zero endpoint is valid"), Neutral.IsLocalizedProgressionValid());
	TestEqual(TEXT("Zero endpoint stays neutral at N20"), Catalogue->ResolveEffectiveFinish(Neutral, 20).BladeRoughnessDelta, 0.f);
	TestEqual(TEXT("N1 exact neutral endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 1).BladeRoughnessDelta, 0.f);
	TestEqual(TEXT("N20 exact authored endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 20).BladeRoughnessDelta, -.3f);
	TestEqual(TEXT("N1 engraving neutral"), Catalogue->ResolveEffectiveFinish(Profile, 1).EngravingHighlight, 1.f);
	TestEqual(TEXT("N20 engraving endpoint"), Catalogue->ResolveEffectiveFinish(Profile, 20).EngravingHighlight, 1.75f);
	FGridWeaponVisual Positive = Profile;
	Positive.BladeRoughnessDeltaN20 = .5f;
	TestTrue(TEXT("Positive boundary is valid"), Positive.IsLocalizedProgressionValid());
	TestEqual(TEXT("Positive endpoint"), Catalogue->ResolveEffectiveFinish(Positive, 20).BladeRoughnessDelta, .5f);
	// Equivalent float expressions and consecutive subtraction can differ by a few ULPs.
	constexpr float LinearTolerance = 1.e-7f;
	float PreviousDelta = 0.f;

	for (int32 Level = 1; Level <= 20; ++Level)
	{
		const FGridWeaponFinish Finish = Catalogue->ResolveEffectiveFinish(Profile, Level);
		TestTrue(*FString::Printf(TEXT("N%d linear level offset"), Level), FMath::IsNearlyEqual(Finish.BladeRoughnessDelta, -.3f * (Level - 1) / 19.f, LinearTolerance));
		if (Level > 1)
		{
			TestTrue(*FString::Printf(TEXT("N%d to N%d constant step"), Level - 1, Level), FMath::IsNearlyEqual(Finish.BladeRoughnessDelta - PreviousDelta, -.3f / 19.f, LinearTolerance));
		}
		PreviousDelta = Finish.BladeRoughnessDelta;
		TestTrue(*FString::Printf(TEXT("N%d linear engraving highlight"), Level), FMath::IsNearlyEqual(Finish.EngravingHighlight, 1.f + .75f * (Level - 1) / 19.f, 2.e-7f));
		TestEqual(TEXT("Band identity preserved"), Finish.FinishId, Band.FinishId);
		TestTrue(TEXT("Global finish is neutral"), Finish.RoughnessScale == 1.f && Finish.NormalScale == 1.f && Finish.Tint == FLinearColor::White);
		TestTrue(TEXT("Deterministic resolution"), Finish == Catalogue->ResolveEffectiveFinish(Profile, Level));
	}
	TestTrue(TEXT("N0 cannot acquire localized finish"), Catalogue->ResolveEffectiveFinish(Profile, 0).ProgressionMaterial.IsNull());
	TestTrue(TEXT("N21 cannot acquire localized finish"), Catalogue->ResolveEffectiveFinish(Profile, 21).ProgressionMaterial.IsNull());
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
	FGridWeaponVisual EngravingOnly = Profile;
	EngravingOnly.BladeRoughnessDeltaN20 = 0.f;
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
	FGridWeaponVisual BladeOnly = Profile;
	BladeOnly.EngravingHighlightN20 = 1.f;
	FGridItemMeshPresentation::SetMesh(A, Mesh, Catalogue->ResolveEffectiveFinish(BladeOnly, 2), AMaterials);
	AMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Blade-only MID"), AMID))
	{
		return false;
	}
	TestEqual(TEXT("Blade-only leaves engraving neutral"), AMID->K2_GetScalarParameterValue(Engraving), 1.f);
	TestEqual(TEXT("Blade-only applies roughness"), AMID->K2_GetScalarParameterValue(Delta), F2.BladeRoughnessDelta);
	FGridItemMeshPresentation::SetMesh(A, Mesh, Catalogue->ResolveEffectiveFinish(Profile, 1), AMaterials);
	TestEqual(TEXT("N1 restores original slot"), A->GetMaterial(Slot), Mesh->GetMaterial(Slot));
	A->SetMaterial(Slot, Material);
	FGridItemMeshPresentation::SetMesh(A, Mesh, F2, AMaterials);
	TestEqual(TEXT("Explicit external override preserved"), A->GetMaterial(Slot), Material);
	return !HasAnyErrors();
}

#endif
