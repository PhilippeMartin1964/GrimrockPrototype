#include "GridItemWorkshopSession.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GridItemWorkshopContext.h"
#include "Runtime/Items/GridItemLevel.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "Runtime/Combat/GridRangedAmmunitionPolicy.h"
#include "Runtime/Combat/GridDualWieldPolicy.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"

namespace
{
	float FGridWeaponFinish::* FinishMember(EGridWorkshopFinishField Field)
	{
		switch (Field)
		{
		case EGridWorkshopFinishField::BladeRoughness: return &FGridWeaponFinish::BladeRoughnessDelta;
		case EGridWorkshopFinishField::Engraving: return &FGridWeaponFinish::EngravingHighlight;
		case EGridWorkshopFinishField::Gold: return &FGridWeaponFinish::EngravingGoldAmount;
		case EGridWorkshopFinishField::Guard:
			return &FGridWeaponFinish::GuardFinish;
		case EGridWorkshopFinishField::Grip:
			return &FGridWeaponFinish::GripFinish;
		case EGridWorkshopFinishField::Pommel:
			return &FGridWeaponFinish::PommelFinish;
		default: return nullptr;
		}
	}
}

FName FGridWorkshopFinishTrial::Parameter(EGridWorkshopFinishField Field)
{
	switch (Field)
	{
	case EGridWorkshopFinishField::BladeRoughness: return TEXT("Blade_RoughnessDelta");
	case EGridWorkshopFinishField::Engraving: return TEXT("EngravingHighlight");
	case EGridWorkshopFinishField::Gold: return TEXT("EngravingGoldAmount");
	case EGridWorkshopFinishField::Guard:
		return TEXT("GuardFinish");
	case EGridWorkshopFinishField::Grip:
		return TEXT("GripFinish");
	case EGridWorkshopFinishField::Pommel:
		return TEXT("PommelFinish");
	default: return NAME_None;
	}
}

float FGridWorkshopFinishTrial::Min(EGridWorkshopFinishField Field)
{
	return Field == EGridWorkshopFinishField::BladeRoughness ? -.5f : Field == EGridWorkshopFinishField::Engraving ? 1.f : 0.f;
}

float FGridWorkshopFinishTrial::Max(EGridWorkshopFinishField Field)
{
	return Field == EGridWorkshopFinishField::BladeRoughness ? .5f : Field == EGridWorkshopFinishField::Engraving ? 2.f : 1.f;
}

void FGridWorkshopFinishTrial::Begin(const FGridItemInspectionView& View)
{
	*this = FGridWorkshopFinishTrial();
	if (!View.HasLevel() || !View.IsValid() || View.bPhysicalInstance) return;
	ItemId = View.Item.ItemId;
	Level = View.Item.ItemLevel;
	Original = Proposed = View.Item.WeaponFinish;
	if (Original.ProgressionMaterial.IsNull() || Original.ProgressionMaterialSlot.IsNone()) return;
	UStaticMesh* Mesh = View.Item.WorldMesh.LoadSynchronous();
	UMaterialInterface* Source = Original.ProgressionMaterial.LoadSynchronous();
	if (!Mesh || !Source || !Mesh->GetStaticMaterials().ContainsByPredicate([this](const FStaticMaterial& Slot)
		{ return Slot.MaterialSlotName == Original.ProgressionMaterialSlot; })) return;
	for (int32 Index = 0; Index < static_cast<int32>(EGridWorkshopFinishField::Count); ++Index)
	{
		float Value = 0.f;
		Supported[Index] = Source->GetScalarParameterValue(FMaterialParameterInfo(Parameter(static_cast<EGridWorkshopFinishField>(Index))), Value);
	}
}

bool FGridWorkshopFinishTrial::Supports(EGridWorkshopFinishField Field) const
{
	const int32 Index = static_cast<int32>(Field);
	return Index >= 0 && Index < static_cast<int32>(EGridWorkshopFinishField::Count) && Supported[Index];
}

bool FGridWorkshopFinishTrial::Set(EGridWorkshopFinishField Field, float Value)
{
	if (!Supports(Field) || !FMath::IsFinite(Value) || Value < Min(Field) || Value > Max(Field)) return false;
	Proposed.*FinishMember(Field) = Value;
	return true;
}

