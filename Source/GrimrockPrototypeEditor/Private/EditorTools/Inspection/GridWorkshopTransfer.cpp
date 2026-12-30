#include "GridWorkshopTransfer.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "UObject/UnrealType.h"

namespace
{
	template<typename T>
	bool Same(const T& A, const T& B)
	{
		return T::StaticStruct()->CompareScriptStruct(&A, &B, 0);
	}

	template<typename T>
	void AssignNumber(T& Field, T Value, const TCHAR* Name, FString& Changes)
	{
		if (Field == Value) return;
		Changes += FString::Printf(TEXT("%s : %.17g -> %.17g\n"), Name, static_cast<double>(Field), static_cast<double>(Value));
		Field = Value;
	}

	void AssignVector(FVector& Field, const FVector& Value, const TCHAR* Name, FString& Changes)
	{
		for (int32 I = 0; I < 3; ++I)
			AssignNumber(Field[I], Value[I], *FString::Printf(TEXT("%s.%c"), Name, TEXT("XYZ")[I]), Changes);
	}

	void AssignRotation(FRotator& Field, const FRotator& Value, const TCHAR* Name, FString& Changes)
	{
		AssignNumber(Field.Pitch, Value.Pitch, *(FString(Name) + TEXT(".Pitch")), Changes);
		AssignNumber(Field.Yaw, Value.Yaw, *(FString(Name) + TEXT(".Yaw")), Changes);
		AssignNumber(Field.Roll, Value.Roll, *(FString(Name) + TEXT(".Roll")), Changes);
	}

	// The canonical channel path is already used by native navigation.
	// Resolve only reflected struct fields of the requested exact type.
	template<typename T>
	T* FindChannel(FGridActionPresentation& Entry, const FString& Path)
	{
		TArray<FString> Parts;
		Path.ParseIntoArray(Parts, TEXT("."), false);
		UStruct* Owner = FGridActionPresentation::StaticStruct();
		void* Address = &Entry;
		for (int32 I = 0; I < Parts.Num(); ++I)
		{
			FStructProperty* Field = FindFProperty<FStructProperty>(Owner, *Parts[I]);
			if (!Field || !Field->HasAnyPropertyFlags(CPF_Edit)) return nullptr;
			Address = Field->ContainerPtrToValuePtr<void>(Address);
			Owner = Field->Struct;
		}
		return !Parts.IsEmpty() && Owner == T::StaticStruct() ? static_cast<T*>(Address) : nullptr;
	}
}

