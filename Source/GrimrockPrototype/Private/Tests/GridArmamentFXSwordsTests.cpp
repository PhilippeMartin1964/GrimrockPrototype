#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "GridCanonicalWeightTestWorld.h"
#include "NiagaraSystem.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"
#include "Runtime/Combat/GridTurnManagerComponent.h"
#include "Runtime/Monsters/GridMonsterActor.h"
#include "Runtime/Monsters/GridMonsterDefinitionAsset.h"
#include "Sound/SoundBase.h"
#include "Tests/GridCanonicalRegistryFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridArmamentFXSwordsTest, "Grimrock.RPG.ARMEMENT.FX01.SwordPilot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentFXSwordsTest::RunTest(const FString&)
{
	const FGridCanonicalRegistryFixture Fixture;
	if (!TestTrue(TEXT("Production registry loaded"), Fixture.bReady))
	{
		return false;
	}

	const FName Items[] = { TEXT("Weapon_StraightSword_01"), TEXT("Weapon_LongSword_01") };
	const FName Actions[] = { TEXT("Attack_StraightSword_01"), TEXT("Attack_LongSword_01") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Items); ++Index)
	{
		FGridPlayerAttackRequest Request;
		Request.OffensiveItemDefinitionId = Items[Index];
		Request.OffensiveEquipmentSlot = EGridEquipmentSlot::MainHand;
		Request.PresentationSource.RuntimeObjectId = FGuid::NewGuid();
		Request.PresentationSource.ItemLevel = Index == 0 ? 1 : 5;
		Request.PresentationSource.ActionId = Actions[Index];
		FGridPlayerAttackPresentationProfile Presentation;
		if (!TestTrue(TEXT("The physical sword resolves its canonical presentation"),
				FGridAttackPresentationReadModel::TryResolve(Fixture.Registry.Get(), Request, Presentation)))
		{
			continue;
		}
		TestEqual(TEXT("Four standard swings remain available"), Presentation.AttackAudio.Sounds.Num(), 4);
		TestEqual(TEXT("Four distinct follow-through cues for a miss"), Presentation.ImpactMissAudio.Sounds.Num(), 4);
		TestEqual(TEXT("Four flesh impacts are projected from the catalogue"), Presentation.ImpactFleshAudio.Sounds.Num(), 4);
		TestEqual(TEXT("Four known metal contacts are authored"), Presentation.ImpactMetalAudio.Sounds.Num(), 4);
		TestEqual(TEXT("Four known wood contacts are authored"), Presentation.ImpactWoodAudio.Sounds.Num(), 4);
		for (const FGridPlayerAttackAudioDefinition* Audio : { &Presentation.AttackAudio, &Presentation.ImpactMissAudio, &Presentation.ImpactFleshAudio,
				 &Presentation.ImpactMetalAudio, &Presentation.ImpactWoodAudio })
		{
			for (const TSoftObjectPtr<USoundBase>& Sound : Audio->Sounds)
			{
				TestNotNull(TEXT("Authored sword audio resolves"), Sound.LoadSynchronous());
			}
		}
		TestEqual(TEXT("One contact burst on a successful hit"), Presentation.ImpactHitVFX.Systems.Num(), 1);
		TestEqual(TEXT("Both pilot swords opt into the contact frame"), Presentation.ImpactHitVFX.ReferenceFrame, EGridVFXReferenceFrame::Contact);
		TestTrue(TEXT("Pilot margin points away from the surface"), Presentation.ImpactHitVFX.LocationOffset.Equals(FVector(5., 0., 0.)));
		TestTrue(TEXT("Contact uses the native unit scale and rotation"),
			Presentation.ImpactHitVFX.Scale.Equals(FVector::OneVector) && Presentation.ImpactHitVFX.RotationOffset.IsZero());
		TestTrue(TEXT("Impact is detached"), !Presentation.ImpactHitVFX.bAttachToHeldItem && Presentation.ImpactHitVFX.SocketName.IsNone());
		TestTrue(TEXT("No attack trail"), Presentation.AttackVFX.Systems.IsEmpty());
		TestFalse(TEXT("No transient sword"), Presentation.bAnimateHeldItem);
		for (const TSoftObjectPtr<UNiagaraSystem>& System : Presentation.ImpactHitVFX.Systems)
		{
			TestEqual(TEXT("Authored Niagara contact resolves to the approved shared system"), GetNameSafe(System.LoadSynchronous()),
				FString(TEXT("NS_Impact_Generic_01")));
		}
		TestTrue(TEXT("Miss does not emit a contact effect"), Presentation.ImpactMissVFX.Systems.IsEmpty());
	}
	const UGridMonsterDefinitionAsset* Rat =
		LoadObject<UGridMonsterDefinitionAsset>(nullptr, TEXT("/Game/GrimrockPrototype/Monsters/RatGiant/Data/DA_MON_RatGiant.DA_MON_RatGiant"));
	if (TestNotNull(TEXT("Production rat definition"), Rat))
	{
		TestEqual(TEXT("Exposed rat body has an authored material"), Rat->BodyImpactSurface, EGridAttackImpactSurface::Flesh);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridLongSwordSFXTest, "Grimrock.RPG.ARMEMENT.FX01.LongSwordSFX", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridLongSwordSFXTest::RunTest(const FString&)
{
	const FGridCanonicalWeightTestWorld Fixture({});
	if (!TestTrue(TEXT("Isolated world with production registry"), Fixture.World && Fixture.Scope.Registry && Fixture.Scope.Registry->IsConfigured()))
		return false;

	AActor* Owner = Fixture.World->SpawnActor<AActor>();
	AGridMonsterActor* Target = Fixture.World->SpawnActor<AGridMonsterActor>();
	if (!TestNotNull(TEXT("Presentation owner"), Owner) || !TestNotNull(TEXT("Target fixture"), Target))
		return false;
	auto* TurnManager = NewObject<UGridTurnManagerComponent>(Owner);
	auto* Presentation = NewObject<UGridPlayerAttackPresentationComponent>(Owner);
	Presentation->bNativeAudioPlaybackEnabled = false;
	Presentation->bNativeVFXSpawnEnabled = false;
	Presentation->bNativeFeedbackEnabled = false;
	if (!TestTrue(TEXT("Production presentation delegates connected"), Presentation->InitializePresentation(TurnManager)))
		return false;

	// Synthetic results exercise presentation only; no damage or combat mechanics are altered.
	auto* Body = NewObject<UGridMonsterDefinitionAsset>(Target);
	Target->MonsterDefinition = Body;
	FGridPlayerAttackRequest Request;
	Request.OffensiveItemDefinitionId = TEXT("Weapon_LongSword_01");
	Request.OffensiveEquipmentSlot = EGridEquipmentSlot::MainHand;
	Request.AttackId = TEXT("Attack_LongSword_01");
	Request.PresentationSource.ActionId = Request.AttackId;
	Request.PresentationSource.RuntimeObjectId = FGuid::NewGuid();

	struct FCue
	{
		const TCHAR* Stem;
		FGridPlayerAttackAudioDefinition FGridPlayerAttackPresentationProfile::* Channel;
	};
	const FCue Cues[] = { { TEXT("Swing_Standard"), &FGridPlayerAttackPresentationProfile::AttackAudio },
		{ TEXT("Swing_Fast"), &FGridPlayerAttackPresentationProfile::ImpactMissAudio },
		{ TEXT("Impact_Generic"), &FGridPlayerAttackPresentationProfile::ImpactHitAudio },
		{ TEXT("Impact_Flesh"), &FGridPlayerAttackPresentationProfile::ImpactFleshAudio },
		{ TEXT("Impact_Metal"), &FGridPlayerAttackPresentationProfile::ImpactMetalAudio },
		{ TEXT("Impact_Wood"), &FGridPlayerAttackPresentationProfile::ImpactWoodAudio },
		{ TEXT("Critical_Flesh"), &FGridPlayerAttackPresentationProfile::CriticalAudio } };

	for (int32 Level = 1; Level <= 5; ++Level)
	{
		Request.PresentationSource.ItemLevel = Level;
		FGridPlayerAttackPresentationProfile Profile;
		if (!TestTrue(TEXT("ARM015 resolves from its physical action at every level"),
				FGridAttackPresentationReadModel::TryResolve(Fixture.Scope.Registry, Request, Profile)))
			return false;
		TestEqual(TEXT("ARM015 motion remains disabled"), Profile.MotionStyle, EGridPlayerAttackMotionStyle::None);
		TestFalse(TEXT("ARM015 animates no physical mesh"), Profile.bAnimateHeldItem);
		TestEqual(TEXT("ARM015 authored motion duration unchanged"), Profile.MotionDurationSeconds, .18f);
		TestEqual(TEXT("ARM015 impact delay unchanged"), Profile.ImpactDelaySeconds, .16f);
		TestEqual(TEXT("ARM015 recovery unchanged"), Profile.RecoveryDelaySeconds, .18f);
		TestEqual(TEXT("ARM015 feedback duration unchanged"), Profile.FeedbackDurationSeconds, 1.25f);
		TestTrue(TEXT("ARM015 has no motion offset"), Profile.PeakLocationOffset.IsZero() && Profile.PeakRotationOffset.IsZero());
		TestTrue(TEXT("ARM015 attack and miss VFX stay empty"), Profile.AttackVFX.Systems.IsEmpty() && Profile.ImpactMissVFX.Systems.IsEmpty());
		TestEqual(TEXT("ARM015 resolves one contact system at every level"), Profile.ImpactHitVFX.Systems.Num(), 1);
		if (Profile.ImpactHitVFX.Systems.Num() == 1)
		{
			TestEqual(TEXT("ARM015 shared contact system at every level"), GetNameSafe(Profile.ImpactHitVFX.Systems[0].LoadSynchronous()),
				FString(TEXT("NS_Impact_Generic_01")));
		}
		TestEqual(TEXT("ARM015 uses contact frame at every level"), Profile.ImpactHitVFX.ReferenceFrame, EGridVFXReferenceFrame::Contact);
		TestTrue(TEXT("ARM015 contact offset is outward and independent of the held item"),
			Profile.ImpactHitVFX.LocationOffset.Equals(FVector(5., 0., 0.)) && Profile.ImpactHitVFX.RotationOffset.IsZero() &&
				Profile.ImpactHitVFX.Scale.Equals(FVector::OneVector) && !Profile.ImpactHitVFX.bAttachToHeldItem && Profile.ImpactHitVFX.SocketName.IsNone());
		TestEqual(TEXT("Critical replacement restricted to flesh"), Profile.CriticalAudioSurface, EGridAttackImpactSurface::Flesh);
		for (const FCue& Cue : Cues)
		{
			const auto& Audio = Profile.*Cue.Channel;
			if (!TestEqual(Cue.Stem, Audio.Sounds.Num(), 4))
				return false;
			for (int32 Variant = 0; Variant < 4; ++Variant)
			{
				const FString Expected = FString::Printf(TEXT("SFX_Sword_%s_%02d"), Cue.Stem, Variant + 1);
				TestEqual(TEXT("Each distinct sound resolves"), GetNameSafe(Audio.Sounds[Variant].LoadSynchronous()), Expected);
			}
		}

		struct FCase
		{
			bool bHit;
			bool bCritical;
			EGridAttackImpactSurface Surface;
			int32 Health;
			int32 Armor;
			int32 MagicArmor;
			int32 CueIndex;
		};
		const FCase Cases[] = { { false, false, EGridAttackImpactSurface::Flesh, 0, 0, 0, 1 }, { true, false, EGridAttackImpactSurface::Flesh, 2, 0, 0, 3 },
			{ true, true, EGridAttackImpactSurface::Flesh, 4, 0, 0, 6 }, { true, false, EGridAttackImpactSurface::Metal, 2, 0, 0, 4 },
			{ true, true, EGridAttackImpactSurface::Wood, 4, 0, 0, 5 }, { true, false, EGridAttackImpactSurface::Unknown, 2, 0, 0, 2 },
			{ true, true, EGridAttackImpactSurface::Flesh, 1, 1, 0, 2 }, { true, false, EGridAttackImpactSurface::Metal, 0, 2, 0, 2 },
			{ true, false, EGridAttackImpactSurface::Flesh, 0, 0, 2, 2 } };
		for (const FCase& Case : Cases)
		{
			Body->BodyImpactSurface = Case.Surface;
			Request.RequestId = FGuid::NewGuid();
			const int32 Before = Presentation->AudioPlaybackRequestCount;
			TurnManager->OnPlayerAttackRequested.Broadcast(Request);
			const auto& Start = Presentation->LastPresentationRequest;
			TestTrue(TEXT("Attack requests an authored swing"),
				Start.Event == EGridPlayerAttackPresentationEvent::Attack &&
					Profile.AttackAudio.Sounds.ContainsByPredicate(
						[&Start](const auto& Sound)
						{
							return Sound.Get() == Start.ResolvedSound.Get();
						}));
			TestEqual(TEXT("One start audio request"), Presentation->AudioPlaybackRequestCount, Before + 1);
			TestNull(TEXT("No attack-start VFX"), Start.ResolvedSystem.Get());

			FGridAttackResult Result;
			Result.bHit = Case.bHit;
			Result.bCriticalHit = Case.bCritical;
			Result.HealthDamage = Case.Health;
			Result.PhysicalArmorDamage = Case.Armor;
			Result.MagicalArmorDamage = Case.MagicArmor;
			TurnManager->OnPlayerAttackResolved.Broadcast(Request, Target, Result);
			const auto& Impact = Presentation->LastPresentationRequest;
			const auto& Expected = Profile.*Cues[Case.CueIndex].Channel;
			TestTrue(TEXT("Resolved outcome requests the correct mutually exclusive channel"),
				Impact.Event == (Case.bHit ? EGridPlayerAttackPresentationEvent::ImpactHit : EGridPlayerAttackPresentationEvent::ImpactMiss) &&
					Expected.Sounds.ContainsByPredicate(
						[&Impact](const auto& Sound)
						{
							return Sound.Get() == Impact.ResolvedSound.Get();
						}));
			TestEqual(TEXT("One impact audio request"), Presentation->AudioPlaybackRequestCount, Before + 2);
			if (!Case.bHit)
				TestNull(TEXT("Miss never resolves a Niagara system"), Impact.ResolvedSystem.Get());
			TestEqual(TEXT("Impact uses configured channel volume"), Impact.VolumeMultiplier, Expected.VolumeMultiplier);
			TestTrue(
				TEXT("Impact pitch respects configured bounds"), Impact.PitchMultiplier >= Expected.PitchMin && Impact.PitchMultiplier <= Expected.PitchMax);
		}
	}
	return !HasAnyErrors();
}

#endif