void FGridWorkshopFinishTrial::Reset(EGridWorkshopFinishField Field)
{
	if (auto Member = FinishMember(Field)) Proposed.*Member = Original.*Member;
}

bool FGridWorkshopFinishTrial::Matches(const FGridItemInspectionView& View) const
{
	return !ItemId.IsNone() && View.IsValid() && !View.bPhysicalInstance &&
		View.Item.ItemId == ItemId && View.Item.ItemLevel == Level && View.Item.WeaponFinish == Original;
}

FGridItemInspectionView FGridWorkshopFinishTrial::Project(const FGridItemInspectionView& View) const
{
	FGridItemInspectionView Copy = View;
	if (Matches(View)) Copy.Item.WeaponFinish = Proposed;
	return Copy;
}

float FGridWorkshopFinishTrial::OriginalValue(EGridWorkshopFinishField Field) const
{
	const auto Member = FinishMember(Field);
	return Member ? Original.*Member : 0.f;
}

float FGridWorkshopFinishTrial::ProposedValue(EGridWorkshopFinishField Field) const
{
	const auto Member = FinishMember(Field);
	return Member ? Proposed.*Member : 0.f;
}

bool FGridItemWorkshopSession::Rebuild()
{
	const FName PreviousId = SelectedId;
	const int32 PreviousLevel = SelectedLevel;
	ClearSelection();
	Entries.Reset();
	Error.Reset();
	Registry.Reset();
	GameInstance.Reset();

	UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!IsValid(Root))
	{
		Error = TEXT("DA_ItemSystem indisponible.");
		return false;
	}

	GameInstance.Reset(NewObject<UGameInstance>(GetTransientPackage(), NAME_None, RF_Transient));
	Registry.Reset(NewObject<UGridItemSubsystem>(GameInstance.Get(), NAME_None, RF_Transient));
	TArray<FString> Errors;
	if (!Registry->RegisterItemSystem(Root, Errors))
	{
		Error = FString::Join(Errors, TEXT("\n"));
		if (Error.IsEmpty())
		{
			Error = TEXT("Registre canonique invalide.");
		}
		Registry.Reset();
		return false;
	}

	TArray<FName> Ids;
	Registry->GetItemIds(Ids);
	for (FName Id : Ids)
	{
		TSharedPtr<FGridWorkshopEntry> Entry = MakeShared<FGridWorkshopEntry>();
		Entry->Id = Id;
		int32 DefaultLevel = INDEX_NONE;
		Entry->bArmament = Registry->TryGetDefaultItemLevel(Id, DefaultLevel) && DefaultLevel == 1;
		FGridItemInspectionView Default;
		Entry->bResolved = FGridItemInspectionReadModel::ResolveDefault(Registry.Get(), Id, Default);
		Entry->Name = Entry->bResolved ? Default.Item.DisplayName : FText::FromName(Id);
		Entry->ArchetypeId = Default.Item.ArchetypeId;
		Entry->bEquipment = Default.HasEquipment() && !Entry->bArmament;
		Entries.Add(Entry);
	}

	if (!PreviousId.IsNone() && Registry->ContainsItem(PreviousId))
	{
		Select(PreviousId);
		if (View.HasLevel() && GridItemLevel::IsArmament(PreviousLevel))
		{
			SelectLevel(PreviousLevel);
		}
	}
	return true;
}

bool FGridItemWorkshopSession::Select(FName Id)
{
	SelectedId = Id;
	const bool bResolved = FGridItemInspectionReadModel::ResolveDefault(Registry.Get(), Id, View);
	SelectedLevel = bResolved ? View.Item.ItemLevel : INDEX_NONE;
	return bResolved;
}

bool FGridItemWorkshopSession::SelectLevel(int32 Level)
{
	if (!View.HasLevel() || SelectedId.IsNone() || !GridItemLevel::IsArmament(Level))
	{
		return false;
	}
	SelectedLevel = Level;
	return FGridItemInspectionReadModel::ResolveExact(Registry.Get(), SelectedId, Level, View);
}

bool FGridItemWorkshopSession::ResolveComparison(int32 Level, FGridItemInspectionView& Out) const
{
	if (!View.HasLevel())
	{
		Out = FGridItemInspectionView();
		return false;
	}
	return FGridItemInspectionReadModel::ResolveExact(Registry.Get(), SelectedId, Level, Out);
}