bool GridWorkshopTransfer::BuildPresentation(const FGridActionPresentation& Live, const FGridWorkshopMediaChannel& Channel,
	const FGridWorkshopMotionTrial& Motion, EGridWorkshopTransfer Kind, FGridActionPresentation& Out, FString& Changes)
{
	Out = Live;
	Changes.Reset();
	if (Channel.PresentationId.IsNone() || Live.PresentationId != Channel.PresentationId || !Live.IsValid()) return false;

	if (Kind == EGridWorkshopTransfer::Audio)
	{
		auto* Target = FindChannel<FGridAudioVariants>(Out, Channel.PropertyPath(false));
		const auto& Proposed = Channel.ProposedAudio;
		if (!Target || Target->Sounds.IsEmpty() || !Same(*Target, Channel.Audio) || !Proposed.IsValid() ||
			Proposed.Sounds != Target->Sounds) return false;
		AssignNumber(Target->VolumeMultiplier, Proposed.VolumeMultiplier, TEXT("VolumeMultiplier"), Changes);
		AssignNumber(Target->PitchMin, Proposed.PitchMin, TEXT("PitchMin"), Changes);
		AssignNumber(Target->PitchMax, Proposed.PitchMax, TEXT("PitchMax"), Changes);
	}
	else if (Kind == EGridWorkshopTransfer::VFX)
	{
		auto* Target = FindChannel<FGridVFXVariants>(Out, Channel.PropertyPath(true));
		const auto& Proposed = Channel.ProposedVFX;
		if (!Target || Target->Systems.IsEmpty() || !Same(*Target, Channel.VFX) || !Proposed.IsValid() ||
			Proposed.Systems != Target->Systems || Proposed.ReferenceFrame != Target->ReferenceFrame ||
			Proposed.bAttachToHeldItem != Target->bAttachToHeldItem) return false;
		if (Target->SocketName != Proposed.SocketName)
		{
			if (Channel.Event != TEXT("Attack") || !Target->bAttachToHeldItem) return false;
			Changes += FString::Printf(TEXT("SocketName : %s -> %s\n"), *Target->SocketName.ToString(), *Proposed.SocketName.ToString());
			Target->SocketName = Proposed.SocketName;
		}
		AssignVector(Target->LocationOffset, Proposed.LocationOffset, TEXT("LocationOffset"), Changes);
		AssignRotation(Target->RotationOffset, Proposed.RotationOffset, TEXT("RotationOffset"), Changes);
		AssignVector(Target->Scale, Proposed.Scale, TEXT("Scale"), Changes);
	}
	else if (Kind == EGridWorkshopTransfer::Motion)
	{
		FGridPlayerAttackPresentationProfile Current;
		if (Motion.ActionId.IsNone() || Motion.ActionId != Channel.ActionId ||
			!FGridAttackPresentationReadModel::ProjectProfile(Live, Current)) return false;
		const auto& Source = Motion.Source;
		const auto& Proposed = Motion.Proposed;
		if (Current.MotionStyle != Source.MotionStyle || Current.bAnimateHeldItem != Source.bAnimateHeldItem ||
			Current.MotionDurationSeconds != Source.MotionDurationSeconds || Current.ImpactDelaySeconds != Source.ImpactDelaySeconds ||
			Current.RecoveryDelaySeconds != Source.RecoveryDelaySeconds || Current.PeakLocationOffset != Source.PeakLocationOffset ||
			Current.PeakRotationOffset != Source.PeakRotationOffset || !Proposed.IsValid()) return false;
		AssignNumber(Out.ImpactDelaySeconds, Proposed.ImpactDelaySeconds, TEXT("ImpactDelaySeconds"), Changes);
		AssignNumber(Out.RecoveryDelaySeconds, Proposed.RecoveryDelaySeconds, TEXT("RecoveryDelaySeconds"), Changes);
		if (Out.bAnimateHeldItem)
		{
			AssignNumber(Out.MotionDurationSeconds, Proposed.MotionDurationSeconds, TEXT("MotionDurationSeconds"), Changes);
			AssignVector(Out.PeakLocationOffset, Proposed.PeakLocationOffset, TEXT("PeakLocationOffset"), Changes);
			AssignRotation(Out.PeakRotationOffset, Proposed.PeakRotationOffset, TEXT("PeakRotationOffset"), Changes);
		}
	}
	else return false;

	return !Changes.IsEmpty() && Out.IsValid();
}

bool GridWorkshopTransfer::BuildFinish(const UGridWeaponVisualCatalogueAsset& Catalogue, const FGridWeaponVisual& Live,
	const FGridItemInspectionView& View, const FGridWorkshopFinishTrial& Trial, FGridWeaponVisual& Out, FString& Changes)
{
	Out = Live;
	Changes.Reset();
	// Never infer an N5 endpoint from an interpolated N1-N4 trial.
	if (!View.IsValid() || View.Item.ItemLevel != GridItemLevel::MaxArmament || !Trial.Matches(View) ||
		!Live.HasLocalizedProgression() || !Live.IsLocalizedProgressionValid() ||
		!(Catalogue.ResolveEffectiveFinish(Live, GridItemLevel::MaxArmament) == View.Item.WeaponFinish)) return false;

	const auto Set = [&](EGridWorkshopFinishField Field, float& Value, const TCHAR* Name)
	{
		if (Trial.Supports(Field)) AssignNumber(Value, Trial.ProposedValue(Field), Name, Changes);
	};
	Set(EGridWorkshopFinishField::BladeRoughness, Out.BladeRoughnessDeltaN5, TEXT("BladeRoughnessDeltaN5"));
	Set(EGridWorkshopFinishField::Engraving, Out.EngravingHighlightN5, TEXT("EngravingHighlightN5"));
	Set(EGridWorkshopFinishField::Gold, Out.EngravingGoldAmountN5, TEXT("EngravingGoldAmountN5"));
	Set(EGridWorkshopFinishField::Guard, Out.GuardFinishN5, TEXT("GuardFinishN5"));
	Set(EGridWorkshopFinishField::Grip, Out.GripFinishN5, TEXT("GripFinishN5"));
	Set(EGridWorkshopFinishField::Pommel, Out.PommelFinishN5, TEXT("PommelFinishN5"));
	return !Changes.IsEmpty() && Out.IsLocalizedProgressionValid();
}
