#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../EditorTools/Inspection/GridItemWorkshopSession.h"
#include "../EditorTools/Inspection/GridItemWorkshopReport.h"
#include "ARMEMENT/GridWeaponPipelineManifest.h"
#include "Runtime/Items/GridItemDefinitionAsset.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopPreflightTest, "Grimrock.Editor.Items.Inspection.Preflight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopPreflightTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Canonical registry"), Session.Rebuild()))
		return false;
	const auto* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestNotNull(TEXT("Native root"), Root))
		return false;
	const bool bRootDirty = Root->GetOutermost()->IsDirty();
	TArray<FGridWeaponPipelineRow> Rows;
	FString Error;
	if (!TestTrue(TEXT("Read production manifest"), FGridWeaponPipelineManifest::Load(FGridWeaponPipelineManifest::DefaultFile(), Rows, Error)))
		return false;
	TestEqual(TEXT("22 official entries"), Rows.Num(), 22);
	for (const auto& Row : Rows)
	{
		const FName Id(*Row.ItemDefinitionId);
		const UGridItemDefinitionAsset* Definition = nullptr;
		for (const auto& Candidate : Root->ItemDefinitions)
			if (Candidate && Candidate->ItemId == Id)
			{
				Definition = Candidate;
				break;
			}
		if (!TestNotNull(*Row.ItemDefinitionId, Definition))
			continue;
		TestEqual(TEXT("Manifest points to native definition"), Row.ItemPath, FSoftObjectPath(Definition).ToString());
		if (!TestTrue(TEXT("Select official ARM"), Session.Select(Id)))
			continue;
		TestTrue(TEXT("Select N1"), Session.SelectLevel(1));
		FGridWorkshopReport Report;
		Session.AppendPreflight(Report);
		TestTrue(TEXT("Exact level coverage"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter == TEXT("Couverture") && R.Source == TEXT("5/5 niveaux résolus");
				}));
		for (int32 N = 1; N <= 5; ++N)
		{
			const FString Group = FString::Printf(TEXT("Préflight / N%d"), N);
			TestTrue(TEXT("Each level has media routing"),
				Report.Rows.ContainsByPredicate(
					[&](const auto& R)
					{
						return R.Group == Group + TEXT(" / Routage") && R.Parameter == TEXT("Mains sources natives");
					}));
			TestTrue(TEXT("Each level has resolved finish"),
				Report.Rows.ContainsByPredicate(
					[&](const auto& R)
					{
						return R.Group == Group && R.Parameter == TEXT("Finition résolue");
					}));
		}
		TestTrue(TEXT("No proposed values in preflight"),
			!Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return !R.Proposed.IsEmpty();
				}));
		TestTrue(TEXT("Native path reconciled"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter == TEXT("Manifeste / ItemPath") && R.Observation == TEXT("Conforme à la définition native");
				}));
		if (Row.IsPassive())
			TestTrue(TEXT("Passive item has no fabricated action"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Group == TEXT("Préflight / N1") && R.Parameter == TEXT("Actions liées") && R.Source == TEXT("0");
					}));
		if (Row.ArchetypeId == TEXT("ARM014") || Row.ArchetypeId == TEXT("ARM015"))
		{
			TestTrue(TEXT("Native endpoint distinct from level projection"), Report.Markdown().Contains(TEXT("GuardFinishN5")));
			TestTrue(TEXT("Geometry measured"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Parameter == TEXT("Dimensions locales XYZ (cm)");
					}));
			TestTrue(TEXT("All actual media variants covered"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Parameter == TEXT("Audio / variante 1");
					}));
			TestTrue(TEXT("Validated reference remains accepted"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Parameter == TEXT("Registre artistique") && R.Source == TEXT("Accepted");
					}));
			TestTrue(TEXT("Shared source audit present"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Group == TEXT("Préflight / Partages directs");
					}));
			TestTrue(TEXT("Unavailable media types are explicit"),
				Report.Rows.ContainsByPredicate(
					[](const auto& R)
					{
						return R.Parameter == TEXT("Niagara / propriété") && R.Source == TEXT("Non applicable");
					}));
			TestTrue(TEXT("Select N5"), Session.SelectLevel(5));
			FGridWorkshopReport Other;
			Session.AppendPreflight(Other);
			TestTrue(TEXT("Preflight independent of level selection"), Report.Csv() == Other.Csv());
			TestEqual(TEXT("Preflight preserves selection"), Session.GetSelectedLevel(), 5);
		}
	}
	TestEqual(TEXT("Root dirtiness unchanged"), Root->GetOutermost()->IsDirty(), bRootDirty);
	TestTrue(TEXT("Select non-ARM"), Session.Select(TEXT("Stone")));
	FGridWorkshopReport Other;
	Session.AppendPreflight(Other);
	TestEqual(TEXT("No artificial level for non-ARM"), Other.Rows.Num(), 1);
	return !HasAnyErrors();
}
#endif