void FGridItemWorkshopSession::ClearSelection()
{
	SelectedId = NAME_None;
	SelectedLevel = INDEX_NONE;
	View = FGridItemInspectionView();
}

void FGridItemWorkshopSession::Filter(const FString& Search, EGridWorkshopFilter Mode,
	TArray<TSharedPtr<FGridWorkshopEntry>>& Out) const
{
	Out.Reset();
	const FString Query = Search.TrimStartAndEnd();
	for (const TSharedPtr<FGridWorkshopEntry>& Entry : Entries)
	{
		const bool bCategoryMatches = Mode == EGridWorkshopFilter::All ||
			(Mode == EGridWorkshopFilter::Armaments && Entry->bArmament) ||
			(Mode == EGridWorkshopFilter::Equipment && Entry->bEquipment) ||
			(Mode == EGridWorkshopFilter::Other && !Entry->bArmament && !Entry->bEquipment);
		const bool bSearchMatches = Query.IsEmpty() || Entry->Id.ToString().Contains(Query) ||
			Entry->Name.ToString().Contains(Query) || Entry->ArchetypeId.ToString().Contains(Query);
		if (bCategoryMatches && bSearchMatches)
		{
			Out.Add(Entry);
		}
	}
}

void FGridItemWorkshopSession::SortEntries(TArray<TSharedPtr<FGridWorkshopEntry>>& Rows, EGridWorkshopSort Mode, bool bAscending)
{
	Rows.Sort([Mode, bAscending](const TSharedPtr<FGridWorkshopEntry>& A, const TSharedPtr<FGridWorkshopEntry>& B)
	{
		// Non-armaments have no ARM identifier: keep them after ARM rows in either direction.
		if (Mode == EGridWorkshopSort::ArchetypeId)
		{
			const bool bArmA = A->bArmament && !A->ArchetypeId.IsNone();
			const bool bArmB = B->bArmament && !B->ArchetypeId.IsNone();
			if (bArmA != bArmB) return bArmA;
			if (bArmA && A->ArchetypeId != B->ArchetypeId)
				return bAscending ? A->ArchetypeId.LexicalLess(B->ArchetypeId) : B->ArchetypeId.LexicalLess(A->ArchetypeId);
		}
		if (Mode != EGridWorkshopSort::ItemId)
		{
			// FText uses the current culture's collation, including accents.
			const int32 Order = A->Name.CompareToCaseIgnored(B->Name);
			if (Order != 0) return bAscending ? Order < 0 : Order > 0;
		}
		// Unique canonical identity breaks equal-name ties deterministically.
		return bAscending ? A->Id.LexicalLess(B->Id) : B->Id.LexicalLess(A->Id);
	});
}

FString FGridWorkshopMediaChannel::PropertyPath(bool bVFX) const
{
	const FString Name = Event.ToString();
	if (Name == TEXT("ProjectileStop") && !bVFX)
		return {};
	if (bVFX &&
		(Event == TEXT("ImpactFlesh") || Event == TEXT("ImpactMetal") || Event == TEXT("ImpactWood") || Event == TEXT("Critical") || Event == TEXT("Heavy")))
		return {};
	const FString Owner = Name.StartsWith(TEXT("Projectile")) ? TEXT("Projectile.") + Name.Mid(10) : Name;
	return Owner + (bVFX ? TEXT("VFX") : TEXT("Audio"));
}

bool FGridWorkshopMediaChannel::Matches(const FGridWorkshopMediaChannel& Other) const
{
	return ActionId == Other.ActionId && PresentationId == Other.PresentationId && Event == Other.Event;
}

void FGridWorkshopMediaChannel::KeepProposals(const FGridWorkshopMediaChannel& Previous)
{
	if (FGridAudioVariants::StaticStruct()->CompareScriptStruct(&Audio, &Previous.Audio, 0))
	{
		ProposedAudio = Previous.ProposedAudio;
	}
	if (FGridVFXVariants::StaticStruct()->CompareScriptStruct(&VFX, &Previous.VFX, 0))
	{
		ProposedVFX = Previous.ProposedVFX;
	}
}

