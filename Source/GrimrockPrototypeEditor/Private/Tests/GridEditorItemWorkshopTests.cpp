#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include <initializer_list>
#include <limits>
#include "Runtime/Items/GridItemSubsystem.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "../EditorTools/Inspection/GridItemWorkshopSession.h"
#include "../EditorTools/Inspection/GridWorkshopNativeFocus.h"
#include "../EditorTools/Inspection/GridWorkshopTransfer.h"
#include "../EditorTools/Inspection/GridWorkshopArtProgress.h"
#include "PropertyPath.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "../EditorTools/Inspection/GridItemWorkshopReport.h"
#include "Runtime/Inspection/GridItemInspectionOrbit.h"
#include "../EditorTools/Inspection/GridItemWorkshopContext.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"
#include "Runtime/Inspection/GridItemMeshPresentation.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopCatalogueTest,
	"Grimrock.Editor.Items.Inspection.Catalogue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopCatalogueTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Configured production registry"), Session.Rebuild()))
	{
		AddError(Session.GetError());
		return false;
	}
	TestEqual(TEXT("Materialized definitions"), Session.GetEntries().Num(), 48);
	TArray<TSharedPtr<FGridWorkshopEntry>> Filtered;
	Session.Filter(TEXT(""), EGridWorkshopFilter::Armaments, Filtered);
	TestEqual(TEXT("ARM filter"), Filtered.Num(), 22);
	Session.Filter(TEXT("ARM014"), EGridWorkshopFilter::Armaments, Filtered);
	if (TestEqual(TEXT("Archetype search"), Filtered.Num(), 1))
	{
		TestEqual(TEXT("ARM014 item identity"), Filtered[0]->Id, FName(TEXT("Weapon_StraightSword_01")));
	}
	Session.Filter(TEXT("Stone"), EGridWorkshopFilter::All, Filtered);
	TestTrue(TEXT("Non-ARM is searchable"), Filtered.ContainsByPredicate(
		[](const TSharedPtr<FGridWorkshopEntry>& Entry) { return Entry->Id == FName(TEXT("Stone")); }));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopSelectionTest,
	"Grimrock.Editor.Items.Inspection.Selection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopSelectionTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Configured registry"), Session.Rebuild()))
	{
		return false;
	}
	TestTrue(TEXT("Select ARM014"), Session.Select(TEXT("Weapon_StraightSword_01")));
	for (int32 N = 1; N <= 5; ++N)
	{
		TestTrue(TEXT("Select exact level"), Session.SelectLevel(N));
		TestEqual(TEXT("No adjacent-level fallback"), Session.GetView().Item.ItemLevel, N);
	}
	TestTrue(TEXT("Refresh retains valid selection"), Session.Rebuild());
	TestEqual(TEXT("Level retained after refresh"), Session.GetSelectedLevel(), 5);
	TestFalse(TEXT("N6 rejected"), Session.SelectLevel(6));
	TestTrue(TEXT("Select unlevelled stone"), Session.Select(TEXT("Stone")));
	TestEqual(TEXT("Stone internal level"), Session.GetSelectedLevel(), 0);
	TestFalse(TEXT("No level control for stone"), Session.GetView().HasLevel());
	TestFalse(TEXT("No simulated ARM level for stone"), Session.SelectLevel(2));
	TestFalse(TEXT("Unknown identity fails closed"), Session.Select(TEXT("Inspection_Unknown")));
	TestFalse(TEXT("Prior valid view cleared"), Session.GetView().IsValid());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopReportTest,
	"Grimrock.Editor.Items.Inspection.Trial.Report",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopReportTest::RunTest(const FString&)
{
	FGridWorkshopReport Report;
	Report.Add(TEXT("Finition"), TEXT("Blade_RoughnessDelta"), TEXT("-0.3"), TEXT("-0.4"));
	Report.Add(TEXT("Recette"), TEXT("Notes"), {}, {}, TEXT("Acier | gravures\n\"test\", suite <tag>"));
	Report.Add(TEXT("Recette"), TEXT("Texte libre"), {}, {}, TEXT("=1+1"));
	const FString Markdown = Report.Markdown();
	const FString Csv = Report.Csv();
	TestTrue(TEXT("Source and proposal preserved"), Markdown.Contains(TEXT("| -0.3 | -0.4 |")));
	TestTrue(TEXT("Markdown pipe escaped"), Markdown.Contains(TEXT("Acier &#124; gravures<br>")));
	TestTrue(TEXT("Markdown HTML escaped"), Markdown.Contains(TEXT("&lt;tag&gt;")));
	TestTrue(TEXT("CSV quotes and multiline preserved"), Csv.Contains(TEXT("\"Acier | gravures\n\"\"test\"\", suite <tag>\"")));
	TestTrue(TEXT("CSV formula treated as text"), Csv.Contains(TEXT("\"'=1+1\"")));
	TestTrue(TEXT("Signed numeric values unchanged"), Csv.Contains(TEXT("\"-0.3\",\"-0.4\"")));
	TestEqual(TEXT("Snapshot remains unchanged"), Report.Rows[1].Observation, FString(TEXT("Acier | gravures\n\"test\", suite <tag>")));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopSourcesTest,
	"Grimrock.Editor.Items.Inspection.Trial.NativeSources",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopSourcesTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	const FName Sword(TEXT("Weapon_StraightSword_01"));
	if (!TestTrue(TEXT("Canonical pilot"), Session.Rebuild() && Session.Select(Sword) && Session.SelectLevel(5))) return false;
	const auto Before = Session.GetView();
	TArray<FGridWorkshopSourceLink> Links;
	Session.GetSourceLinks(Links);
	const FSoftObjectPath Material = Before.Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath();
	TestFalse(TEXT("Pilot progression exists"), Material.IsNull());
	TestTrue(TEXT("Progression source present"), Links.ContainsByPredicate([&](const auto& Link) { return Link.Path == Material; }));
	TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
	TArray<FName> Unresolved;
	Session.GetMediaChannels(Channels, Unresolved);
	const auto* Attack = Channels.FindByPredicate([](const auto& Row) { return Row->Event == FName(TEXT("Attack")) && !Row->Audio.Sounds.IsEmpty(); });
	if (!TestTrue(TEXT("Native audio channel"), Attack != nullptr)) return false;
	const FSoftObjectPath Sound = (*Attack)->Audio.Sounds[0].ToSoftObjectPath();
	TestTrue(TEXT("Audio source present"), Links.ContainsByPredicate([&](const auto& Link) { return Link.Path == Sound; }));
	TArray<FName> Users;
	Session.GetKnownItemUsers(Sound, Users);
	TestTrue(TEXT("Known user contains pilot"), Users.Contains(Sword));
	TestEqual(TEXT("One user per item, not per level"), Users.FilterByPredicate([&](FName Id) { return Id == Sword; }).Num(), 1);
	Session.GetKnownItemUsers(Material, Users);
	TestTrue(TEXT("Progression logical user"), Users.Contains(Sword));
	TestEqual(TEXT("Selection preserved"), Session.GetSelectedId(), Sword);
	TestEqual(TEXT("Level preserved"), Session.GetSelectedLevel(), 5);
	TestTrue(TEXT("Finish preserved"), Session.GetView().Item.WeaponFinish == Before.Item.WeaponFinish);
	Session.GetKnownItemUsers(FSoftObjectPath(), Users);
	TestTrue(TEXT("Null query clears results"), Users.IsEmpty());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopMotionTrialTest,
	"Grimrock.Editor.Items.Inspection.Trial.LocalMotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopMotionTrialTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	const FName Action(TEXT("Attack_StraightSword_01"));
	FGridWorkshopStrikePlan Base;
	if (!TestTrue(TEXT("Canonical pilot"), Session.Rebuild() && Session.Select(TEXT("Weapon_StraightSword_01")) &&
		Session.ResolveStrike(Action, true, false, EGridAttackImpactSurface::Flesh, true, Base))) return false;
	FGridWorkshopMotionTrial Trial;
	Trial.Begin(Action, Base);
	TestFalse(TEXT("Neutral initially"), Trial.IsActive());
	Trial.Proposed.MotionDurationSeconds = .8f;
	Trial.Proposed.ImpactDelaySeconds = .6f;
	Trial.Proposed.RecoveryDelaySeconds = .5f;
	Trial.Proposed.PeakLocationOffset = FVector(20., 30., 40.);
	Trial.Proposed.PeakRotationOffset = FRotator(10., 20., 30.);
	FGridWorkshopStrikePlan Plan = Base;
	TestTrue(TEXT("Local proposal"), Trial.Apply(Action, true, Plan));
	TestEqual(TEXT("Impact recomputed"), Plan.ImpactSeconds, .6f);
	TestTrue(TEXT("Recovery recomputed"), FMath::IsNearlyEqual(Plan.EndSeconds, 1.1f, .00001f));
	TestTrue(TEXT("Audio and VFX references unchanged"), Plan.Profile.AttackAudio.Sounds == Base.Profile.AttackAudio.Sounds &&
		Plan.AttackVFX.Systems == Base.AttackVFX.Systems);
	TestTrue(TEXT("Source not changed"), Base.Profile.ImpactDelaySeconds == Trial.Source.ImpactDelaySeconds &&
		Base.Profile.PeakLocationOffset == Trial.Source.PeakLocationOffset);
	if (Base.Profile.bAnimateHeldItem)
		TestTrue(TEXT("Authored motion receives proposal"), Plan.Profile.PeakLocationOffset.Equals(Trial.Proposed.PeakLocationOffset));
	TestTrue(TEXT("Immediate mode still immediate"), Trial.Apply(Action, false, Plan) && Plan.ImpactSeconds == 0.f);
	Plan = Base;
	TestTrue(TEXT("Other action unaffected"), Trial.Apply(FName(TEXT("OtherAction")), true, Plan) && Plan.ImpactSeconds == Base.ImpactSeconds);
	Trial.Proposed.ImpactDelaySeconds = 3.f;
	TestFalse(TEXT("Invalid duration refused"), Trial.Apply(Action, true, Plan));
	TestEqual(TEXT("Refusal leaves plan unchanged"), Plan.ImpactSeconds, Base.ImpactSeconds);
	Trial.Proposed.ImpactDelaySeconds = .6f;
	FGridWorkshopDualPlan Dual;
	FGridWorkshopDualStrike Main, Off;
	Main.ActionId = Action;
	Main.Strike = Base;
	Off.Strike = Base;
	TestTrue(TEXT("First hand trial"), Trial.Apply(Action, true, Main.Strike));
	Dual.Strikes.Add(Main);
	Dual.Strikes.Add(Off);
	Dual.Reschedule(1.5f);
	TestEqual(TEXT("Minimum spacing respected"), Dual.Strikes[1].Timing.AttackAtSeconds, 1.5f);
	TestTrue(TEXT("Second hand timing unchanged relative to its own start"),
		FMath::IsNearlyEqual(Dual.Strikes[1].Timing.ImpactAtSeconds, 1.5f + Base.Profile.ImpactDelaySeconds, .00001f));
	Dual.Strikes.SetNum(1);
	Dual.bFirstDefeatsTarget = true;
	Dual.Reschedule(1.5f);
	TestEqual(TEXT("Fatal first strike never grows second"), Dual.Strikes.Num(), 1);
	Trial.Reset();
	TestFalse(TEXT("Reset restores original"), Trial.IsActive());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopMediaTrialTest,
	"Grimrock.Editor.Items.Inspection.Trial.LocalMedia",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopMediaTrialTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Canonical pilot"), Session.Rebuild() && Session.Select(TEXT("Weapon_StraightSword_01")))) return false;
	TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
	TArray<FName> Unresolved;
	Session.GetMediaChannels(Channels, Unresolved);
	const auto* Attack = Channels.FindByPredicate([](const auto& Row) { return Row->Event == FName(TEXT("ImpactHit")) && !Row->VFX.Systems.IsEmpty(); });
	if (!TestTrue(TEXT("Real VFX channel"), Attack != nullptr)) return false;
	const FGridVFXVariants Source = (*Attack)->VFX;
	const auto& Channel = *Attack;
	TestEqual(TEXT("Native property path"), Channel->PropertyPath(true), FString(TEXT("ImpactHitVFX")));
	TestTrue(TEXT("Proposed scale starts at native values"), Channel->ProposedVFX.Scale.Equals(Source.Scale));
	Channel->ProposedVFX.LocationOffset = FVector(10., -5., 20.);
	Channel->ProposedVFX.RotationOffset = FRotator(12., 24., 36.);
	Channel->ProposedVFX.Scale = FVector(.2, .3, .4);
	Channel->ProposedAudio.VolumeMultiplier = .42f;
	Channel->ProposedAudio.PitchMin = .75f;
	Channel->ProposedAudio.PitchMax = .9f;
	auto Refreshed = *Channel;
	Refreshed.Restore();
	Refreshed.KeepProposals(*Channel);
	TestTrue(TEXT("Refreshing the same native channel retains the proposal"), Refreshed.ProposedVFX.Scale.Equals(FVector(.2, .3, .4)));
	Refreshed.VFX.Scale = FVector(.5);
	Refreshed.Restore();
	Refreshed.KeepProposals(*Channel);
	TestTrue(TEXT("Native changes invalidate only the corresponding proposal"), Refreshed.ProposedVFX.Scale.Equals(Refreshed.VFX.Scale));
	TestEqual(TEXT("An unchanged audio source still retains its proposal"), Refreshed.ProposedAudio.VolumeMultiplier, .42f);
	FGridWorkshopStrikePlan Plan;
	if (!TestTrue(TEXT("Canonical strike"), Session.ResolveStrike(Channel->ActionId, true, false, EGridAttackImpactSurface::Unknown, true, Plan)))
		return false;
	Plan.ApplyMediaProposals(Channels);
	TestTrue(TEXT("Native systems retained"), Plan.ImpactVFX.Systems == Source.Systems);
	TestTrue(TEXT("Absolute impact location"), Plan.ImpactVFX.LocationOffset.Equals(Channel->ProposedVFX.LocationOffset));
	TestTrue(TEXT("Absolute impact rotation"), Plan.ImpactVFX.RotationOffset.Equals(Channel->ProposedVFX.RotationOffset));
	TestTrue(TEXT("Independent scale axes reach the strike"), Plan.ImpactVFX.Scale.Equals(FVector(.2, .3, .4)));
	TestEqual(TEXT("Proposed volume reaches the resolved impact"), Plan.ImpactAudio().VolumeMultiplier, .42f);
	TestEqual(TEXT("Proposed pitch bounds reach the resolved impact"), Plan.ImpactAudio().PitchMax, .9f);
	TestTrue(TEXT("Source untouched"),
		Channel->VFX.LocationOffset.Equals(Source.LocationOffset) && Channel->VFX.RotationOffset.Equals(Source.RotationOffset) &&
			Channel->VFX.Scale.Equals(Source.Scale));
	Channel->Restore();
	Plan.ApplyMediaProposals(Channels);
	TestTrue(TEXT("Reset restores native transform"),
		Plan.ImpactVFX.LocationOffset.Equals(Source.LocationOffset) && Plan.ImpactVFX.RotationOffset.Equals(Source.RotationOffset) &&
			Plan.ImpactVFX.Scale.Equals(Source.Scale));
	TestEqual(TEXT("Reset restores native audio"), Plan.ImpactAudio().VolumeMultiplier, Channel->Audio.VolumeMultiplier);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopFinishTrialTest,
	"Grimrock.Editor.Items.Inspection.Trial.LocalFinish",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopFinishTrialTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Canonical pilot N1"), Session.Rebuild() && Session.Select(TEXT("Weapon_StraightSword_01")) && Session.SelectLevel(1))) return false;
	const FGridItemInspectionView Base = Session.GetView();
	FGridWorkshopFinishTrial Trial;
	Trial.Begin(Base);
	using Field = EGridWorkshopFinishField;
	if (!TestTrue(TEXT("All pilot scalar channels exist"), Trial.Supports(Field::BladeRoughness) && Trial.Supports(Field::Engraving) && Trial.Supports(Field::Gold))) return false;
	TestFalse(TEXT("Neutral trial"), Trial.IsActive());
	TestFalse(TEXT("Out of range rejected"), Trial.Set(Field::Gold, 1.1f));
	TestTrue(TEXT("Set blade"), Trial.Set(Field::BladeRoughness, -.4f));
	TestTrue(TEXT("Set engraving"), Trial.Set(Field::Engraving, 1.5f));
	TestTrue(TEXT("Set gold"), Trial.Set(Field::Gold, .5f));
	const FGridItemInspectionView Copy = Trial.Project(Base);
	TestTrue(TEXT("Canonical view untouched"), Session.GetView().Item.WeaponFinish == Base.Item.WeaponFinish);
	TestEqual(TEXT("Projected blade"), Copy.Item.WeaponFinish.BladeRoughnessDelta, -.4f);
	TestEqual(TEXT("Projected engraving"), Copy.Item.WeaponFinish.EngravingHighlight, 1.5f);
	TestEqual(TEXT("Projected gold"), Copy.Item.WeaponFinish.EngravingGoldAmount, .5f);
	TestEqual(TEXT("Exact level preserved"), Copy.Item.ItemLevel, Base.Item.ItemLevel);
	UStaticMesh* Mesh = Base.Item.WorldMesh.LoadSynchronous();
	UMaterialInterface* Source = Base.Item.WeaponFinish.ProgressionMaterial.LoadSynchronous();
	if (!TestNotNull(TEXT("Native mesh"), Mesh) || !TestNotNull(TEXT("Native progression source"), Source)) return false;
	float SourceBefore = 0.f;
	const FMaterialParameterInfo Gold(FGridWorkshopFinishTrial::Parameter(Field::Gold));
	if (!TestTrue(TEXT("Native gold scalar"), Source->GetScalarParameterValue(Gold, SourceBefore))) return false;
	UStaticMeshComponent* A = NewObject<UStaticMeshComponent>();
	UStaticMeshComponent* B = NewObject<UStaticMeshComponent>();
	TArray<TObjectPtr<UMaterialInstanceDynamic>> AMaterials, BMaterials;
	FGridItemMeshPresentation::SetMesh(A, Mesh, Copy.Item.WeaponFinish, AMaterials);
	FGridItemMeshPresentation::SetMesh(B, Mesh, Base.Item.WeaponFinish, BMaterials);
	const int32 Slot = A->GetMaterialIndex(Base.Item.WeaponFinish.ProgressionMaterialSlot);
	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Trial creates private MID"), MID)) return false;
	TestEqual(TEXT("MID receives proposal"), MID->K2_GetScalarParameterValue(Gold.Name), .5f);
	TestEqual(TEXT("B stays at original material"), B->GetMaterial(Slot), Mesh->GetMaterial(Slot));
	float SourceAfter = 0.f;
	Source->GetScalarParameterValue(Gold, SourceAfter);
	TestEqual(TEXT("Shared asset unchanged"), SourceAfter, SourceBefore);
	Trial.Reset(Field::Gold);
	TestEqual(TEXT("Field reset"), Trial.ProposedValue(Field::Gold), Trial.OriginalValue(Field::Gold));
	TestEqual(TEXT("Other proposal retained"), Trial.ProposedValue(Field::BladeRoughness), -.4f);
	Trial.ResetAll();
	TestFalse(TEXT("All reset"), Trial.IsActive());
	FGridItemMeshPresentation::SetMesh(A, Mesh, Trial.Project(Base).Item.WeaponFinish, AMaterials);
	TestEqual(TEXT("N1 restores original material"), A->GetMaterial(Slot), Mesh->GetMaterial(Slot));
	Trial.Set(Field::Gold, .5f);
	TestTrue(TEXT("Select different level"), Session.SelectLevel(5));
	TestFalse(TEXT("Trial bound to exact level"), Trial.Matches(Session.GetView()));
	TestTrue(TEXT("Stale trial does not project"), Trial.Project(Session.GetView()).Item.WeaponFinish == Session.GetView().Item.WeaponFinish);
	Trial.Begin(Session.GetView());
	TestFalse(TEXT("New level starts canonical"), Trial.IsActive());
	const auto N5 = Session.GetView();
	const auto* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestTrue(TEXT("Native visual catalogue exists"), Root && Root->WeaponVisualCatalogue))
	{
		return false;
	}
	const auto* Catalogue = Root->WeaponVisualCatalogue.Get();
	const auto* Visual = Catalogue->FindForArchetype(N5.Item.ArchetypeId);
	if (!TestNotNull(TEXT("Native visual profile"), Visual))
	{
		return false;
	}
	const FGridWeaponVisual Before = *Visual;
	const Field Fittings[] = { Field::Guard, Field::Grip, Field::Pommel };
	for (Field Channel : Fittings)
	{
		TestTrue(TEXT("New native channel supported"), Trial.Supports(Channel));
		TestEqual(TEXT("Minimum zero"), Trial.Min(Channel), 0.f);
		TestEqual(TEXT("Maximum one"), Trial.Max(Channel), 1.f);
		TestFalse(TEXT("Negative rejected"), Trial.Set(Channel, -.1f));
		TestFalse(TEXT("Above one rejected"), Trial.Set(Channel, 1.1f));
		TestFalse(TEXT("Nonfinite rejected"), Trial.Set(Channel, std::numeric_limits<float>::quiet_NaN()));
	}
	const auto ChangedStrength = [&](Field Channel, float Value)
	{
		return Trial.OriginalValue(Channel) == Value ? Value * .5f : Value;
	};
	const float Guard = ChangedStrength(Field::Guard, .8f);
	const float Grip = ChangedStrength(Field::Grip, .6f);
	const float Pommel = ChangedStrength(Field::Pommel, 1.f);
	TestTrue(TEXT("Propose guard"), Trial.Set(Field::Guard, Guard));
	TestTrue(TEXT("Propose grip"), Trial.Set(Field::Grip, Grip));
	TestTrue(TEXT("Propose pommel"), Trial.Set(Field::Pommel, Pommel));
	const auto N5Proposal = Trial.Project(N5);
	TestEqual(TEXT("Projected guard"), N5Proposal.Item.WeaponFinish.GuardFinish, Guard);
	TestEqual(TEXT("Projected grip"), N5Proposal.Item.WeaponFinish.GripFinish, Grip);
	TestEqual(TEXT("Projected pommel"), N5Proposal.Item.WeaponFinish.PommelFinish, Pommel);
	FGridItemMeshPresentation::SetMesh(A, Mesh, N5Proposal.Item.WeaponFinish, AMaterials);
	FGridItemMeshPresentation::SetMesh(B, Mesh, N5.Item.WeaponFinish, BMaterials);
	auto* ProposalMID = Cast<UMaterialInstanceDynamic>(A->GetMaterial(Slot));
	auto* ReferenceMID = Cast<UMaterialInstanceDynamic>(B->GetMaterial(Slot));
	if (!TestNotNull(TEXT("Fittings trial MID"), ProposalMID) || !TestNotNull(TEXT("Canonical reference MID"), ReferenceMID))
	{
		return false;
	}
	TestTrue(TEXT("A and B independent"), ProposalMID != ReferenceMID);
	for (Field Channel : Fittings)
	{
		const FName Parameter = Trial.Parameter(Channel);
		TestEqual(TEXT("Proposal reaches preview MID"), ProposalMID->K2_GetScalarParameterValue(Parameter), Trial.ProposedValue(Channel));
		TestEqual(TEXT("Reference uses canonical value"), ReferenceMID->K2_GetScalarParameterValue(Parameter), Trial.OriginalValue(Channel));
	}
	Trial.Reset(Field::Grip);
	TestEqual(TEXT("Grip reset"), Trial.ProposedValue(Field::Grip), Trial.OriginalValue(Field::Grip));
	TestEqual(TEXT("Guard remains proposed"), Trial.ProposedValue(Field::Guard), Guard);
	TestEqual(TEXT("Pommel remains proposed"), Trial.ProposedValue(Field::Pommel), Pommel);
	Trial.Set(Field::Grip, Grip);

	FGridWeaponVisual Candidate;
	FString Changes;
	TestTrue(TEXT("Transfer N5 builds candidate"), GridWorkshopTransfer::BuildFinish(*Catalogue, *Visual, N5, Trial, Candidate, Changes));
	TestEqual(TEXT("Guard endpoint transferred"), Candidate.GuardFinishN5, Guard);
	TestEqual(TEXT("Grip endpoint transferred"), Candidate.GripFinishN5, Grip);
	TestEqual(TEXT("Pommel endpoint transferred"), Candidate.PommelFinishN5, Pommel);
	for (const TCHAR* Name : { TEXT("GuardFinishN5"), TEXT("GripFinishN5"), TEXT("PommelFinishN5") })
	{
		TestTrue(TEXT("Transfer report includes field"), Changes.Contains(Name));
	}
	TestEqual(TEXT("Blade endpoint untouched"), Candidate.BladeRoughnessDeltaN5, Before.BladeRoughnessDeltaN5);
	TestEqual(TEXT("Engraving endpoint untouched"), Candidate.EngravingHighlightN5, Before.EngravingHighlightN5);
	TestEqual(TEXT("Gold endpoint untouched"), Candidate.EngravingGoldAmountN5, Before.EngravingGoldAmountN5);
	TestTrue(TEXT("Candidate reproduces proposal"), Catalogue->ResolveEffectiveFinish(Candidate, 5) == N5Proposal.Item.WeaponFinish);
	TestTrue(TEXT("Native source untouched"), Catalogue->ResolveEffectiveFinish(*Visual, 5) == N5.Item.WeaponFinish);
	FGridWeaponVisual Stale = Before;
	Stale.GuardFinishN5 = Before.GuardFinishN5 == 0.f ? 1.f : 0.f;
	TestFalse(TEXT("Stale endpoint rejected"), GridWorkshopTransfer::BuildFinish(*Catalogue, Stale, N5, Trial, Candidate, Changes));
	Trial.ResetAll();
	TestFalse(TEXT("No-op transfer rejected"), GridWorkshopTransfer::BuildFinish(*Catalogue, *Visual, N5, Trial, Candidate, Changes));
	TestTrue(TEXT("Select intermediate level"), Session.SelectLevel(3));
	Trial.Begin(Session.GetView());
	Trial.Set(Field::Guard, 1.f);
	TestFalse(
		TEXT("Intermediate proposal cannot transfer"), GridWorkshopTransfer::BuildFinish(*Catalogue, *Visual, Session.GetView(), Trial, Candidate, Changes));
	TestTrue(TEXT("Select stone"), Session.Select(TEXT("Stone")));
	Trial.Begin(Session.GetView());
	TestFalse(TEXT("Non-armament trial disabled"), Trial.Supports(Field::Gold));
	for (Field Channel : Fittings)
	{
		TestFalse(TEXT("Fittings disabled on non-armament"), Trial.Supports(Channel));
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopMediaTest,
	"Grimrock.Editor.Items.Inspection.Playback.Channels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopMediaTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Production registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("Pilot sword"), Session.Select(TEXT("Weapon_StraightSword_01"))))
	{
		return false;
	}
	TArray<TSharedPtr<FGridWorkshopMediaChannel>> Rows;
	TArray<FName> Unresolved;
	Session.GetMediaChannels(Rows, Unresolved);
	TestTrue(TEXT("Sword bindings resolved"), Unresolved.IsEmpty());
	const auto* Attack = Rows.FindByPredicate([](const TSharedPtr<FGridWorkshopMediaChannel>& Row)
	{
		return Row->ActionId == FName(TEXT("Attack_StraightSword_01")) && Row->Event == FName(TEXT("Attack"));
	});
	if (!TestTrue(TEXT("Authored attack channel"), Attack != nullptr))
	{
		return false;
	}
	TestEqual(TEXT("All authored swings"), (*Attack)->Audio.Sounds.Num(), 4);
	TestEqual(TEXT("Actual presentation identity"), (*Attack)->PresentationId, FName(TEXT("PRES_ARM014")));
	TSoftObjectPtr<USoundBase> Sound;
	TestTrue(TEXT("Exact first variant"), (*Attack)->TrySelectAudio(0, Sound));
	TestTrue(TEXT("Same reference as authored"), Sound == (*Attack)->Audio.Sounds[0]);
	TestFalse(TEXT("Variant outside array refused"), (*Attack)->TrySelectAudio(4, Sound));
	TestTrue(TEXT("Refusal clears previous media"), Sound.IsNull());
	const auto* Impact = Rows.FindByPredicate([](const TSharedPtr<FGridWorkshopMediaChannel>& Row)
	{
		return Row->ActionId == FName(TEXT("Attack_StraightSword_01")) && Row->Event == FName(TEXT("ImpactHit"));
	});
	if (!TestTrue(TEXT("Authored impact channel"), Impact != nullptr))
	{
		return false;
	}
	TSoftObjectPtr<UNiagaraSystem> System;
	TestEqual(TEXT("Native contact variant count"), (*Impact)->VFX.Systems.Num(), 1);
	if (TestTrue(TEXT("Exact Niagara variant"), (*Impact)->TrySelectVFX(0, System)))
	{
		TestTrue(TEXT("Native system reference retained"), System == (*Impact)->VFX.Systems[0]);
		TestNotNull(TEXT("Native system loads"), System.LoadSynchronous());
	}
	TestFalse(TEXT("Out-of-range Niagara rejected"), (*Impact)->TrySelectVFX(1, System));
	TestTrue(TEXT("Invalid variant clears prior system"), System.IsNull());
	TestTrue(TEXT("Change level"), Session.SelectLevel(5));
	Session.GetMediaChannels(Rows, Unresolved);
	TestTrue(TEXT("Same canonical channels at N5"), Rows.ContainsByPredicate([](const TSharedPtr<FGridWorkshopMediaChannel>& Row)
	{
		return Row->Event == FName(TEXT("ImpactFlesh")) && Row->Audio.Sounds.Num() == 4;
	}));
	TestTrue(TEXT("No physical instance synthesized"), !Session.GetView().bPhysicalInstance);
	TestFalse(TEXT("Unknown item"), Session.Select(TEXT("Inspection_Unknown")));
	Session.GetMediaChannels(Rows, Unresolved);
	TestTrue(TEXT("Invalid selection removes all channels"), Rows.IsEmpty() && Unresolved.IsEmpty());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopStrikeTest,
	"Grimrock.Editor.Items.Inspection.Playback.Sequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopStrikeTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Production sword"), Session.Rebuild() && Session.Select(TEXT("Weapon_StraightSword_01"))))
	{
		return false;
	}
	const FName Action(TEXT("Attack_StraightSword_01"));
	FGridWorkshopStrikePlan Plan;
	if (!TestTrue(TEXT("Authored strike"), Session.ResolveStrike(Action, true, false, EGridAttackImpactSurface::Flesh, true, Plan)))
	{
		return false;
	}
	TestEqual(TEXT("Delayed cadence uses authored impact"), Plan.ImpactSeconds, Plan.Profile.ImpactDelaySeconds);
	TestEqual(TEXT("Recovery uses authored cadence"), Plan.EndSeconds, FMath::Max(Plan.ImpactSeconds + Plan.Profile.RecoveryDelaySeconds,
		Plan.Profile.bAnimateHeldItem ? Plan.Profile.MotionDurationSeconds : 0.f));
	TestTrue(TEXT("Flesh channel selected by runtime"), &Plan.ImpactAudio() == &Plan.Profile.ImpactFleshAudio);
	TestEqual(TEXT("Native flesh variants"), Plan.ImpactAudio().Sounds.Num(), 4);
	FGridWorkshopStrikeClock Clock;
	Clock.Start();
	TestFalse(TEXT("No delayed impact at attack start"), Clock.Advance(Plan, 0.f));
	int32 Impacts = 0;
	for (int32 I = 0; I < 100 && Clock.bRunning; ++I) Impacts += Clock.Advance(Plan, .05f) ? 1 : 0;
	TestEqual(TEXT("Exactly one contact"), Impacts, 1);
	TestFalse(TEXT("Sequence completes"), Clock.bRunning);
	TestFalse(TEXT("No duplicate contact"), Clock.Advance(Plan, 1.f));
	if (!TestTrue(TEXT("Metal contact"), Session.ResolveStrike(Action, true, false, EGridAttackImpactSurface::Metal, true, Plan))) return false;
	TestTrue(TEXT("Native metal routing"), &Plan.ImpactAudio() == &Plan.Profile.ImpactMetalAudio);
	if (!TestTrue(TEXT("Critical contact"), Session.ResolveStrike(Action, true, true, EGridAttackImpactSurface::Flesh, true, Plan))) return false;
	TestTrue(TEXT("Scripted critical"), Plan.Result.bCriticalHit);
	const bool bCriticalConfigured = Plan.Profile.CriticalAudio.HasConfiguredSound() &&
		(Plan.Profile.CriticalAudioSurface == EGridAttackImpactSurface::Unknown || Plan.Profile.CriticalAudioSurface == EGridAttackImpactSurface::Flesh);
	TestTrue(TEXT("Critical uses authored surface condition"), &Plan.ImpactAudio() ==
		(bCriticalConfigured ? &Plan.Profile.CriticalAudio : &Plan.Profile.ImpactFleshAudio));
	if (!TestTrue(TEXT("Immediate miss"), Session.ResolveStrike(Action, false, true, EGridAttackImpactSurface::Metal, false, Plan)))
	{
		return false;
	}
	TestFalse(TEXT("Miss cannot be critical"), Plan.Result.bCriticalHit);
	TestTrue(TEXT("Miss channel"), &Plan.ImpactAudio() == &Plan.Profile.ImpactMissAudio);
	Clock.Start();
	TestTrue(TEXT("Immediate impact on start"), Clock.Advance(Plan, 0.f));
	Clock.Stop();
	TestFalse(TEXT("Cancelled sequence never emits"), Clock.Advance(Plan, 1.f));
	const FTransform Initial(FRotator(10, 20, 30), FVector(1, 2, 3), FVector(2, 2, 2));
	const FVector Peak(20, 0, 5);
	const FRotator Rotation(0, 45, 0);
	TestTrue(TEXT("Motion starts at original pose"), GridAttackPresentationMotion::Evaluate(Initial, Peak, Rotation, 0.f).Equals(Initial));
	TestTrue(TEXT("Motion reaches authored peak"), GridAttackPresentationMotion::Evaluate(Initial, Peak, Rotation, .5f).GetLocation().Equals(Initial.GetLocation() + Peak));
	TestTrue(TEXT("Motion restores original pose"), GridAttackPresentationMotion::Evaluate(Initial, Peak, Rotation, 1.f).Equals(Initial));
	const FVector Grip(0, 0, 77);
	const FTransform Pivoted = GridAttackPresentationMotion::Evaluate(Initial, Peak, Rotation, .5f, Grip);
	TestTrue(TEXT("The grip follows only the authored translation"), Pivoted.TransformPosition(Grip).Equals(Initial.TransformPosition(Grip) + Peak));
	TestTrue(TEXT("The tip travels relative to the grip"), !Pivoted.GetLocation().Equals(Initial.GetLocation() + Peak));
	TestTrue(TEXT("Pivoted motion restores original pose"), GridAttackPresentationMotion::Evaluate(Initial, Peak, Rotation, 1.f, Grip).Equals(Initial));
	const FName LongSwordAction(TEXT("Attack_LongSword_01"));
	if (!TestTrue(TEXT("ARM015 workshop source"), Session.Select(TEXT("Weapon_LongSword_01"))))
		return false;
	for (int32 Level = 1; Level <= 5; ++Level)
	{
		if (!TestTrue(TEXT("ARM015 level selection"), Session.SelectLevel(Level)) ||
			!TestTrue(TEXT("ARM015 workshop contact"), Session.ResolveStrike(LongSwordAction, true, false, EGridAttackImpactSurface::Flesh, true, Plan)))
			return false;
		TestEqual(TEXT("Canonical long sword presentation"), Plan.PresentationId, FName(TEXT("PRES_ARM015")));
		TestEqual(TEXT("Workshop contact frame"), Plan.ImpactVFX.ReferenceFrame, EGridVFXReferenceFrame::Contact);
		TestTrue(TEXT("Workshop contact position"), Plan.ImpactVFX.LocationOffset.Equals(FVector(5., 0., 0.)));
		TestEqual(TEXT("Workshop contact variant count"), Plan.ImpactVFX.Systems.Num(), 1);
		if (Plan.ImpactVFX.Systems.Num() == 1)
			TestEqual(TEXT("Workshop canonical burst"), GetNameSafe(Plan.ImpactVFX.Systems[0].LoadSynchronous()), FString(TEXT("NS_Impact_Generic_01")));
		TestTrue(TEXT("Workshop strike has no trail or motion"), Plan.AttackVFX.Systems.IsEmpty() && !Plan.Profile.bAnimateHeldItem);
		TestTrue(TEXT("Workshop cadence unchanged"), FMath::IsNearlyEqual(Plan.ImpactSeconds, .16f) && FMath::IsNearlyEqual(Plan.EndSeconds, .34f));
		if (!TestTrue(TEXT("ARM015 workshop miss"), Session.ResolveStrike(LongSwordAction, false, false, EGridAttackImpactSurface::Flesh, true, Plan)))
			return false;
		TestTrue(TEXT("Workshop miss has no burst"), Plan.ImpactVFX.Systems.IsEmpty());
	}
	TestFalse(TEXT("Unknown binding rejected"), Session.ResolveStrike(TEXT("Invalid"), true, false, EGridAttackImpactSurface::Flesh, true, Plan));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopDefenseProjectileTest,
	"Grimrock.Editor.Items.Inspection.Playback.DefenseProjectile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopDefenseProjectileTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Production registry"), Session.Rebuild())) return false;
	FGridWorkshopMediaChannel Defense;
	if (!TestTrue(TEXT("Main-gauche"), Session.Select(TEXT("Weapon_MainGauche_01"))) ||
		!TestTrue(TEXT("Native parry"), Session.ResolveDefense(TEXT("Parry"), Defense))) return false;
	TestTrue(TEXT("Parry audio and VFX exist"), !Defense.Audio.Sounds.IsEmpty() && !Defense.VFX.Systems.IsEmpty());
	TestTrue(TEXT("Defense is not an attack binding"), Defense.ActionId.IsNone());
	if (!TestTrue(TEXT("Passive shield"), Session.Select(TEXT("Weapon_RoundShield_01"))) ||
		!TestTrue(TEXT("Native block"), Session.ResolveDefense(TEXT("Block"), Defense))) return false;
	TestEqual(TEXT("Four native shield contacts"), Defense.Audio.Sounds.Num(), 4);
	TestFalse(TEXT("Unknown defense cue refused"), Session.ResolveDefense(TEXT("Invalid"), Defense));
	TestTrue(TEXT("Rejected cue clears media"), Defense.Audio.Sounds.IsEmpty() && Defense.VFX.Systems.IsEmpty());
	FGridWorkshopProjectilePlan Plan;
	if (!TestTrue(TEXT("Production bow"), Session.Select(TEXT("Weapon_RecurveBow_01"))) ||
		!TestTrue(TEXT("Projectile cues"), Session.ResolveProjectile(TEXT("Attack_RecurveBow_01"), .5f, true, Plan))) return false;
	TestEqual(TEXT("Bow launches canonical arrows, not the bow"), Plan.ProjectileItemId, FName(TEXT("Item_Arrows_01")));
	TestEqual(TEXT("Ammo remains N0"), Plan.ProjectileItemLevel, 0);
	TestEqual(TEXT("Visual identity is canonical ammo"), Plan.FlightView.Item.ItemId, Plan.ProjectileItemId);
	TestEqual(TEXT("Visual level is N0"), Plan.FlightView.Item.ItemLevel, 0);
	TestTrue(TEXT("Ammo world mesh exists"), !Plan.FlightView.Item.WorldMesh.IsNull());
	TestTrue(TEXT("Ammo is stable"), Plan.AngularVelocity.IsZero());
	TestTrue(TEXT("Ammo tip aligns to flight"),
		Plan.FlightView.Item.WorldVisualTransform.GetRotation().RotateVector(
			FGridProjectileGeometry::MeshTipAxis(Plan.FlightView.Item.GenericThrow.MeshForwardAxis)).Equals(FVector::ForwardVector));
	TestTrue(TEXT("Trail belongs to source, not ammunition"),
		Plan.FlightVFX.Systems == Session.GetView().Item.ProjectileAppearance.FlightVFX.Systems);
	FGridWorkshopFlightPath Path;
	Path.Start = FVector(10, 20, 30);
	Path.End = FVector(10, 120, 30);
	TestTrue(TEXT("Midpoint of bounded visual flight"), Path.At(.5f).Equals(FVector(10, 70, 30)));
	TestTrue(TEXT("End position shared by collision and stop"), Path.Cue(true, true).GetLocation().Equals(Path.At(1.f)));
	TestTrue(TEXT("Collision normal faces incoming projectile"), Path.Cue(true, true).GetRotation().GetForwardVector().Equals(-FVector::RightVector));
	TestTrue(TEXT("Release direction follows flight"), Path.Cue(false).GetRotation().GetForwardVector().Equals(FVector::RightVector));
	FGridWorkshopContactSettings ContactSettings;
	TestTrue(TEXT("Automatic path remains bounded"), Path.Configure(FVector::ZeroVector, FVector::ForwardVector, 100., ContactSettings));
	TestTrue(TEXT("Default segment length"), FMath::IsNearlyEqual(FVector::Distance(Path.Start, Path.End), 100.));
	ContactSettings.FlightDistanceCm = 200.f;
	ContactSettings.OffsetZ = 30.f;
	ContactSettings.NormalYaw = 90.f;
	TestTrue(TEXT("Explicit distance and offset"), Path.Configure(FVector::ZeroVector, FVector::ForwardVector, 100., ContactSettings));
	TestTrue(TEXT("Custom endpoint"), Path.End.Equals(FVector(100, 0, 30)));
	TestTrue(TEXT("Contact and stop retain same endpoint"), Path.Cue(true, true).GetLocation().Equals(Path.Cue(true).GetLocation()));
	TestTrue(TEXT("Custom normal is perpendicular to flight"), FMath::IsNearlyZero(
		FVector::DotProduct(Path.Cue(true, true).GetRotation().GetForwardVector(), Path.Cue(true).GetRotation().GetForwardVector())));
	TestTrue(TEXT("Strike contact uses same configured offset"),
		ContactSettings.Pose(FVector(10, 20, 30), FVector::ForwardVector).GetLocation().Equals(FVector(10, 20, 60)));
	ContactSettings.OffsetX = -200.f;
	ContactSettings.OffsetZ = 0.f;
	TestFalse(TEXT("Degenerate flight refused"), Path.Configure(FVector::ZeroVector, FVector::ForwardVector, 100., ContactSettings));
	TestTrue(TEXT("Native three stages"), !Plan.Cues.ReleaseVFX.Systems.IsEmpty() &&
		!Plan.Cues.CollisionVFX.Systems.IsEmpty() && !Plan.Cues.StopVFX.Systems.IsEmpty());
	FGridWorkshopProjectileClock Clock;
	Clock.Start();
	TestFalse(TEXT("No premature contact"), Clock.Advance(Plan, .05f));
	int32 Contacts = 0;
	for (int32 I = 0; I < 20; ++I) Contacts += Clock.Advance(Plan, .05f) ? 1 : 0;
	TestEqual(TEXT("Exactly one terminal event"), Contacts, 1);
	TestFalse(TEXT("Clock ends"), Clock.bRunning);
	Clock.Start();
	Clock.Stop();
	TestFalse(TEXT("Cancelled flight does not emit terminal cue"), Clock.Advance(Plan, 1.f));
	TestTrue(TEXT("Stop without collision"), Session.ResolveProjectile(TEXT("Attack_RecurveBow_01"), .5f, false, Plan));
	TestFalse(TEXT("No simulated collision"), Plan.bCollision);
	TestFalse(TEXT("Invalid time refused"), Session.ResolveProjectile(TEXT("Attack_RecurveBow_01"), -1.f, true, Plan));
	TestFalse(TEXT("Invalid plan cleared"), Plan.Cues.HasMedia());
	TestFalse(TEXT("Invalid plan clears visual"), Plan.FlightView.IsValid());
	TestTrue(TEXT("Invalid plan clears projectile identity"), Plan.ProjectileItemId.IsNone() && Plan.ProjectileItemLevel == INDEX_NONE);
	if (!TestTrue(TEXT("Production throwing knife"), Session.Select(TEXT("Weapon_ThrowingKnife_01"))) ||
		!TestTrue(TEXT("Knife level N2"), Session.SelectLevel(2)) ||
		!TestTrue(TEXT("Native thrown weapon cues"), Session.ResolveProjectile(TEXT("Attack_ThrowingKnife_01"), .5f, true, Plan))) return false;
	TestEqual(TEXT("Thrown weapon is its own projectile"), Plan.ProjectileItemId, FName(TEXT("Weapon_ThrowingKnife_01")));
	TestEqual(TEXT("Thrown weapon retains actual level"), Plan.ProjectileItemLevel, 2);
	TestEqual(TEXT("Thrown visual retains level"), Plan.FlightView.Item.ItemLevel, 2);
	TestTrue(TEXT("Thrown mesh is the authored projectile"), Plan.FlightView.Item.WorldMesh == Session.GetView().Item.ProjectileMesh);
	TestTrue(TEXT("Thrown visual transform is shared with flight context"),
		Plan.FlightView.Item.WorldVisualTransform.Equals(FGridWorkshopContext::Project(Session.GetView(), EGridWorkshopContext::Flight).Item.WorldVisualTransform));
	TestTrue(TEXT("Thrown weapon retains native release collision and stop"), !Plan.Cues.ReleaseVFX.Systems.IsEmpty() &&
		!Plan.Cues.CollisionVFX.Systems.IsEmpty() && !Plan.Cues.StopVFX.Systems.IsEmpty());
	if (!TestTrue(TEXT("Melee sword"), Session.Select(TEXT("Weapon_StraightSword_01")))) return false;
	TestFalse(TEXT("No projectile invented for melee"), Session.ResolveProjectile(TEXT("Attack_StraightSword_01"), .5f, true, Plan));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopFocusTest,
	"Grimrock.Editor.Items.Inspection.Playback.PassiveFocus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopFocusTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Production registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("Canonical arcane orb"), Session.Select(TEXT("Weapon_ArcaneOrb_01")))) return false;

	for (int32 Level = 1; Level <= GridItemLevel::MaxArmament; ++Level)
	{
		if (!TestTrue(TEXT("Exact orb level"), Session.SelectLevel(Level))) return false;
		const auto& View = Session.GetView();
		TestTrue(TEXT("Focus is passive and offhand"), View.Item.Weapon.Kind == EGridArmamentKind::Focus &&
			View.Item.Weapon.CanEquipInHand(EGridEquipmentSlot::OffHand) && !View.HasAttackStats());
		TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
		TArray<FName> Unresolved;
		Session.GetMediaChannels(Channels, Unresolved);
		if (!TestEqual(TEXT("Only the passive magical event is offered"), Channels.Num(), 1)) return false;
		const auto& Row = *Channels[0];
		TestTrue(TEXT("No synthetic attack binding"), Row.ActionId.IsNone() && Row.Event == FName(TEXT("MagicalBlock")));
		FGridWorkshopMediaChannel Cue;
		if (!TestTrue(TEXT("Native magical absorption media"), Session.ResolveDefense(TEXT("MagicalBlock"), Cue))) return false;
		TestTrue(TEXT("Native Niagara available"), !Cue.VFX.Systems.IsEmpty());
		TestTrue(TEXT("Same catalogue media as selector"), Cue.PresentationId == Row.PresentationId && Cue.VFX.Systems == Row.VFX.Systems &&
			Cue.Audio.Sounds == Row.Audio.Sounds);
		TestEqual(TEXT("Zero reserve marked as experimental"), Cue.bPreviewOnlyWithoutReserve, View.GetNominalMagicalArmor() <= 0);
		TestEqual(TEXT("Selector and resolver agree"), Row.bPreviewOnlyWithoutReserve, Cue.bPreviewOnlyWithoutReserve);
		if (Level == 2)
		{
			TestEqual(TEXT("Production N2 orb still has no magical reserve"), View.GetNominalMagicalArmor(), 0);
			TestTrue(TEXT("Production N2 is media-only"), Cue.bPreviewOnlyWithoutReserve);
		}
		TestFalse(TEXT("Focus has no parry"), Session.ResolveDefense(TEXT("Parry"), Cue));
		TestFalse(TEXT("Focus has no physical block"), Session.ResolveDefense(TEXT("Block"), Cue));
		TestFalse(TEXT("Rejected event clears previous cue"), Cue.bPreviewOnlyWithoutReserve || !Cue.VFX.Systems.IsEmpty());
		FGridWorkshopStrikePlan Strike;
		FGridWorkshopProjectilePlan Projectile;
		TestFalse(TEXT("No invented offensive action"), Session.ResolveStrike(NAME_None, true, false, EGridAttackImpactSurface::Unknown, false, Strike));
		TestFalse(TEXT("No invented projectile"), Session.ResolveProjectile(NAME_None, .5f, true, Projectile));
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopPlaybackSettingsTest,
	"Grimrock.Editor.Items.Inspection.Playback.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopPlaybackSettingsTest::RunTest(const FString&)
{
	FGridWorkshopPlaybackSettings Settings;
	TestTrue(TEXT("All channels by default"), Settings.bAudio && Settings.bVFX && Settings.bMotion && Settings.HasChannel());
	Settings.bAudio = false;
	Settings.bVFX = false;
	TestTrue(TEXT("Motion only"), Settings.HasChannel());
	Settings.bMotion = false;
	TestFalse(TEXT("No channel"), Settings.HasChannel());
	for (float Rate : {.25f, .5f, 1.f, 2.f})
	{
		Settings.Rate = Rate;
		TestTrue(TEXT("Scaled frame step"), FMath::IsNearlyEqual(Settings.Step(.02f), .02f * Rate, .00001f));
	}
	TestEqual(TEXT("Long frames stay bounded"), Settings.Step(10.f), .10f);
	TestEqual(TEXT("Negative frame ignored"), Settings.Step(-1.f), 0.f);
	TestTrue(TEXT("Missing channel is accepted for diagnosis"), Settings.AcceptVariant(0, 1));
	TestTrue(TEXT("Second real variant accepted"), Settings.AcceptVariant(2, 2));
	TestFalse(TEXT("Invalid variant is not silently substituted"), Settings.AcceptVariant(2, 3));
	TestFalse(TEXT("Zero is not a one-based index"), Settings.AcceptVariant(2, 0));
	FGridWorkshopRepeatClock Repeat;
	TestFalse(TEXT("No repeat while playing"), Repeat.Advance(true, false, .1f, .25f));
	TestFalse(TEXT("First gap step"), Repeat.Advance(true, true, .1f, .25f));
	TestFalse(TEXT("Second gap step"), Repeat.Advance(true, true, .1f, .25f));
	TestTrue(TEXT("Repeat only after gap"), Repeat.Advance(true, true, .1f, .25f));
	TestEqual(TEXT("Gap reset after repeat"), Repeat.WaitingSeconds, 0.f);
	Repeat.Advance(true, true, .1f, .25f);
	Repeat.Reset();
	TestFalse(TEXT("Stop clears pending repeat"), Repeat.Advance(true, true, .1f, .25f));
	TestFalse(TEXT("Disabled repeat never fires"), Repeat.Advance(false, true, 1.f, .25f));
	FGridWorkshopProjectilePlan Projectile;
	Projectile.Cues.ReleaseAudio.Sounds.AddDefaulted(2);
	Projectile.FlightVFX.Systems.AddDefaulted(2);
	Projectile.Cues.CollisionVFX.Systems.AddDefaulted(1);
	FGridWorkshopProjectileVariants Variants;
	Settings = FGridWorkshopPlaybackSettings();
	Variants.ReleaseAudio = 2;
	Variants.FlightVFX = 2;
	TestTrue(TEXT("Independent phase variants"), Variants.Accept(Projectile, Settings));
	Variants.FlightVFX = 3;
	TestFalse(TEXT("Invalid flight variant refused"), Variants.Accept(Projectile, Settings));
	Settings.bVFX = false;
	TestTrue(TEXT("Disabled VFX not validated"), Variants.Accept(Projectile, Settings));
	Settings.bVFX = true;
	Variants.FlightVFX = 2;
	Variants.CollisionVFX = 2;
	TestFalse(TEXT("Invalid collision variant refused"), Variants.Accept(Projectile, Settings));
	Projectile.bCollision = false;
	TestTrue(TEXT("No collision ignores its variant"), Variants.Accept(Projectile, Settings));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopDualPlanTest,
	"Grimrock.Editor.Items.Inspection.Playback.DualPlan",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopDualPlanTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Production registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("ARM001 main"), Session.Select(TEXT("Weapon_Dagger_01"))) ||
		!TestTrue(TEXT("Main level N2"), Session.SelectLevel(2))) return false;
	FGridAttackResult Main;
	Main.bHit = true;
	Main.bCriticalHit = true;
	FGridAttackResult Off;
	Off.bHit = false;
	FGridWorkshopDualPlan Plan;
	const FName MainGauche(TEXT("Weapon_MainGauche_01"));
	const auto Resolve = [&](FName Id, int32 Level, bool bDefeated = false)
	{
		return Session.ResolveDual(Id, Level, Main, Off, EGridAttackImpactSurface::Flesh, bDefeated, Plan);
	};
	if (!TestTrue(TEXT("Canonical pair"), Resolve(MainGauche, 4)) ||
		!TestEqual(TEXT("Two resolved strikes"), Plan.Strikes.Num(), 2)) return false;
	const auto& A = Plan.Strikes[0];
	const auto& B = Plan.Strikes[1];
	TestTrue(TEXT("Exact identities, hands and independent levels"),
		A.View.Item.ItemId == FName(TEXT("Weapon_Dagger_01")) && A.View.Item.ItemLevel == 2 &&
		A.Hand == EGridEquipmentSlot::MainHand && B.View.Item.ItemId == MainGauche &&
		B.View.Item.ItemLevel == 4 && B.Hand == EGridEquipmentSlot::OffHand && A.ActionId != B.ActionId);
	TestTrue(TEXT("Independent outcomes"), A.Strike.Result.bHit && A.Strike.Result.bCriticalHit && !B.Strike.Result.bHit);
	TestTrue(TEXT("No physical instance fabricated"), !A.View.bPhysicalInstance && !B.View.bPhysicalInstance);
	const float Interval = FMath::Clamp(GetDefault<UGridPlayerAttackPresentationComponent>()->MinimumStrikeStartIntervalSeconds, .25f, 2.f);
	TestTrue(TEXT("Second starts after recovery and start interval"), B.Timing.AttackAtSeconds >= A.Timing.CompleteAtSeconds &&
		B.Timing.AttackAtSeconds >= A.Timing.AttackAtSeconds + Interval);
	// Compare absolute timestamps without cancellation from subtracting two floats.
	TestEqual(TEXT("Main impact uses its own authored delay"), A.Timing.ImpactAtSeconds,
		A.Timing.AttackAtSeconds + A.Strike.Profile.ImpactDelaySeconds);
	TestEqual(TEXT("Off impact uses its own authored delay"), B.Timing.ImpactAtSeconds,
		B.Timing.AttackAtSeconds + B.Strike.Profile.ImpactDelaySeconds);
	TestEqual(TEXT("Main recovery uses its own profile"), A.Timing.CompleteAtSeconds,
		FMath::Max(A.Timing.ImpactAtSeconds + A.Strike.Profile.RecoveryDelaySeconds,
			A.Timing.AttackAtSeconds + (A.Strike.Profile.bAnimateHeldItem ? A.Strike.Profile.MotionDurationSeconds : 0.f)));
	TestEqual(TEXT("Off recovery uses its own profile"), B.Timing.CompleteAtSeconds,
		FMath::Max(B.Timing.ImpactAtSeconds + B.Strike.Profile.RecoveryDelaySeconds,
			B.Timing.AttackAtSeconds + (B.Strike.Profile.bAnimateHeldItem ? B.Strike.Profile.MotionDurationSeconds : 0.f)));
	// A fixed independent example guards the shared scheduler, not the production data.
	FGridPlayerAttackPresentationProfile Example;
	Example.bAnimateHeldItem = false;
	Example.ImpactDelaySeconds = .16f;
	Example.RecoveryDelaySeconds = .18f;
	const FGridStrikePresentationTiming ExampleSecond = FGridStrikePresentationTiming::Schedule(
		Example, 0.f, .34f, .52f, TOptional<float>(0.f));
	TestTrue(TEXT("Example second start"), FMath::IsNearlyEqual(ExampleSecond.AttackAtSeconds, .52f, .00001f));
	TestTrue(TEXT("Example second impact"), FMath::IsNearlyEqual(ExampleSecond.ImpactAtSeconds, .68f, .00001f));
	TestTrue(TEXT("Example second completion"), FMath::IsNearlyEqual(ExampleSecond.CompleteAtSeconds, .86f, .00001f));
	TArray<TSharedPtr<FGridWorkshopEntry>> Candidates;
	Session.GetDualCandidates(4, Candidates);
	TestTrue(TEXT("Compatible partner available"), Candidates.ContainsByPredicate([MainGauche](const auto& Entry) { return Entry->Id == MainGauche; }));
	TestFalse(TEXT("Shield absent from selector"), Candidates.ContainsByPredicate([](const auto& Entry) { return Entry->Id == FName(TEXT("Weapon_RoundShield_01")); }));
	FGridWorkshopDualClock Clock;
	Clock.Start(Plan);
	TArray<FGridWorkshopDualEvent> Events;
	TArray<FGridWorkshopDualEvent> AllEvents;
	Clock.Advance(Plan, 0.f, Events);
	AllEvents.Append(Events);
	TestEqual(TEXT("Immediate main attack"), Events.Num(), 1);
	for (int32 Tick = 0; Tick < 200 && Clock.bRunning; ++Tick)
	{
		Clock.Advance(Plan, .1f, Events);
		AllEvents.Append(Events);
	}
	if (TestEqual(TEXT("Exactly four events"), AllEvents.Num(), 4))
	{
		for (int32 Index = 0; Index < 4; ++Index)
			TestTrue(TEXT("Correct hand and phase"), AllEvents[Index].StrikeIndex == Index / 2 && AllEvents[Index].bImpact == (Index % 2 != 0));
	}
	TestFalse(TEXT("Sequence completes"), Clock.bRunning);
	Clock.Advance(Plan, 1.f, Events);
	TestTrue(TEXT("No duplicate events"), Events.IsEmpty());
	Clock.Start(Plan);
	Clock.Advance(Plan, 0.f, Events);
	Clock.Stop();
	Clock.Stop();
	Clock.Advance(Plan, 1.f, Events);
	TestTrue(TEXT("Repeated stop cancels remaining events"), Events.IsEmpty() && !Clock.bRunning);
	TestTrue(TEXT("Fatal first hit omits second presentation"), Resolve(MainGauche, 4, true) && Plan.Strikes.Num() == 1 && Plan.bFirstDefeatsTarget);
	Clock.Start(Plan);
	AllEvents.Reset();
	for (int32 Tick = 0; Tick < 200 && Clock.bRunning; ++Tick)
	{
		Clock.Advance(Plan, .1f, Events);
		AllEvents.Append(Events);
	}
	TestEqual(TEXT("Fatal sequence only emits main events"), AllEvents.Num(), 2);
	Main.bHit = false;
	TestFalse(TEXT("A miss cannot defeat target in this scenario"), Resolve(MainGauche, 4, true));
	TestTrue(TEXT("Refused plan cleared"), Plan.Strikes.IsEmpty());
	TestFalse(TEXT("Shield refused"), Resolve(TEXT("Weapon_RoundShield_01"), 1));
	TestFalse(TEXT("Passive orb refused"), Resolve(TEXT("Weapon_ArcaneOrb_01"), 1));
	TestFalse(TEXT("Bow refused"), Resolve(TEXT("Weapon_RecurveBow_01"), 1));
	TestFalse(TEXT("Invalid level refused"), Resolve(MainGauche, 0));
	TestFalse(TEXT("Unknown identity refused"), Resolve(NAME_None, 1));
	TestTrue(TEXT("Selection unchanged"), Session.GetSelectedId() == FName(TEXT("Weapon_Dagger_01")) && Session.GetSelectedLevel() == 2);
	if (!TestTrue(TEXT("Select bow as main"), Session.Select(TEXT("Weapon_RecurveBow_01")))) return false;
	TestFalse(TEXT("Ranged main refused"), Resolve(MainGauche, 1));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopOrbitTest,
	"Grimrock.Editor.Items.Inspection.Orbit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopOrbitTest::RunTest(const FString&)
{
	FGridItemInspectionOrbit Orbit;
	const FVector Center(74.0, -39.0, 61.0);
	const FBoxSphereBounds Bounds(Center, FVector(35.0, 4.0, 10.0), 37.0);
	Orbit.SetBounds(Bounds, true);
	const double Distance = Orbit.GetDistance();
	const FVector Before = Orbit.CameraLocation();
	Orbit.Drag(FVector2D(160.0, -45.0));
	TestTrue(TEXT("Camera moves around object, not around itself"), !Orbit.CameraLocation().Equals(Before));
	TestTrue(TEXT("Geometric centre stays fixed"), Orbit.Target.Equals(Center));
	TestTrue(TEXT("Orbit radius stays constant"), FMath::IsNearlyEqual(FVector::Dist(Orbit.CameraLocation(), Center), Distance));
	TestTrue(TEXT("Camera faces geometric centre"), (Center - Orbit.CameraLocation()).GetSafeNormal().Equals(Orbit.Orientation.GetAxisX()));
	const FQuat AfterDrag = Orbit.Orientation;
	Orbit.SetBounds(Bounds, false);
	TestTrue(TEXT("Level change preserves orientation"), Orbit.Orientation.Equals(AfterDrag));
	TestTrue(TEXT("Level change preserves distance"), FMath::IsNearlyEqual(Orbit.GetDistance(), Distance));
	Orbit.Zoom(1.0);
	TestTrue(TEXT("Wheel forward zooms in"), Orbit.GetDistance() < Distance);
	TestTrue(TEXT("Zoom retains aim"), (Center - Orbit.CameraLocation()).GetSafeNormal().Equals(Orbit.Orientation.GetAxisX()));
	for (int32 Index = 0; Index < 100; ++Index)
	{
		Orbit.Zoom(1.0);
	}
	TestTrue(TEXT("Zoom clamps outside bounds"), FMath::IsNearlyEqual(Orbit.GetDistance(), Orbit.MinDistance()));
	TestTrue(TEXT("Optical detail zoom reaches minimum FOV"), FMath::IsNearlyEqual(Orbit.ViewFov(), FGridItemInspectionOrbit::DetailFovDegrees, 0.001));
	for (int32 Index = 0; Index < 100; ++Index)
	{
		Orbit.Zoom(-1.0);
	}
	TestTrue(TEXT("Zoom out is bounded"), FMath::IsNearlyEqual(Orbit.GetDistance(), Orbit.MaxDistance()));
	// A point on the initially visible face must follow the mouse in
	// screen space. Test directions independently, not just angle signs.
	const FVector FrontPoint = -FVector::ForwardVector;
	Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
	Orbit.Drag(FVector2D(100.0, 0.0));
	TestTrue(TEXT("Drag right moves the visible face right"), FVector::DotProduct(FrontPoint, Orbit.Orientation.GetAxisY()) > 0.0);
	Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
	Orbit.Drag(FVector2D(-100.0, 0.0));
	TestTrue(TEXT("Drag left moves the visible face left"), FVector::DotProduct(FrontPoint, Orbit.Orientation.GetAxisY()) < 0.0);
	Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
	Orbit.Drag(FVector2D(0.0, 100.0));
	TestTrue(TEXT("Drag down moves the visible face down"), FVector::DotProduct(FrontPoint, Orbit.Orientation.GetAxisZ()) < 0.0);
	Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
	Orbit.Drag(FVector2D(0.0, -100.0));
	TestTrue(TEXT("Drag up moves the visible face up"), FVector::DotProduct(FrontPoint, Orbit.Orientation.GetAxisZ()) > 0.0);

	// Rotate through both poles and the back side on each screen axis.
	// Check the actual orientation sent through the viewport rotator API.
	for (const FVector2D Axis : { FVector2D(1.0, 0.0), FVector2D(0.0, 1.0) })
	{
		Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
		const FQuat Initial = Orbit.Orientation;
		const FVector StartLocation = Orbit.CameraLocation();
		for (int32 Step = 1; Step <= 36; ++Step)
		{
			const FQuat Previous = Orbit.Orientation;
			Orbit.Drag(Axis * (10.0 / 0.35));
			const double Angle = FMath::RadiansToDegrees(Previous.AngularDistance(Orbit.Orientation));
			TestTrue(TEXT("Continuous ten-degree step, including poles"), FMath::IsNearlyEqual(Angle, 10.0, 0.001));
			TestTrue(TEXT("Quaternion survives viewport rotator conversion"), Orbit.ViewRotation().Quaternion().Equals(Orbit.Orientation, 0.001));
			TestTrue(TEXT("Centre remains in front"), (Center - Orbit.CameraLocation()).GetSafeNormal().Equals(Orbit.ViewRotation().Vector(), 0.001));
			if (Step == 18)
			{
				TestTrue(TEXT("Half-turn reaches opposite side"), (Orbit.CameraLocation() - Center).Equals(Center - StartLocation, 0.001));
			}
			if (Step == 27)
			{
				TestTrue(TEXT("Rotation continues beyond 180 degrees"), FMath::Abs(FVector::DotProduct((Orbit.CameraLocation() - Center).GetSafeNormal(), (StartLocation - Center).GetSafeNormal())) < 0.001);
			}
		}
		TestTrue(TEXT("Full 360-degree rotation returns to start"), Orbit.Orientation.Equals(Initial, 0.001));
		TestTrue(TEXT("Full turn retains radius"), Orbit.CameraLocation().Equals(StartLocation, 0.001));
	}
	Orbit.SetBounds(Bounds, true, FRotator::ZeroRotator);
	Orbit.Drag(FVector2D(0.0, 180.0 / 0.35));
	const FVector RightBefore = Orbit.Orientation.GetAxisY();
	const FVector ForwardBefore = Orbit.Orientation.GetAxisX();
	Orbit.Drag(FVector2D(100.0, 0.0));
	TestTrue(TEXT("Screen-right remains screen-right upside down"), FVector::DotProduct(-ForwardBefore, Orbit.Orientation.GetAxisY()) > 0.0);
	TestTrue(TEXT("Upside-down orbit has continuous screen basis"), FVector::DotProduct(RightBefore, Orbit.Orientation.GetAxisY()) > 0.0);
	Orbit.SetBounds(FBoxSphereBounds(FVector(-17.0, 2.0, 0.0), FVector(1.0), 2.0), true);
	TestTrue(TEXT("New object is recentered"), Orbit.Target.Equals(FVector(-17.0, 2.0, 0.0)));
	TestTrue(TEXT("Small object near clip safety"), Orbit.GetDistance() >= Orbit.MinDistance());
	Orbit.Clear();
	TestFalse(TEXT("No target after clearing"), Orbit.bReady);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopDetailNavigationTest,
	"Grimrock.Editor.Items.Inspection.DetailNavigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopDetailNavigationTest::RunTest(const FString&)
{
	FGridItemInspectionOrbit Orbit;
	const FVector Center(12.0, -37.0, 25.0);
	const FBoxSphereBounds Sword(Center, FVector(0.8, 5.0, 55.0), 56.0);
	Orbit.SetBounds(Sword, true, FRotator::ZeroRotator);
	TestTrue(TEXT("Broadside minimum follows thickness, not sword length"), FMath::IsNearlyEqual(Orbit.MinDistance(), 1.3, 0.001));
	for (int32 Index = 0; Index < 150; ++Index)
	{
		Orbit.Zoom(1.0);
	}
	TestTrue(TEXT("Physical camera reaches half a centimetre from the broadside bounds"), FMath::IsNearlyEqual(Orbit.GetDistance(), 1.3, 0.001));
	TestTrue(TEXT("Close-up has a locally safe near plane"), FGridItemInspectionOrbit::NearClipCm < FGridItemInspectionOrbit::SurfaceClearanceCm);
	TestTrue(TEXT("Extra detail is available without crossing the mesh"), Orbit.ViewFov() <= 2.001);
	const FVector CameraBefore = Orbit.CameraLocation();
	const FQuat RotationBefore = Orbit.Orientation;
	const double DistanceBefore = Orbit.GetDistance();
	Orbit.Pan(FVector2D(100.0, 80.0), 1000.0);
	const FVector Shift = Orbit.CameraLocation() - CameraBefore;
	TestTrue(TEXT("Right drag shifts camera left"), FVector::DotProduct(Shift, RotationBefore.GetAxisY()) < 0.0);
	TestTrue(TEXT("Down drag shifts camera up"), FVector::DotProduct(Shift, RotationBefore.GetAxisZ()) > 0.0);
	TestTrue(TEXT("Pan has no depth motion"), FMath::Abs(FVector::DotProduct(Shift, RotationBefore.GetAxisX())) < 0.001);
	TestTrue(TEXT("Pan retains geometric pivot"), Orbit.Target.Equals(Center));
	TestTrue(TEXT("Pan retains rotation"), Orbit.Orientation.Equals(RotationBefore));
	TestTrue(TEXT("Pan retains distance"), FMath::IsNearlyEqual(Orbit.GetDistance(), DistanceBefore));
	TestTrue(TEXT("Camera faces panned aim without forced recenter"), (Orbit.AimLocation() - Orbit.CameraLocation()).GetSafeNormal().Equals(Orbit.Orientation.GetAxisX()));
	const FVector2D SavedPan = Orbit.PanOffset;
	const double SavedFov = Orbit.ViewFov();
	Orbit.SetBounds(Sword, false);
	TestTrue(TEXT("Level change preserves pan"), Orbit.PanOffset.Equals(SavedPan));
	TestTrue(TEXT("Level change preserves detail magnification"), FMath::IsNearlyEqual(Orbit.ViewFov(), SavedFov));
	Orbit.Pan(FVector2D(-100.0, -80.0), 1000.0);
	TestTrue(TEXT("Opposite drag cancels pan"), Orbit.PanOffset.IsNearlyZero(0.001));
	Orbit.Drag(FVector2D(0.0, 90.0 / 0.35));
	TestTrue(TEXT("Close orbit remains outside longitudinal bounds"), Orbit.GetDistance() >= Orbit.MinDistance());
	TestTrue(TEXT("Longitudinal minimum uses actual depth"), FMath::IsNearlyEqual(Orbit.MinDistance(), 55.5, 0.001));
	Orbit.Pan(FVector2D(500.0, -300.0), 1000.0);
	Orbit.SetBounds(Sword, true);
	TestTrue(TEXT("Recenter clears pan"), Orbit.PanOffset.IsNearlyZero());
	TestTrue(TEXT("Recenter resets detail FOV"), FMath::IsNearlyEqual(Orbit.ViewFov(), FGridItemInspectionOrbit::DefaultFovDegrees));
	Orbit.SetBounds(FBoxSphereBounds(Center, FVector(0.2), 0.35), true, FRotator::ZeroRotator);
	for (int32 Index = 0; Index < 100; ++Index)
	{
		Orbit.Zoom(1.0);
	}
	TestTrue(TEXT("Tiny item has sub-centimetre physical viewing distance"), Orbit.GetDistance() < 1.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopCompareTest,
	"Grimrock.Editor.Items.Inspection.Compare",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopCompareTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Configured production registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("Select pilot"), Session.Select(TEXT("Weapon_StraightSword_01"))))
	{
		return false;
	}
	FGridItemInspectionView B;
	for (int32 Level = 1; Level <= 5; ++Level)
	{
		TestTrue(TEXT("Independent exact B level"), Session.ResolveComparison(Level, B));
		TestEqual(TEXT("Same item identity"), B.Item.ItemId, Session.GetSelectedId());
		TestEqual(TEXT("Exact B level"), B.Item.ItemLevel, Level);
		TestEqual(TEXT("A remains at N1"), Session.GetSelectedLevel(), 1);
	}
	TestTrue(TEXT("A can change independently"), Session.SelectLevel(3));
	TestEqual(TEXT("B retains N5 snapshot"), B.Item.ItemLevel, 5);
	TestFalse(TEXT("B rejects N6"), Session.ResolveComparison(6, B));
	TestFalse(TEXT("Invalid B clears snapshot"), B.IsValid());
	TestTrue(TEXT("Select N0"), Session.Select(TEXT("Stone")));
	TestFalse(TEXT("No invented comparison level on N0"), Session.ResolveComparison(1, B));

	FGridItemInspectionOrbit A, CameraB;
	const FBoxSphereBounds Bounds(FVector(7.0, 3.0, -4.0), FVector(1.0, 5.0, 55.0), 56.0);
	A.SetBounds(Bounds, true);
	CameraB.SetBounds(Bounds, true);
	A.Drag(FVector2D(145.0, 670.0));
	A.Zoom(14.0);
	A.Pan(FVector2D(240.0, -160.0), 800.0);
	CameraB.MatchFraming(A);
	TestTrue(TEXT("Synchronized angle"), CameraB.Orientation.Equals(A.Orientation));
	TestTrue(TEXT("Synchronized pan"), CameraB.PanOffset.Equals(A.PanOffset));
	TestTrue(TEXT("Synchronized pose"), CameraB.CameraLocation().Equals(A.CameraLocation()));
	TestTrue(TEXT("Synchronized FOV"), FMath::IsNearlyEqual(CameraB.ViewFov(), A.ViewFov()));
	CameraB.Drag(FVector2D(34.0, 11.0));
	TestFalse(TEXT("Independent view before explicit sync"), CameraB.Orientation.Equals(A.Orientation));
	A.MatchFraming(CameraB);
	TestTrue(TEXT("Bidirectional synchronization"), A.CameraLocation().Equals(CameraB.CameraLocation()));
	const FVector OtherCenter(60.0, 20.0, 4.0);
	CameraB.SetBounds(FBoxSphereBounds(OtherCenter, FVector(20.0), 35.0), true);
	CameraB.MatchFraming(A);
	TestTrue(TEXT("Different bounds retain own pivot"), CameraB.Target.Equals(OtherCenter));
	TestTrue(TEXT("Different bounds preserve safe distance"), CameraB.GetDistance() >= CameraB.MinDistance());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopContextTest,
	"Grimrock.Editor.Items.Inspection.Context",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopContextTest::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Configured registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("Select pilot"), Session.Select(TEXT("Weapon_StraightSword_01"))))
	{
		return false;
	}
	const FGridItemInspectionView A = Session.GetView();
	TestTrue(TEXT("Examination available"), FGridWorkshopContext::CanShow(A, EGridWorkshopContext::Examination));
	for (const EGridWorkshopContext Context : { EGridWorkshopContext::Examination, EGridWorkshopContext::Floor, EGridWorkshopContext::Decor })
	{
		const FGridItemInspectionView Projected = FGridWorkshopContext::Project(A, Context);
		TestTrue(TEXT("World role keeps canonical mesh"), Projected.Item.WorldMesh == A.Item.WorldMesh);
		TestTrue(TEXT("World role keeps authored transform"), Projected.Item.WorldVisualTransform.Equals(A.Item.WorldVisualTransform));
		TestEqual(TEXT("World role keeps exact level"), Projected.Item.ItemLevel, A.Item.ItemLevel);
	}
	FGridItemInspectionView Fixture = A;
	Fixture.Item.LightEmitter.bUsePointLight = false;
	TestFalse(TEXT("No invented held appearance for non-emitting weapon"), FGridWorkshopContext::CanShow(Fixture, EGridWorkshopContext::Held));
	Fixture.Item.LightEmitter.bUsePointLight = true;
	Fixture.Item.EquippedMesh = A.Item.WorldMesh;
	TestTrue(TEXT("Actual emitter mesh role available"), FGridWorkshopContext::CanShow(Fixture, EGridWorkshopContext::Held));
	TestTrue(TEXT("Held projection preserves local mesh transform"), FGridWorkshopContext::Project(Fixture, EGridWorkshopContext::Held).Item.WorldVisualTransform.Equals(A.Item.WorldVisualTransform));
	Fixture.Item.ProjectileAppearance.bEnabled = true;
	Fixture.Item.ProjectileMesh = A.Item.WorldMesh;
	Fixture.Item.ProjectileAppearance.Mode = EGridProjectileVisualMode::Stable;
	Fixture.Item.ProjectileAppearance.MeshForwardAxis = EGridProjectileForwardAxis::PositiveY;
	Fixture.Item.ProjectileAppearance.RelativeScale = FVector(0.5, 2.0, 1.0);
	const FGridItemInspectionView Flight = FGridWorkshopContext::Project(Fixture, EGridWorkshopContext::Flight);
	TestTrue(TEXT("Canonical projectile mesh"), Flight.Item.WorldMesh == Fixture.Item.ProjectileMesh);
	TestTrue(TEXT("Stable launch aligns authored tip"), Flight.Item.WorldVisualTransform.GetRotation().RotateVector(FVector::RightVector).Equals(FVector::ForwardVector));
	TestTrue(TEXT("Canonical flight scale"), Flight.Item.WorldVisualTransform.GetScale3D().Equals(Fixture.Item.ProjectileAppearance.RelativeScale));
	TestTrue(TEXT("Session definition remains unmodified"), Session.GetView().Item.WorldVisualTransform.Equals(A.Item.WorldVisualTransform));
	TestTrue(TEXT("Only technical contexts have floor"), FGridWorkshopContext::HasFloor(EGridWorkshopContext::Floor) && FGridWorkshopContext::HasFloor(EGridWorkshopContext::Decor) && !FGridWorkshopContext::HasFloor(EGridWorkshopContext::Examination));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopNativeFocusTest,
	"Grimrock.Editor.Items.Inspection.NativeFocus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopNativeFocusTest::RunTest(const FString&)
{
	auto* Presentations = NewObject<UGridActionPresentationCatalogueAsset>();
	Presentations->Presentations.AddDefaulted(2);
	Presentations->Presentations[0].PresentationId = TEXT("PRES_ARM015");
	Presentations->Presentations[1].PresentationId = TEXT("PRES_ARM014");
	const FGridWorkshopNativeFocus Impact{ EGridWorkshopNativeCatalogue::Presentation, TEXT("PRES_ARM014"), TEXT("ImpactHitVFX.ReferenceFrame") };
	FPropertyPath Path;
	if (TestTrue(TEXT("Canonical presentation and nested VFX"), Impact.Resolve(Presentations, Path)))
	{
		TestEqual(TEXT("Array element index"), Path.GetPropertyInfo(1).ArrayIndex, 1);
		TestEqual(TEXT("Exact leaf"), Path.GetLeafMostProperty().Property->GetFName(), FName(TEXT("ReferenceFrame")));
	}
	Presentations->Presentations.Swap(0, 1);
	if (TestTrue(TEXT("Resolve after reordering"), Impact.Resolve(Presentations, Path)))
		TestEqual(TEXT("Updated array index"), Path.GetPropertyInfo(1).ArrayIndex, 0);
	const FGridWorkshopNativeFocus Audio{ EGridWorkshopNativeCatalogue::Presentation, TEXT("PRES_ARM014"), TEXT("Projectile.ReleaseAudio.VolumeMultiplier") };
	TestTrue(TEXT("Nested projectile audio"), Audio.Resolve(Presentations, Path));
	const FGridWorkshopNativeFocus Motion{ EGridWorkshopNativeCatalogue::Presentation, TEXT("PRES_ARM014"), TEXT("ImpactDelaySeconds") };
	TestTrue(TEXT("Motion leaf"), Motion.Resolve(Presentations, Path));
	const FGridWorkshopNativeFocus Missing{ EGridWorkshopNativeCatalogue::Presentation, TEXT("PRES_UNKNOWN"), TEXT("ImpactHitVFX.ReferenceFrame") };
	TestFalse(TEXT("Missing identity rejected"), Missing.Resolve(Presentations, Path));
	TestFalse(TEXT("No stale path"), Path.IsValid());
	const FGridWorkshopNativeFocus BadProperty{ EGridWorkshopNativeCatalogue::Presentation, TEXT("PRES_ARM014"), TEXT("ImpactHitVFX.DoesNotExist") };
	TestFalse(TEXT("Missing property rejected"), BadProperty.Resolve(Presentations, Path));
	Presentations->Presentations[1].PresentationId = TEXT("PRES_ARM014");
	TestFalse(TEXT("Ambiguous identity rejected"), Impact.Resolve(Presentations, Path));

	auto* Visuals = NewObject<UGridWeaponVisualCatalogueAsset>();
	Visuals->VisualProfiles.AddDefaulted(2);
	Visuals->VisualProfiles[0].VisualId = TEXT("OTHER");
	Visuals->VisualProfiles[1].VisualId = TEXT("SWORD");
	const FGridWorkshopNativeFocus Visual{ EGridWorkshopNativeCatalogue::Visual, TEXT("SWORD"), TEXT("WorldMesh") };
	const FGridWorkshopNativeFocus Finish{ EGridWorkshopNativeCatalogue::Visual, TEXT("SWORD"), TEXT("BladeRoughnessDeltaN5") };
	TestTrue(TEXT("Visual mesh"), Visual.Resolve(Visuals, Path));
	TestTrue(TEXT("Authored progression endpoint"), Finish.Resolve(Visuals, Path));
	TestFalse(TEXT("Wrong catalogue rejected"), Impact.Resolve(Visuals, Path));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopTransferTest,
	"Grimrock.Editor.Items.Inspection.TransferProposal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopTransferTest::RunTest(const FString&)
{
	FGridActionPresentation Source;
	Source.PresentationId = TEXT("PRES_TEST");
	Source.ImpactHitAudio.Sounds.Add(TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Test/Sound.Sound"))));
	Source.ImpactHitVFX.Systems.Add(TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/Test/System.System"))));
	FGridWorkshopMediaChannel Channel;
	Channel.PresentationId = Source.PresentationId;
	Channel.ActionId = TEXT("AttackTest");
	Channel.Event = TEXT("ImpactHit");
	Channel.Audio = Source.ImpactHitAudio;
	Channel.VFX = Source.ImpactHitVFX;
	Channel.Restore();
	FGridWorkshopMotionTrial Motion;
	FGridActionPresentation Candidate;
	FString Diff;
	Channel.ProposedAudio.VolumeMultiplier = .75f;
	TestTrue(TEXT("Audio proposal builds"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::Audio, Candidate, Diff));
	TestEqual(TEXT("Audio changed only in candidate"), Candidate.ImpactHitAudio.VolumeMultiplier, .75f);
	TestEqual(TEXT("Native source unchanged"), Source.ImpactHitAudio.VolumeMultiplier, 1.f);
	TestTrue(TEXT("Other media retained"), Candidate.ImpactHitVFX.Systems == Source.ImpactHitVFX.Systems);
	auto Stale = Source;
	Stale.ImpactHitAudio.PitchMin = .9f;
	TestFalse(TEXT("Stale audio rejected"), GridWorkshopTransfer::BuildPresentation(Stale, Channel, Motion, EGridWorkshopTransfer::Audio, Candidate, Diff));
	Channel.ProposedVFX.LocationOffset.X = 5.;
	TestTrue(TEXT("VFX proposal builds"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::VFX, Candidate, Diff));
	TestEqual(TEXT("Position transferred"), Candidate.ImpactHitVFX.LocationOffset.X, 5.);
	Channel.ProposedVFX.Scale.X = 0.;
	TestFalse(TEXT("Zero scale rejected"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::VFX, Candidate, Diff));
	Channel.Restore();
	TestFalse(TEXT("No-op rejected"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::Audio, Candidate, Diff));
	Channel.ProposedVFX.ReferenceFrame = EGridVFXReferenceFrame::Contact;
	TestFalse(TEXT("Frame not writable"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::VFX, Candidate, Diff));
	Channel.Restore();
	Channel.ProposedAudio.Sounds.Reset();
	TestFalse(TEXT("Resources not writable"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::Audio, Candidate, Diff));
	FGridWorkshopStrikePlan Plan;
	if (TestTrue(TEXT("Native profile resolves"), FGridAttackPresentationReadModel::ProjectProfile(Source, Plan.Profile)))
	{
		Motion.Begin(Channel.ActionId, Plan);
		Motion.Proposed.ImpactDelaySeconds = .25f;
		TestTrue(TEXT("Motion proposal builds"), GridWorkshopTransfer::BuildPresentation(Source, Channel, Motion, EGridWorkshopTransfer::Motion, Candidate, Diff));
		TestEqual(TEXT("Motion delay transferred"), Candidate.ImpactDelaySeconds, .25f);
		TestFalse(TEXT("Animation not enabled by transfer"), Candidate.bAnimateHeldItem);
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopArtProgressTest,
	"Grimrock.Editor.Items.Inspection.ArtProgress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopArtProgressTest::RunTest(const FString&)
{
	TMap<FName, FGridArtRecord> Fixture;
	Fixture.Add(TEXT("ARM015"));
	auto& First = Fixture.Add(TEXT("ARM014"));
	First.Evidence = TEXT("Fiche, \"preuve\"");
	First.Notes = TEXT("Épée droite");
	for (auto& Check : First.Checks) Check = EGridArtCheck::Validated;
	TestTrue(TEXT("Complete acceptance requires evidence and checks"), First.IsReady());
	First.bAccepted = true;
	const TArray<FName> Ids = { TEXT("ARM014"), TEXT("ARM015") };
	const FString Csv = FGridWorkshopArtProgress::Serialize(Fixture);
	TMap<FName, FGridArtRecord> Parsed;
	FString Error;
	if (TestTrue(TEXT("Roundtrip"), FGridWorkshopArtProgress::Parse(Csv, Ids, Parsed, Error)))
	{
		TestEqual(TEXT("Quoted evidence"), Parsed.FindChecked(TEXT("ARM014")).Evidence, First.Evidence);
		TestEqual(TEXT("UTF8 text"), Parsed.FindChecked(TEXT("ARM014")).Notes, First.Notes);
		TestTrue(TEXT("Explicit acceptance"), Parsed.FindChecked(TEXT("ARM014")).bAccepted);
		TestFalse(TEXT("Other arm stays pending"), Parsed.FindChecked(TEXT("ARM015")).bAccepted);
		TestEqual(TEXT("Stable serialization"), FGridWorkshopArtProgress::Serialize(Parsed), Csv);
	}
	TestFalse(TEXT("Manifest mismatch rejected"), FGridWorkshopArtProgress::Parse(Csv, { TEXT("ARM014") }, Parsed, Error));
	TestFalse(TEXT("Duplicate rejected"), FGridWorkshopArtProgress::Parse(Csv.Replace(TEXT("ARM015,"), TEXT("ARM014,")), Ids, Parsed, Error));
	TestFalse(TEXT("Invalid token rejected"), FGridWorkshopArtProgress::Parse(Csv.Replace(TEXT("Validated,"), TEXT("Unknown,")), Ids, Parsed, Error));
	First.Checks[10] = EGridArtCheck::NotApplicable;
	TestFalse(TEXT("N1 cannot be N/A"), First.IsReady());
	TestFalse(TEXT("N/A level file rejected"), FGridWorkshopArtProgress::Parse(FGridWorkshopArtProgress::Serialize(Fixture), Ids, Parsed, Error));
	FGridWorkshopArtProgress Production;
	if (TestTrue(TEXT("Versioned production progress reads"), Production.Reload(Error)))
	{
		TestEqual(TEXT("Active production count"), Production.Total(), 22);
		TestNotNull(TEXT("ARM014 record"), Production.Find(TEXT("ARM014")));
		TestNotNull(TEXT("ARM015 record"), Production.Find(TEXT("ARM015")));
		TestFalse(TEXT("Opening is read-only"), Production.IsDirty());
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorItemWorkshopSortTest,
	"Grimrock.Editor.Items.Inspection.Sort",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorItemWorkshopSortTest::RunTest(const FString&)
{
	TArray<TSharedPtr<FGridWorkshopEntry>> Rows;
	const auto Add = [&Rows](const TCHAR* Id, const TCHAR* Name, const TCHAR* ARM)
	{
		auto Entry = MakeShared<FGridWorkshopEntry>();
		Entry->Id = FName(Id);
		Entry->Name = FText::FromString(Name);
		Entry->ArchetypeId = FName(ARM);
		Entry->bArmament = !Entry->ArchetypeId.IsNone();
		Rows.Add(Entry);
	};
	Add(TEXT("Weapon_StraightSword_01"), TEXT("Épée droite"), TEXT("ARM014"));
	Add(TEXT("Weapon_ShortBow_01"), TEXT("Arc court"), TEXT("ARM045"));
	Add(TEXT("Weapon_Dagger_01"), TEXT("Dague"), TEXT("ARM001"));
	Add(TEXT("Stone"), TEXT("Pierre"), TEXT("None"));
	Add(TEXT("AnotherStone"), TEXT("Pierre"), TEXT("None"));
	const auto Sort = [&Rows](EGridWorkshopSort Mode, bool bAscending)
	{
		FGridItemWorkshopSession::SortEntries(Rows, Mode, bAscending);
	};
	const auto CheckOrder = [this, &Rows](const TCHAR* Label, std::initializer_list<const TCHAR*> Expected)
	{
		if (!TestEqual(Label, Rows.Num(), static_cast<int32>(Expected.size()))) return;
		int32 Index = 0;
		for (const TCHAR* Id : Expected)
			TestEqual(FString::Printf(TEXT("%s [%d]"), Label, Index), Rows[Index++]->Id, FName(Id));
	};
	const FString PreviousLocale = FInternationalization::Get().GetCurrentLocale()->GetName();
	FInternationalization::Get().SetCurrentLocale(TEXT("fr"));
	Sort(EGridWorkshopSort::DisplayName, true);
	CheckOrder(TEXT("Localized ascending"), { TEXT("Weapon_ShortBow_01"), TEXT("Weapon_Dagger_01"), TEXT("Weapon_StraightSword_01"), TEXT("AnotherStone"), TEXT("Stone") });
	Sort(EGridWorkshopSort::DisplayName, false);
	CheckOrder(TEXT("Localized descending and tie"), { TEXT("Stone"), TEXT("AnotherStone"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_Dagger_01"), TEXT("Weapon_ShortBow_01") });
	Sort(EGridWorkshopSort::ArchetypeId, true);
	CheckOrder(TEXT("ARM ascending, others last"), { TEXT("Weapon_Dagger_01"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_ShortBow_01"), TEXT("AnotherStone"), TEXT("Stone") });
	Sort(EGridWorkshopSort::ArchetypeId, false);
	CheckOrder(TEXT("ARM descending, others last"), { TEXT("Weapon_ShortBow_01"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_Dagger_01"), TEXT("Stone"), TEXT("AnotherStone") });
	Sort(EGridWorkshopSort::ItemId, true);
	CheckOrder(TEXT("Technical ascending"), { TEXT("AnotherStone"), TEXT("Stone"), TEXT("Weapon_Dagger_01"), TEXT("Weapon_ShortBow_01"), TEXT("Weapon_StraightSword_01") });
	Sort(EGridWorkshopSort::ItemId, false);
	CheckOrder(TEXT("Technical descending"), { TEXT("Weapon_StraightSword_01"), TEXT("Weapon_ShortBow_01"), TEXT("Weapon_Dagger_01"), TEXT("Stone"), TEXT("AnotherStone") });

	FInternationalization::Get().SetCurrentLocale(PreviousLocale);
	FGridItemWorkshopSession Session;
	if (TestTrue(TEXT("Production registry"), Session.Rebuild()))
	{
		TestTrue(TEXT("Selection before sorting"), Session.Select(TEXT("Weapon_StraightSword_01")));
		TestTrue(TEXT("Level before sorting"), Session.SelectLevel(3));
		Session.Filter(TEXT(""), EGridWorkshopFilter::All, Rows);
		Sort(EGridWorkshopSort::DisplayName, true);
		TestEqual(TEXT("All objects retained"), Rows.Num(), 48);
		Session.Filter(TEXT(""), EGridWorkshopFilter::Armaments, Rows);
		Sort(EGridWorkshopSort::ArchetypeId, false);
		TestEqual(TEXT("ARM filter retained"), Rows.Num(), 22);
		Session.Filter(TEXT("ARM014"), EGridWorkshopFilter::Armaments, Rows);
		Sort(EGridWorkshopSort::DisplayName, false);
		if (TestEqual(TEXT("Search retained"), Rows.Num(), 1))
			TestEqual(TEXT("Search result identity"), Rows[0]->Id, FName(TEXT("Weapon_StraightSword_01")));
		TestEqual(TEXT("Selection unaffected"), Session.GetSelectedId(), FName(TEXT("Weapon_StraightSword_01")));
		TestEqual(TEXT("Level unaffected"), Session.GetSelectedLevel(), 3);
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridEditorPrestigeTrial, "Grimrock.Editor.Items.Inspection.PrestigeTrial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridEditorPrestigeTrial::RunTest(const FString&)
{
	FGridItemWorkshopSession Session;
	if (!TestTrue(TEXT("Registry"), Session.Rebuild()) ||
		!TestTrue(TEXT("ARM014"), Session.Select(TEXT("Weapon_StraightSword_01")))) return false;
	for (int32 Level = 1; Level <= 5; ++Level)
	{
		if (!TestTrue(TEXT("Level"), Session.SelectLevel(Level))) continue;
		const auto& Source = Session.GetView();
		const auto A = FGridWorkshopPrestigeTrial::Project(Source, 1.f, true);
		const auto B = FGridWorkshopPrestigeTrial::Project(Source, 1.f, false);
		TestEqual(TEXT("A local progression"), A.Item.VisualEffects.Effects.Num(), Level == 1 ? 0 : 1);
		if (Level > 1 && !A.Item.VisualEffects.Effects.IsEmpty())
			TestEqual(TEXT("A local strength"), A.Item.VisualEffects.Effects[0].PrestigeStrength, GridItemLevel::Progress(Level));
		TestTrue(TEXT("B same finish without aura"), B.Item.VisualEffects.Effects.IsEmpty() && B.Item.WeaponFinish == A.Item.WeaponFinish);
		const auto Half = FGridWorkshopPrestigeTrial::Project(Source, .5f, true);
		TestEqual(TEXT("Canonical endpoint active"), Source.Item.PhysicalPrestige.StrengthN5, 1.f);
		TestEqual(TEXT("Canonical effect count not modified"), Source.Item.VisualEffects.Effects.Num(), Level == 1 ? 0 : 1);
		const auto Invalid = FGridWorkshopPrestigeTrial::Project(Source, 2.f, true);
		TestEqual(TEXT("Invalid intensity retains canonical count"), Invalid.Item.VisualEffects.Effects.Num(), Source.Item.VisualEffects.Effects.Num());
		if (Level > 1 && Source.Item.VisualEffects.Effects.Num() == 1 && Half.Item.VisualEffects.Effects.Num() == 1 &&
			Invalid.Item.VisualEffects.Effects.Num() == 1)
		{
			TestEqual(TEXT("Canonical strength retained"), Source.Item.VisualEffects.Effects[0].PrestigeStrength, GridItemLevel::Progress(Level));
			TestEqual(TEXT("Invalid strength retains canonical"), Invalid.Item.VisualEffects.Effects[0].PrestigeStrength, GridItemLevel::Progress(Level));
			TestEqual(TEXT("Half local strength"), Half.Item.VisualEffects.Effects[0].PrestigeStrength, .5f * GridItemLevel::Progress(Level));
		}
	}
	if (TestTrue(TEXT("Catalyst select"), Session.Select(TEXT("Weapon_FireWand_01"))) && Session.SelectLevel(5))
	{
		const auto Projected = FGridWorkshopPrestigeTrial::Project(Session.GetView(), 1.f, false);
		TestEqual(TEXT("Catalyst unaffected by prestige switch"), Projected.Item.VisualEffects.Effects.Num(), Session.GetView().Item.VisualEffects.Effects.Num());
	}
	return !HasAnyErrors();
}

#endif
