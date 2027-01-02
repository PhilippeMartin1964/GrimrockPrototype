#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../EditorTools/Inspection/GridItemWorkshopSession.h"
#include "../EditorTools/Inspection/GridItemWorkshopReport.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Runtime/Inspection/GridItemMeshPresentation.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorArmamentGeometryProductionTest, "Grimrock.Editor.Items.Inspection.Preflight.GeometryProduction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorArmamentGeometryProductionTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Canonical registry"), Session.Rebuild()))
		return false;
	const auto* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestNotNull(TEXT("Canonical visual catalogue"), Root ? Root->WeaponVisualCatalogue.Get() : nullptr))
		return false;
	const auto* Visuals = Root->WeaponVisualCatalogue.Get();
	const bool bCatalogueDirty = Visuals->GetOutermost()->IsDirty();
	TArray<FString> Before;
	for (const auto& Visual : Visuals->VisualProfiles)
	{
		FString Snapshot;
		FGridWeaponVisual::StaticStruct()->ExportText(Snapshot, &Visual, nullptr, nullptr, PPF_None, nullptr);
		Before.Add(MoveTemp(Snapshot));
	}
	for (FName ItemId : { FName(TEXT("Weapon_StraightSword_01")), FName(TEXT("Weapon_LongSword_01")), FName(TEXT("Weapon_Mace_01")) })
	{
		if (!TestTrue(TEXT("Select native mesh N1"), Session.Select(ItemId) && Session.SelectLevel(1)))
			continue;
		const FGridItemInspectionView N1 = Session.GetView();
		UStaticMesh* Mesh = N1.Item.WorldMesh.LoadSynchronous();
		if (!TestNotNull(TEXT("Native source mesh"), Mesh))
			continue;
		const bool bMeshDirty = Mesh->GetOutermost()->IsDirty();
		FGridWorkshopReport Report;
		Session.AppendPreflight(Report, true);
		TSharedPtr<FJsonObject> Json;
		if (!TestTrue(TEXT("UV0 sidecar parses"), FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Report.MaskSourceJson), Json) && Json.IsValid()))
			continue;
		TestEqual(TEXT("UV0 schema"), Json->GetStringField(TEXT("schema")), FString(TEXT("GrimrockArmamentUV0.v1")));
		TestEqual(TEXT("Sidecar mesh identity"), Json->GetStringField(TEXT("mesh")), Mesh->GetPathName());
		TestEqual(TEXT("UV convention"), Json->GetStringField(TEXT("uv_origin")), FString(TEXT("top_left")));
		const auto& Triangles = Json->GetArrayField(TEXT("triangles"));
		if (TestTrue(TEXT("Native source triangles available"), !Triangles.IsEmpty()))
		{
			const auto* First = Triangles[0]->AsObject().Get();
			if (TestNotNull(TEXT("Triangle object"), First))
			{
				TestEqual(TEXT("Three source positions"), First->GetArrayField(TEXT("xyz")).Num(), 3);
				TestEqual(TEXT("Three UV0 corners"), First->GetArrayField(TEXT("uv")).Num(), 3);
				TestFalse(TEXT("Imported slot name"), First->GetStringField(TEXT("slot")).IsEmpty());
			}
		}
		TestTrue(TEXT("PBR role settings inventoried"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter.StartsWith(TEXT("PBR / NormalTexture"));
				}));
		if (ItemId == FName(TEXT("Weapon_Mace_01")))
		{
			TestTrue(TEXT("No localized profile is not an invented failure"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Group == TEXT("Préflight / N1") && R.Parameter == TEXT("Progression localisée / profil") && R.Source == TEXT("Non configurée");
					}));
			TestEqual(TEXT("Non-reference mesh dirtiness unchanged"), Mesh->GetOutermost()->IsDirty(), bMeshDirty);
			continue;
		}
		TestTrue(TEXT("Actual reference N1 declared neutral"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter == TEXT("Progression localisée / neutralité N1") && R.Source == TEXT("Neutre");
				}));
		TestTrue(TEXT("PBR parity diagnostic present"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter == TEXT("Parité PBR base/progression") && R.Source.Contains(TEXT("paramètres de base égaux"));
				}));
		TestTrue(TEXT("Select N5"), Session.SelectLevel(5));
		FGridWorkshopReport Other;
		Session.AppendPreflight(Other, true);
		TestTrue(TEXT("UV0 payload deterministic, independent of level"), Report.MaskSourceJson == Other.MaskSourceJson);
		TestTrue(TEXT("Production report deterministic"), Report.Csv() == Other.Csv());
		UMaterialInterface* Source = N1.Item.WeaponFinish.ProgressionMaterial.LoadSynchronous();
		if (!TestNotNull(TEXT("Native progression material"), Source))
			continue;
		const bool bSourceDirty = Source->GetOutermost()->IsDirty();
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
		TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
		FGridItemMeshPresentation::SetMesh(Component, Mesh, N1.Item.WeaponFinish, Materials);
		const int32 Slot = Component->GetMaterialIndex(N1.Item.WeaponFinish.ProgressionMaterialSlot);
		if (!TestTrue(TEXT("Native progression slot"), Mesh->GetStaticMaterials().IsValidIndex(Slot)))
			continue;
		UMaterialInterface* Base = Mesh->GetStaticMaterials()[Slot].MaterialInterface.Get();
		TestTrue(TEXT("N1 exactly original material, no MID"), Component->GetMaterial(Slot) == Base && Materials.IsEmpty());
		for (int32 Level = 2; Level <= 5; ++Level)
		{
			if (!TestTrue(TEXT("Resolve level"), Session.SelectLevel(Level)))
				continue;
			const auto View = Session.GetView();
			FGridItemMeshPresentation::SetMesh(Component, Mesh, View.Item.WeaponFinish, Materials);
			auto* MID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(Slot));
			if (!TestNotNull(TEXT("Active level uses transient MID"), MID))
				continue;
			FGridWorkshopFinishTrial Trial;
			Trial.Begin(View);
			for (int32 I = 0; I < static_cast<int32>(EGridWorkshopFinishField::Count); ++I)
			{
				const auto Field = static_cast<EGridWorkshopFinishField>(I);
				if (Trial.Supports(Field))
					TestEqual(TEXT("Native level value reaches the preview MID"), MID->K2_GetScalarParameterValue(Trial.Parameter(Field)),
						Trial.OriginalValue(Field));
			}
		}
		FGridItemMeshPresentation::SetMesh(Component, Mesh, N1.Item.WeaponFinish, Materials);
		TestTrue(TEXT("N5 -> N1 restores exact original material"), Component->GetMaterial(Slot) == Base && Materials.IsEmpty());
		TestEqual(TEXT("Progression material dirtiness unchanged"), Source->GetOutermost()->IsDirty(), bSourceDirty);
		TestEqual(TEXT("Reference mesh dirtiness unchanged"), Mesh->GetOutermost()->IsDirty(), bMeshDirty);
	}
	TestEqual(TEXT("Visual profile count unchanged"), Visuals->VisualProfiles.Num(), Before.Num());
	for (int32 Index = 0; Index < Before.Num() && Visuals->VisualProfiles.IsValidIndex(Index); ++Index)
	{
		FString After;
		FGridWeaponVisual::StaticStruct()->ExportText(After, &Visuals->VisualProfiles[Index], nullptr, nullptr, PPF_None, nullptr);
		TestTrue(TEXT("All native visual profiles unchanged"), After == Before[Index]);
	}
	TestEqual(TEXT("Visual catalogue dirtiness unchanged"), Visuals->GetOutermost()->IsDirty(), bCatalogueDirty);
	return !HasAnyErrors();
}
#endif