void FGridWorkshopStrikePlan::ApplyMediaProposals(const TArray<TSharedPtr<FGridWorkshopMediaChannel>>& Channels)
{
	static const TPair<FName, FGridPlayerAttackAudioDefinition FGridPlayerAttackPresentationProfile::*> AudioFields[] = {
		{ TEXT("Attack"), &FGridPlayerAttackPresentationProfile::AttackAudio },
		{ TEXT("ImpactHit"), &FGridPlayerAttackPresentationProfile::ImpactHitAudio },
		{ TEXT("ImpactMiss"), &FGridPlayerAttackPresentationProfile::ImpactMissAudio },
		{ TEXT("ImpactFlesh"), &FGridPlayerAttackPresentationProfile::ImpactFleshAudio },
		{ TEXT("ImpactMetal"), &FGridPlayerAttackPresentationProfile::ImpactMetalAudio },
		{ TEXT("ImpactWood"), &FGridPlayerAttackPresentationProfile::ImpactWoodAudio },
		{ TEXT("Critical"), &FGridPlayerAttackPresentationProfile::CriticalAudio },
	};
	for (const auto& Channel : Channels)
	{
		if (Channel->PresentationId != PresentationId)
			continue;
		if (Channel->Event == TEXT("Attack"))
			AttackVFX = Channel->ProposedVFX;
		if (Channel->Event == (Result.bHit ? FName(TEXT("ImpactHit")) : FName(TEXT("ImpactMiss"))))
			ImpactVFX = Channel->ProposedVFX;
		for (const auto& Field : AudioFields)
		{
			if (Channel->Event != Field.Key)
				continue;
			auto& Audio = Profile.*Field.Value;
			const auto& Proposed = Channel->ProposedAudio;
			Audio.VolumeMultiplier = Proposed.VolumeMultiplier;
			Audio.PitchMin = Proposed.PitchMin;
			Audio.PitchMax = Proposed.PitchMax;
		}
	}
}

void FGridItemWorkshopSession::GetMediaChannels(TArray<TSharedPtr<FGridWorkshopMediaChannel>>& Out, TArray<FName>& UnresolvedBindings) const
{
	GatherMediaChannels(View, Out, UnresolvedBindings);
}

void FGridItemWorkshopSession::GatherMediaChannels(const FGridItemInspectionView& InView,
	TArray<TSharedPtr<FGridWorkshopMediaChannel>>& Out, TArray<FName>& UnresolvedBindings) const
{
	Out.Reset();
	UnresolvedBindings.Reset();
	if (!Registry.IsValid() || !InView.IsValid())
	{
		return;
	}
	const auto Add = [&Out](FName ActionId, const FGridActionPresentation& P, FName Event,
		const FGridAudioVariants& Audio, const FGridVFXVariants& VFX)
	{
		TSharedPtr<FGridWorkshopMediaChannel> Row = MakeShared<FGridWorkshopMediaChannel>();
		Row->ActionId = ActionId;
		Row->PresentationId = P.PresentationId;
		Row->Event = Event;
		Row->Audio = Audio;
		Row->VFX = VFX;
		Row->Restore();
		Out.Add(MoveTemp(Row));
	};
	for (const FGridItemActionBinding& Binding : InView.Item.AvailableActions)
	{
		FGridResolvedBoundAction Bound;
		if (!Registry->ResolveBoundAction(InView.Item, Binding.ActionId, Bound) || !Bound.Presentation.IsValid())
		{
			UnresolvedBindings.AddUnique(Binding.ActionId);
			continue;
		}
		const FGridActionPresentation& P = Bound.Presentation;
		const auto Channel = [&](FName Event, const FGridAudioVariants& Audio, const FGridVFXVariants& VFX = FGridVFXVariants())
		{
			Add(Bound.ActionId, P, Event, Audio, VFX);
		};
		Channel(TEXT("Attack"), P.AttackAudio, P.AttackVFX);
		Channel(TEXT("ImpactHit"), P.ImpactHitAudio, P.ImpactHitVFX);
		Channel(TEXT("ImpactMiss"), P.ImpactMissAudio, P.ImpactMissVFX);
		Channel(TEXT("ImpactFlesh"), P.ImpactFleshAudio);
		Channel(TEXT("ImpactMetal"), P.ImpactMetalAudio);
		Channel(TEXT("ImpactWood"), P.ImpactWoodAudio);
		Channel(TEXT("Critical"), P.CriticalAudio);
		Channel(TEXT("Heavy"), P.HeavyAudio);
		Channel(TEXT("Parry"), P.ParryAudio, P.ParryVFX);
		Channel(TEXT("Block"), P.BlockAudio, P.BlockVFX);
		Channel(TEXT("MagicalBlock"), P.MagicalBlockAudio, P.MagicalBlockVFX);
		Channel(TEXT("ProjectileRelease"), P.Projectile.ReleaseAudio, P.Projectile.ReleaseVFX);
		Channel(TEXT("ProjectileCollision"), P.Projectile.CollisionAudio, P.Projectile.CollisionVFX);
		Channel(TEXT("ProjectileStop"), FGridAudioVariants(), P.Projectile.StopVFX);
	}
	if (const FGridActionPresentation* Defense = Registry->FindEquipmentDefensePresentationForItem(InView.Item.ItemId, InView.Item.ItemLevel))
	{
		if (Defense->IsValid())
		{
			const bool bFocus = InView.Item.Weapon.Kind == EGridArmamentKind::Focus;
			if (!bFocus)
			{
				Add(NAME_None, *Defense, TEXT("Parry"), Defense->ParryAudio, Defense->ParryVFX);
				Add(NAME_None, *Defense, TEXT("Block"), Defense->BlockAudio, Defense->BlockVFX);
			}
			Add(NAME_None, *Defense, TEXT("MagicalBlock"), Defense->MagicalBlockAudio, Defense->MagicalBlockVFX);
			Out.Last()->bPreviewOnlyWithoutReserve = bFocus && InView.GetNominalMagicalArmor() <= 0;
		}
	}
}

