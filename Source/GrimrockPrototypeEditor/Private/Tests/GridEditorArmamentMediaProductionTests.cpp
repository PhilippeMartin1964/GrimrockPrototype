#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../EditorTools/Inspection/GridItemWorkshopSession.h"
#include "../EditorTools/Inspection/GridItemWorkshopReport.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorArmamentMediaProductionTest, "Grimrock.Editor.Items.Inspection.MediaProduction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorArmamentMediaProductionTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Canonical registry"), Session.Rebuild()))
		return false;
	const auto* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestNotNull(TEXT("Native root"), Root))
		return false;
	const auto* Catalogue = Root->ActionPresentationCatalogue.Get();
	if (!TestNotNull(TEXT("Native presentation catalogue"), Catalogue))
		return false;
	const auto Before = Catalogue->Presentations;
	const auto DefenseBefore = Catalogue->EquipmentDefensePresentations;
	const bool bDirty = Catalogue->GetOutermost()->IsDirty();
	FGridWorkshopReport Report;
	const auto Read = [&](FName Id, int32 Level)
	{
		Report = FGridWorkshopReport();
		if (!TestTrue(TEXT("Select canonical item"), Session.Select(Id)) || !TestTrue(TEXT("Select exact level"), Session.SelectLevel(Level)))
			return false;
		Session.AppendPreflight(Report);
		TestEqual(TEXT("Selection unchanged"), Session.GetSelectedLevel(), Level);
		return true;
	};
	const auto Find = [&](const FString& Group, const TCHAR* Parameter)
	{
		return Report.Rows.FindByPredicate(
			[&](const auto& Row)
			{
				return Row.Group == Group && Row.Parameter == Parameter;
			});
	};
	const auto Expect = [&](const FString& Group, const TCHAR* Parameter, const TCHAR* Source)
	{
		const auto* Row = Find(Group, Parameter);
		TestTrue(*FString::Printf(TEXT("%s / %s = %s"), *Group, Parameter, Source), Row && Row->Source == Source);
	};
	const auto Prefix = [](int32 Level)
	{
		return FString::Printf(TEXT("Préflight / N%d / Routage"), Level);
	};
	for (const FName Id : { FName(TEXT("Weapon_StraightSword_01")), FName(TEXT("Weapon_LongSword_01")) })
	{
		if (!Read(Id, 5))
			return false;
		const bool bLong = Id == TEXT("Weapon_LongSword_01");
		for (int32 Level = 1; Level <= 5; ++Level)
		{
			const FString Key = Prefix(Level) + (bLong ? TEXT(" / Attack_LongSword_01 / PRES_ARM015") : TEXT(" / Attack_StraightSword_01 / PRES_ARM014"));
			Expect(Key, TEXT("Résolution"), TEXT("Frappe atelier"));
			Expect(Key + TEXT(" / Attack"), TEXT("Route audio"), TEXT("AttackAudio"));
			Expect(Key + TEXT(" / Miss"), TEXT("Route audio"), TEXT("ImpactMissAudio"));
			Expect(Key + TEXT(" / Miss"), TEXT("Route Niagara"), TEXT("ImpactMissVFX"));
			const auto* Miss = Find(Key + TEXT(" / Miss"), TEXT("Route Niagara"));
			TestTrue(TEXT("No invented miss burst"), Miss && Miss->Observation.StartsWith(TEXT("0 variante")));
			for (const auto Surface :
				{ EGridAttackImpactSurface::Unknown, EGridAttackImpactSurface::Flesh, EGridAttackImpactSurface::Metal, EGridAttackImpactSurface::Wood })
			{
				const FString SurfaceName = UEnum::GetValueAsString(Surface);
				const TCHAR* Normal = Surface == EGridAttackImpactSurface::Flesh ? TEXT("ImpactFleshAudio")
					: Surface == EGridAttackImpactSurface::Metal                 ? TEXT("ImpactMetalAudio")
					: Surface == EGridAttackImpactSurface::Wood                  ? TEXT("ImpactWoodAudio")
																				 : TEXT("ImpactHitAudio");
				Expect(Key + TEXT(" / Hit / ") + SurfaceName, TEXT("Route audio"), Normal);
				Expect(Key + TEXT(" / Critical / ") + SurfaceName, TEXT("Route audio"),
					Surface == EGridAttackImpactSurface::Flesh ? TEXT("CriticalAudio") : Normal);
			}
			Expect(Key, TEXT("Mouvement actif"), TEXT("Non"));
			Expect(Key, TEXT("Cadence immédiate"), TEXT("départ=0 ; impact=0 ; fin=0.18"));
			Expect(Key, TEXT("Cadence différée"), TEXT("départ=0 ; impact=0.16 ; fin=0.34"));
			const auto* Frame = Find(Key + TEXT(" / Hit / ") + UEnum::GetValueAsString(EGridAttackImpactSurface::Flesh), TEXT("Référentiel et attachement"));
			TestTrue(TEXT("Native CONTACT, detached offset"),
				Frame && Frame->Source == UEnum::GetValueAsString(EGridVFXReferenceFrame::Contact) && Frame->Observation.Contains(TEXT("attaché=non")));
		}
		TestTrue(TEXT("Existing manifest available"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Parameter == TEXT("Manifeste SFX01") && R.Source.EndsWith(TEXT("ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.csv"));
				}));
		TestTrue(TEXT("Standard sound candidate, not license"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Group.EndsWith(TEXT(".SFX_Sword_Swing_Standard_01")) && R.Parameter == TEXT("SFX01 / nom candidat") &&
						R.Source.Contains(TEXT("CANDIDATE")) && R.Observation.Contains(TEXT("ne prouve ni l'origine ni la licence"));
				}));
		TestTrue(TEXT("Generic impact provenance not invented"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Group.EndsWith(TEXT(".SFX_Sword_Impact_Generic_01")) && R.Parameter == TEXT("SFX01 / nom candidat") &&
						R.Source == TEXT("Aucune correspondance de nom");
				}));
		TestTrue(TEXT("Shared native audio still audited"),
			Report.Rows.ContainsByPredicate(
				[](const auto& R)
				{
					return R.Group == TEXT("Préflight / Partages directs") && R.Parameter.EndsWith(TEXT(".SFX_Sword_Swing_Standard_01")) &&
						R.Source.Contains(TEXT("Weapon_StraightSword_01")) && R.Source.Contains(TEXT("Weapon_LongSword_01"));
				}));
	}
	for (const FName Id : { FName(TEXT("Weapon_RecurveBow_01")), FName(TEXT("Weapon_ThrowingKnife_01")) })
	{
		if (!Read(Id, 5))
			return false;
		if (!TestTrue(TEXT("Canonical attack binding exists"), !Session.GetView().Item.AvailableActions.IsEmpty()))
			return false;
		const FName Action = Session.GetView().Item.AvailableActions[0].ActionId;
		FGridWorkshopProjectilePlan Native;
		if (!TestTrue(TEXT("Canonical projectile plan"), Session.ResolveProjectile(Action, .5f, true, Native)))
			return false;
		TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
		TArray<FName> Unresolved;
		Session.GetMediaChannels(Channels, Unresolved);
		if (!TestTrue(TEXT("Canonical projectile presentation"), !Channels.IsEmpty()))
			return false;
		const FString Key = Prefix(5) + TEXT(" / ") + Action.ToString() + TEXT(" / ") + Channels[0]->PresentationId.ToString();
		Expect(Key, TEXT("Résolution"), TEXT("Projectile atelier"));
		const FString Identity = FString::Printf(TEXT("%s / N%d"), *Native.ProjectileItemId.ToString(), Native.ProjectileItemLevel);
		Expect(Key, TEXT("Projectile réel / niveau"), *Identity);
		if (Id == TEXT("Weapon_RecurveBow_01"))
			Expect(Key, TEXT("Projectile réel / niveau"), TEXT("Item_Arrows_01 / N0"));
		Expect(Key + TEXT(" / Flight"), TEXT("Route audio"), TEXT("Non applicable"));
		Expect(Key + TEXT(" / Stop"), TEXT("Route audio"), TEXT("Non applicable"));
		Expect(Key + TEXT(" / Collision"), TEXT("Route audio"), TEXT("Projectile.CollisionAudio"));
		Expect(Key, TEXT("Chronologie arrêt seul"), TEXT("Release 0 ; Flight ; Stop 0.5 s"));
		TestFalse(TEXT("No melee route for projectile"), Find(Key + TEXT(" / Miss"), TEXT("Route audio")) != nullptr);
	}
	if (!Read(TEXT("Weapon_ArcaneOrb_01"), 2))
		return false;
	FGridWorkshopMediaChannel Defense;
	if (!TestTrue(TEXT("Canonical focus defense"), Session.ResolveDefense(TEXT("MagicalBlock"), Defense)))
		return false;
	const FString DefenseKey = Prefix(2) + TEXT(" / Défense / ") + Defense.PresentationId.ToString();
	Expect(DefenseKey + TEXT(" / MagicalBlock"), TEXT("Résolution"), TEXT("Audition sans réserve"));
	Expect(Prefix(2), TEXT("Mains sources natives"), TEXT("Aucune"));
	TestFalse(TEXT("No parry fabricated for focus"), Find(DefenseKey + TEXT(" / Parry"), TEXT("Résolution")) != nullptr);
	TestFalse(TEXT("No block fabricated for focus"), Find(DefenseKey + TEXT(" / Block"), TEXT("Résolution")) != nullptr);
	if (!Read(TEXT("Weapon_RoundShield_01"), 1))
		return false;
	if (!TestTrue(TEXT("Canonical shield defense"), Session.ResolveDefense(TEXT("Block"), Defense)))
		return false;
	Expect(Prefix(1) + TEXT(" / Défense / ") + Defense.PresentationId.ToString() + TEXT(" / Block"), TEXT("Route audio"), TEXT("BlockAudio"));
	Expect(Prefix(1), TEXT("Mains sources natives"), TEXT("Aucune"));

	TestEqual(TEXT("Catalogue row count unchanged"), Catalogue->Presentations.Num(), Before.Num());
	for (int32 I = 0; I < Before.Num() && I < Catalogue->Presentations.Num(); ++I)
		TestTrue(
			TEXT("Native presentation untouched"), FGridActionPresentation::StaticStruct()->CompareScriptStruct(&Before[I], &Catalogue->Presentations[I], 0));
	TestTrue(TEXT("Defense mappings unchanged"), DefenseBefore.OrderIndependentCompareEqual(Catalogue->EquipmentDefensePresentations));
	TestEqual(TEXT("Native catalogue dirtiness unchanged"), Catalogue->GetOutermost()->IsDirty(), bDirty);
	return !HasAnyErrors();
}
#endif
