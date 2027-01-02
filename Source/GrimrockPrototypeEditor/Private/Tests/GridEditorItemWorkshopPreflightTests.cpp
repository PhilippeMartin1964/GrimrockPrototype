#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../EditorTools/Inspection/GridItemWorkshopSession.h"
#include "../EditorTools/Inspection/GridItemWorkshopReport.h"
#include "../EditorTools/Inspection/GridWorkshopArtProgress.h"
#include "../EditorTools/Inspection/GridWorkshopRecipe.h"
#include "Misc/FileHelper.h"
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
	FGridWorkshopArtProgress Progress;
	if (!TestTrue(TEXT("Read saved art registry"), Progress.Reload(Error)))
		return false;
	FString RegistryBefore;
	TestTrue(TEXT("Read saved bytes"), FFileHelper::LoadFileToString(RegistryBefore, *FGridWorkshopArtProgress::DefaultFile()));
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
		const auto* Record = Progress.Find(FName(*Row.ArchetypeId));
		const auto Find = [&](const FString& Group, const FString& Parameter) -> const FGridWorkshopReport::FRow*
		{
			return Report.Rows.FindByPredicate(
				[&](const auto& R)
				{
					return R.Group == Group && R.Parameter == Parameter;
				});
		};
		TestTrue(TEXT("Compact receipt generated"), Report.HasRecipe());
		const auto* Coverage = Find(TEXT("Recette / Synthèse"), TEXT("Couverture native"));
		TestTrue(TEXT("Recipe covers all native levels"), Coverage && Coverage->Source == TEXT("5/5"));
		int32 CriteriaCount = 0;
		for (const auto& R : Report.Rows)
			if (R.Group == TEXT("Recette / Contrôles du registre"))
				++CriteriaCount;
		TestEqual(TEXT("Exactly existing registry criteria"), CriteriaCount, FGridArtRecord::CheckCount);
		if (TestNotNull(TEXT("Saved art record"), Record))
		{
			for (int32 I = 0; I < FGridArtRecord::CheckCount; ++I)
			{
				const auto* Criterion = Find(TEXT("Recette / Contrôles du registre"), FGridArtRecord::CheckName(I));
				TestTrue(TEXT("Saved token unchanged, no new result"),
					Criterion && Criterion->Source == FGridArtRecord::Token(Record->Checks[I]) && Criterion->Proposed.IsEmpty() &&
						Criterion->Observation.Contains(TEXT("____")));
			}
			const auto* Decision = Find(TEXT("Recette / Synthèse"), TEXT("Décision enregistrée"));
			TestTrue(TEXT("Historical decision preserved"), Decision && Decision->Source == (Record->bAccepted ? TEXT("Accepted") : TEXT("Pending")));
		}
		const FString Recipe = Report.RecipeMarkdown(TEXT("Workshop_fixture.md"));
		TestTrue(TEXT("Companion names exact report"), Recipe.Contains(TEXT("Workshop_fixture.md")));
		TestFalse(TEXT("Compact receipt excludes verbose source audit"), Recipe.Contains(TEXT("Préflight / Partages directs")));
		for (int32 N = 1; N <= 5; ++N)
		{
			const FString RecipeGroup = FString::Printf(TEXT("Recette / N%d"), N);
			const auto* Resolved = Find(RecipeGroup, TEXT("Résolution native"));
			TestTrue(TEXT("Native level resolved in recipe"), Resolved && Resolved->Source == TEXT("Résolu"));
			const auto* Strike = Find(RecipeGroup, TEXT("Frappe"));
			const auto* Projectile = Find(RecipeGroup, TEXT("Projectile"));
			const auto* Defense = Find(RecipeGroup, TEXT("Défense"));
			if (Row.IsPassive())
				TestTrue(TEXT("Passive has no fabricated attack"),
					Strike && Strike->Source == TEXT("Aucun scénario relevé") && Projectile && Projectile->Source == TEXT("Aucun scénario relevé"));
			if (Row.ArchetypeId == TEXT("ARM045"))
				TestTrue(TEXT("Bow receipt features ammunition, not bow"), Projectile && Projectile->Source.Contains(TEXT("Item_Arrows_01 / N0")));
			if (Row.ArchetypeId == TEXT("ARM070"))
				TestTrue(TEXT("Focus has preview-only defense"), Defense && Defense->Source.Contains(TEXT("audition sans réserve")));
			if (Row.ArchetypeId == TEXT("ARM075"))
				TestTrue(TEXT("Shield has block scenario"), Defense && Defense->Source.Contains(TEXT("Block")));
			if (Row.ArchetypeId == TEXT("ARM015"))
				TestTrue(TEXT("Sword has actual strike"), Strike && Strike->Source.Contains(TEXT("Attack_LongSword_01")));
		}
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
	TestFalse(TEXT("No recipe for non-ARM"), Other.HasRecipe());
	TestTrue(TEXT("No compact file for non-ARM"), Other.RecipeMarkdown(TEXT("none.md")).IsEmpty());
	FString RegistryAfter;
	TestTrue(TEXT("Read saved bytes after recipes"), FFileHelper::LoadFileToString(RegistryAfter, *FGridWorkshopArtProgress::DefaultFile()));
	TestEqual(TEXT("Recipe generation never changes saved registry"), RegistryAfter, RegistryBefore);
	return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorArmamentRecipeProductionTest, "Grimrock.Editor.Items.Inspection.RecipeProduction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorArmamentRecipeProductionTest::RunTest(const FString&)
{
	TArray<FGridWorkshopRecipeLevel> Levels;
	Levels.AddDefaulted_GetRef().Level = 1;
	FGridWorkshopReport Report;
	GridWorkshopRecipe::Append(Report, Levels, nullptr, false);
	const auto Find = [&](const FGridWorkshopReport& R, const FString& Group, const FString& Parameter)
	{
		return R.Rows.FindByPredicate(
			[&](const auto& Row)
			{
				return Row.Group == Group && Row.Parameter == Parameter;
			});
	};
	const auto* Coverage = Find(Report, TEXT("Recette / Synthèse"), TEXT("Couverture native"));
	TestTrue(TEXT("No invented level"), Coverage && Coverage->Source == TEXT("0/5"));
	const auto* Gaps = Find(Report, TEXT("Recette / Synthèse"), TEXT("Périmètre non couvert"));
	TestTrue(TEXT("Unresolved scope visible"), Gaps && Gaps->Source == TEXT("À examiner"));
	for (int32 I = 0; I < FGridArtRecord::CheckCount; ++I)
	{
		const auto* Row = Find(Report, TEXT("Recette / Contrôles du registre"), FGridArtRecord::CheckName(I));
		TestTrue(TEXT("Missing record is neither validated nor exempted"), Row && Row->Source == TEXT("Non disponible") && Row->Proposed.IsEmpty());
	}
	FGridArtRecord Historic;
	Historic.bAccepted = true;
	Historic.Checks[3] = EGridArtCheck::NotApplicable;
	Historic.Evidence = TEXT("Existing evidence");
	FGridWorkshopReport WithHistory;
	GridWorkshopRecipe::Append(WithHistory, Levels, &Historic, false);
	const auto* Decision = Find(WithHistory, TEXT("Recette / Synthèse"), TEXT("Décision enregistrée"));
	const auto* Audio = Find(WithHistory, TEXT("Recette / Contrôles du registre"), TEXT("Audio"));
	TestTrue(TEXT("Historic acceptance distinct from unresolved data"), Decision && Decision->Source == TEXT("Accepted"));
	TestTrue(TEXT("Historic exemption remains an observation"), Audio && Audio->Source == FGridArtRecord::Token(EGridArtCheck::NotApplicable));
	TestTrue(TEXT("Historic record untouched"),
		Historic.bAccepted && Historic.Evidence == TEXT("Existing evidence") && Historic.Checks[3] == EGridArtCheck::NotApplicable);
	return !HasAnyErrors();
}
#endif