void FGridItemWorkshopSession::GatherSourceLinks(const FGridItemInspectionView& InView, TArray<FGridWorkshopSourceLink>& Out) const
{
	Out.Reset();
	if (!InView.IsValid()) return;
	const auto Add = [&Out](const FString& Role, const FSoftObjectPath& Path)
	{
		if (!Path.IsNull()) Out.Add({Role, Path});
	};
	const auto& Item = InView.Item;
	Add(TEXT("Mesh monde"), Item.WorldMesh.ToSoftObjectPath());
	Add(TEXT("Mesh équipé"), Item.EquippedMesh.ToSoftObjectPath());
	Add(TEXT("Mesh projectile"), Item.ProjectileMesh.ToSoftObjectPath());
	Add(TEXT("Ornement monde"), Item.OrnamentMesh.ToSoftObjectPath());
	Add(TEXT("Icône"), Item.ItemIcon.ToSoftObjectPath());
	Add(TEXT("Matériau de progression"), Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath());
	for (const auto& Effect : Item.VisualEffects.Effects)
		Add(TEXT("Effet persistant / ") + Effect.EffectId.ToString(), Effect.NiagaraSystem.ToSoftObjectPath());
	for (const auto& System : Item.ProjectileAppearance.FlightVFX.Systems)
		Add(TEXT("Projectile / Flight / Niagara"), System.ToSoftObjectPath());

	TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
	TArray<FName> Unresolved;
	GatherMediaChannels(InView, Channels, Unresolved);
	for (const auto& Channel : Channels)
	{
		const FString Prefix = Channel->PresentationId.ToString() + TEXT(" / ") + Channel->Event.ToString();
		for (const auto& Sound : Channel->Audio.Sounds)
			Add(Prefix + TEXT(" / Audio"), Sound.ToSoftObjectPath());
		for (const auto& System : Channel->VFX.Systems)
			Add(Prefix + TEXT(" / Niagara"), System.ToSoftObjectPath());
	}
}

void FGridItemWorkshopSession::GetSourceLinks(TArray<FGridWorkshopSourceLink>& Out) const
{
	GatherSourceLinks(View, Out);
}

void FGridItemWorkshopSession::GetKnownItemUsers(const FSoftObjectPath& Path, TArray<FName>& Out) const
{
	Out.Reset();
	if (Path.IsNull()) return;
	TMap<FSoftObjectPath, TArray<FName>> Users;
	GatherKnownItemUsers({Path}, Users);
	if (const auto* Found = Users.Find(Path)) Out = *Found;
}

void FGridItemWorkshopSession::GatherKnownItemUsers(const TSet<FSoftObjectPath>& Paths, TMap<FSoftObjectPath, TArray<FName>>& Out) const
{
	Out.Reset();
	if (Paths.IsEmpty() || !Registry.IsValid()) return;
	TArray<FGridWorkshopSourceLink> Links;
	for (const auto& Entry : Entries)
	{
		if (!Entry->bResolved) continue;
		const int32 First = Entry->bArmament ? 1 : 0;
		const int32 Last = Entry->bArmament ? GridItemLevel::MaxArmament : 0;
		for (int32 Level = First; Level <= Last; ++Level)
		{
			FGridItemInspectionView Candidate;
			if (!FGridItemInspectionReadModel::ResolveExact(Registry.Get(), Entry->Id, Level, Candidate)) continue;
			GatherSourceLinks(Candidate, Links);
			for (const auto& Link : Links)
				if (Paths.Contains(Link.Path)) Out.FindOrAdd(Link.Path).AddUnique(Entry->Id);
		}
	}
	for (auto& Pair : Out)
		Pair.Value.Sort([](FName A, FName B) { return A.LexicalLess(B); });
}

namespace
{
bool ResolveWorkshopStrike(const UGridItemSubsystem* Registry, const FGridItemInspectionView& View,
	FName ActionId, bool bHit, bool bCritical, EGridAttackImpactSurface Surface, bool bDelayed, FGridWorkshopStrikePlan& Out)
{
	Out = FGridWorkshopStrikePlan();
	FGridResolvedBoundAction Bound;
	if (!IsValid(Registry) || !View.HasAttackStats() || !Registry->ResolveBoundAction(View.Item, ActionId, Bound) ||
		Bound.Action.Kind != EGridActionKind::Attack || Bound.Action.bRangedAttack ||
		Bound.Presentation.MotionStyle == EGridPlayerAttackMotionStyle::Throw || Bound.Presentation.Projectile.HasMedia())
	{
		return false;
	}
	FGridWorkshopStrikePlan Plan;
	Plan.PresentationId = Bound.Presentation.PresentationId;
	if (!FGridAttackPresentationReadModel::ProjectProfile(Bound.Presentation, Plan.Profile))
	{
		return false;
	}
	Plan.Result.bHit = bHit;
	Plan.Result.bCriticalHit = bHit && bCritical;
	Plan.Surface = Surface;
	Plan.AttackVFX = Bound.Presentation.AttackVFX;
	Plan.ImpactVFX = bHit ? Bound.Presentation.ImpactHitVFX : Bound.Presentation.ImpactMissVFX;
	// Single resolved attacks emit impact immediately in the current runtime.
	// Delayed audition uses the first scheduled strike's authored cadence.
	Plan.RecomputeTiming(bDelayed);
	Out = MoveTemp(Plan);
	return true;
}
}

bool FGridItemWorkshopSession::ResolveStrike(FName ActionId, bool bHit, bool bCritical, EGridAttackImpactSurface Surface,
	bool bDelayed, FGridWorkshopStrikePlan& Out) const
{
	return ResolveStrikeForView(View, ActionId, bHit, bCritical, Surface, bDelayed, Out);
}

bool FGridItemWorkshopSession::ResolveStrikeForView(const FGridItemInspectionView& InView, FName ActionId,
	bool bHit, bool bCritical, EGridAttackImpactSurface Surface, bool bDelayed, FGridWorkshopStrikePlan& Out) const
{
	return ResolveWorkshopStrike(Registry.Get(), InView, ActionId, bHit, bCritical, Surface, bDelayed, Out);
}

bool FGridItemWorkshopSession::ResolveDual(FName OffId, int32 OffLevel, const FGridAttackResult& MainResult,
	const FGridAttackResult& OffResult, EGridAttackImpactSurface Surface, bool bFirstDefeatsTarget,
	FGridWorkshopDualPlan& Out) const
{
	Out = FGridWorkshopDualPlan();
	if (!View.IsValid() || (bFirstDefeatsTarget && !MainResult.bHit)) return false;
	FGridWorkshopDualStrike Main;
	FGridWorkshopDualStrike Off;
	Main.View = View;
	Main.Hand = EGridEquipmentSlot::MainHand;
	Off.Hand = EGridEquipmentSlot::OffHand;
	if (!FGridItemInspectionReadModel::ResolveExact(Registry.Get(), OffId, OffLevel, Off.View) ||
		!FGridDualWieldPolicy::TryResolveDefinition(Registry.Get(), Main.View.Item.ItemId, Main.View.Item.ItemLevel, Main.Hand, Main.ActionId) ||
		!FGridDualWieldPolicy::TryResolveDefinition(Registry.Get(), OffId, OffLevel, Off.Hand, Off.ActionId) ||
		!ResolveWorkshopStrike(Registry.Get(), Main.View, Main.ActionId, MainResult.bHit, MainResult.bCriticalHit, Surface, true, Main.Strike) ||
		!ResolveWorkshopStrike(Registry.Get(), Off.View, Off.ActionId, OffResult.bHit, OffResult.bCriticalHit, Surface, true, Off.Strike))
	{
		return false;
	}
	const float Interval = GetDefault<UGridPlayerAttackPresentationComponent>()->MinimumStrikeStartIntervalSeconds;
	Out.bFirstDefeatsTarget = bFirstDefeatsTarget;
	Out.Strikes.Add(MoveTemp(Main));
	if (!bFirstDefeatsTarget) Out.Strikes.Add(MoveTemp(Off));
	Out.Reschedule(Interval);
	return true;
}

void FGridItemWorkshopSession::GetDualCandidates(int32 OffLevel, TArray<TSharedPtr<FGridWorkshopEntry>>& Out) const
{
	Out.Reset();
	FGridAttackResult Hit;
	Hit.bHit = true;
	for (const auto& Entry : Entries)
	{
		FGridWorkshopDualPlan Candidate;
		if (Entry->bArmament && Entry->bResolved &&
			ResolveDual(Entry->Id, OffLevel, Hit, Hit, EGridAttackImpactSurface::Unknown, false, Candidate))
		{
			Out.Add(Entry);
		}
	}
}

bool FGridItemWorkshopSession::ResolveDefense(FName Event, FGridWorkshopMediaChannel& Out) const
{
	return ResolveDefenseForView(View, Event, Out);
}

bool FGridItemWorkshopSession::ResolveDefenseForView(const FGridItemInspectionView& InView, FName Event,
	FGridWorkshopMediaChannel& Out) const
{
	Out = FGridWorkshopMediaChannel();
	if (!Registry.IsValid() || !InView.HasLevel()) return false;
	const FGridActionPresentation* Profile = Registry->FindEquipmentDefensePresentationForItem(InView.Item.ItemId, InView.Item.ItemLevel);
	if (!Profile || !Profile->IsValid()) return false;
	const bool bFocus = InView.Item.Weapon.Kind == EGridArmamentKind::Focus;
	if (bFocus && Event != FName(TEXT("MagicalBlock"))) return false;
	FGridWorkshopMediaChannel Channel;
	Channel.bPreviewOnlyWithoutReserve = bFocus && InView.GetNominalMagicalArmor() <= 0;
	Channel.PresentationId = Profile->PresentationId;
	Channel.Event = Event;
	if (Event == FName(TEXT("Parry")))
	{
		Channel.Audio = Profile->ParryAudio;
		Channel.VFX = Profile->ParryVFX;
	}
	else if (Event == FName(TEXT("Block")))
	{
		Channel.Audio = Profile->BlockAudio;
		Channel.VFX = Profile->BlockVFX;
	}
	else if (Event == FName(TEXT("MagicalBlock")))
	{
		Channel.Audio = Profile->MagicalBlockAudio;
		Channel.VFX = Profile->MagicalBlockVFX;
	}
	else return false;
	Out = MoveTemp(Channel);
	return true;
}

bool FGridItemWorkshopSession::ResolveProjectile(FName ActionId, float ContactSeconds, bool bCollision, FGridWorkshopProjectilePlan& Out) const
{
	return ResolveProjectileForView(View, ActionId, ContactSeconds, bCollision, Out);
}

bool FGridItemWorkshopSession::ResolveProjectileForView(const FGridItemInspectionView& InView, FName ActionId,
	float ContactSeconds, bool bCollision, FGridWorkshopProjectilePlan& Out) const
{
	Out = FGridWorkshopProjectilePlan();
	FGridResolvedBoundAction Bound;
	if (!Registry.IsValid() || !InView.HasAttackStats() ||
		!Registry->ResolveBoundAction(InView.Item, ActionId, Bound) || Bound.Action.Kind != EGridActionKind::Attack ||
		!Bound.Presentation.Projectile.IsValid() || !Bound.Presentation.Projectile.HasMedia() ||
		!FMath::IsFinite(ContactSeconds) || ContactSeconds < .01f || ContactSeconds > 10.f)
	{
		return false;
	}
	// A bow launches a separate canonical N0 ammunition unit. Its weapon
	// does not need the specialized flight policy of a throwing knife.
	FName ProjectileItemId = InView.Item.ItemId;
	int32 ProjectileItemLevel = InView.Item.ItemLevel;
	if (!InView.Item.Weapon.RequiredAmmoKindId.IsNone())
	{
		const FGridRangedAmmunitionRequirement Ammo = FGridRangedAmmunitionPolicy::ResolveForAttack(
			Registry.Get(), InView.Item.ItemId, InView.Item.ItemLevel, Bound.Action.bRangedAttack);
		if (!Ammo.bValid || !Ammo.bRegisteredSource || !Ammo.bRegisteredAmmunition || Ammo.AmmunitionItemId.IsNone())
		{
			return false;
		}
		ProjectileItemId = Ammo.AmmunitionItemId;
		ProjectileItemLevel = 0;
	}
	else if (!InView.Item.Weapon.Projectile.bEnabled)
	{
		return false;
	}
	FGridItemInspectionView Flight;
	if (!FGridItemInspectionReadModel::ResolveExact(Registry.Get(), ProjectileItemId, ProjectileItemLevel, Flight))
	{
		return false;
	}
	FVector AngularVelocity = FVector::ZeroVector;
	if (Flight.Item.bIsArmament)
	{
		Flight = FGridWorkshopContext::Project(Flight, EGridWorkshopContext::Flight);
		if (!Flight.IsValid()) return false;
		const FGridProjectileVisual& Appearance = Flight.Item.ProjectileAppearance;
		if (Appearance.Mode == EGridProjectileVisualMode::Spin)
		{
			AngularVelocity.Z = FMath::Max(0.f, Appearance.SpinDegreesPerSecond);
		}
		else if (Appearance.Mode == EGridProjectileVisualMode::Tumble)
		{
			FVector Axis = Appearance.TumbleAxis;
			if (Axis.ContainsNaN() || Axis.IsNearlyZero()) Axis = FVector(.65, .35, 1.);
			AngularVelocity = Axis.GetSafeNormal() * FMath::Max(0.f, Appearance.TumbleDegreesPerSecond);
		}
	}
	else
	{
		// Ranged ammunition uses its own world mesh, stable tip axis and
		// generic-throw scale, never the launcher's visual profile.
		const auto& Appearance = Flight.Item.GenericThrow;
		FVector Scale = Appearance.VisualRelativeScale.ContainsNaN() ? FVector(1.5) : Appearance.VisualRelativeScale.GetAbs();
		Scale.X = FMath::Clamp(Scale.X, .01, 100.);
		Scale.Y = FMath::Clamp(Scale.Y, .01, 100.);
		Scale.Z = FMath::Clamp(Scale.Z, .01, 100.);
		Flight.Item.WorldVisualTransform = FTransform(FGridProjectileGeometry::MeshToFlightRotation(Appearance.MeshForwardAxis),
			FVector::ZeroVector, Scale);
		Flight.Item.OrnamentMesh.Reset();
		Flight.Item.OrnamentTransform = FTransform::Identity;
	}
	if (Flight.Item.WorldMesh.IsNull()) return false;
	Out.FlightView = MoveTemp(Flight);
	// Runtime combat flight reads the trail from the offensive source.
	Out.FlightVFX = InView.Item.ProjectileAppearance.FlightVFX;
	Out.AngularVelocity = AngularVelocity;
	Out.ProjectileItemId = ProjectileItemId;
	Out.ProjectileItemLevel = ProjectileItemLevel;
	Out.Cues = Bound.Presentation.Projectile;
	Out.ContactSeconds = ContactSeconds;
	Out.bCollision = bCollision;
	return true;
}
