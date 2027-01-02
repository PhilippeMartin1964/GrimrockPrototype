#include "GridWorkshopArtProgress.h"
#include "ARMEMENT/GridWeaponPipelineManifest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

namespace
{
	const TCHAR* const Header[] = { TEXT("ArchetypeId"), TEXT("Geometry"), TEXT("PBR"), TEXT("Placement"), TEXT("Audio"), TEXT("Niagara"), TEXT("Motion"), TEXT("Contexts"), TEXT("Workshop"), TEXT("PIE"), TEXT("Documentation"), TEXT("N1"), TEXT("N2"), TEXT("N3"), TEXT("N4"), TEXT("N5"),
		TEXT("Decision"), TEXT("Evidence"), TEXT("Notes") };
	static_assert(UE_ARRAY_COUNT(Header) == FGridArtRecord::CheckCount + 4);

	bool ActiveIds(TArray<FName>& Out, FString& Error)
	{
		TArray<FGridWeaponPipelineRow> Manifest;
		if (!FGridWeaponPipelineManifest::Load(FGridWeaponPipelineManifest::DefaultFile(), Manifest, Error)) return false;
		for (const auto& Row : Manifest)
			if (Row.ProductionState == TEXT("Active")) Out.Add(FName(*Row.ArchetypeId));
		return !Out.IsEmpty();
	}

	const TCHAR* CheckToken(EGridArtCheck Check)
	{
		switch (Check)
		{
		case EGridArtCheck::Validated: return TEXT("Validated");
		case EGridArtCheck::NotApplicable: return TEXT("NA");
		default: return TEXT("Pending");
		}
	}

	FString Quote(FString Text)
	{
		Text.ReplaceInline(TEXT("\""), TEXT("\"\""));
		return TEXT("\"") + Text + TEXT("\"");
	}

	FString OneLine(FString Text)
	{
		Text.ReplaceInline(TEXT("\r"), TEXT(" "));
		Text.ReplaceInline(TEXT("\n"), TEXT(" "));
		return Text;
	}
}

const TCHAR* FGridArtRecord::CheckName(int32 Index)
{
	return Index >= 0 && Index < CheckCount ? Header[Index + 1] : TEXT("");
}

const TCHAR* FGridArtRecord::Token(EGridArtCheck Check)
{
	return CheckToken(Check);
}

int32 FGridArtRecord::Completed() const
{
	int32 Count = 0;
	for (const auto Check : Checks) Count += Check != EGridArtCheck::Pending;
	return Count;
}

bool FGridArtRecord::IsReady() const
{
	// N1–N5 and the two recipes cannot be declared not applicable.
	for (int32 I = 7; I < CheckCount; ++I)
		if (I != 9 && Checks[I] != EGridArtCheck::Validated) return false;
	return Completed() == CheckCount && !Evidence.TrimStartAndEnd().IsEmpty();
}

FString FGridWorkshopArtProgress::DefaultFile()
{
	return FPaths::Combine(FPaths::ProjectDir(), TEXT("Config/Armement/WeaponArtisticProgress.csv"));
}

bool FGridWorkshopArtProgress::Parse(const FString& Csv, const TArray<FName>& Active,
	TMap<FName, FGridArtRecord>& Out, FString& Error)
{
	Out.Reset();
	Error.Reset();
	FCsvParser Parser(Csv);
	const auto& Rows = Parser.GetRows();
	const auto Fail = [&Error](const FString& Message) { Error = Message; return false; };
	if (Rows.IsEmpty() || Rows[0].Num() != UE_ARRAY_COUNT(Header))
		return Fail(TEXT("En-tête du suivi artistique invalide."));
	for (int32 I = 0; I < UE_ARRAY_COUNT(Header); ++I)
		if (FString(Rows[0][I]) != Header[I]) return Fail(TEXT("Colonnes du suivi artistique invalides."));
	TMap<FName, FGridArtRecord> Parsed;
	for (int32 I = 1; I < Rows.Num(); ++I)
	{
		const auto& Row = Rows[I];
		if (Row.Num() != UE_ARRAY_COUNT(Header)) return Fail(TEXT("Ligne de suivi artistique invalide."));
		const FString IdText(Row[0]);
		const FName Id(*IdText);
		if (!Active.Contains(Id) || Parsed.Contains(Id)) return Fail(TEXT("Identifiant absent du manifeste actif ou dupliqué : ") + IdText);
		FGridArtRecord Record;
		for (int32 J = 0; J < FGridArtRecord::CheckCount; ++J)
		{
			const FString Token(Row[J + 1]);
			if (Token == TEXT("Validated")) Record.Checks[J] = EGridArtCheck::Validated;
			else if (Token == TEXT("NA")) Record.Checks[J] = EGridArtCheck::NotApplicable;
			else if (Token != TEXT("Pending")) return Fail(TEXT("Statut artistique inconnu : ") + Token);
			if ((J == 7 || J == 8 || J >= 10) && Record.Checks[J] == EGridArtCheck::NotApplicable)
				return Fail(TEXT("Une recette ou un niveau ne peut pas être N/A."));
		}
		const FString Decision(Row[16]);
		if (Decision != TEXT("Pending") && Decision != TEXT("Accepted")) return Fail(TEXT("Décision artistique inconnue."));
		Record.bAccepted = Decision == TEXT("Accepted");
		Record.Evidence = Row[17];
		Record.Notes = Row[18];
		// Historical global acceptance is independent of detailed checklist completeness.
		if (Record.bAccepted && Record.Evidence.TrimStartAndEnd().IsEmpty()) return Fail(TEXT("Acceptation sans preuve : ") + IdText);
		Parsed.Add(Id, MoveTemp(Record));
	}
	if (Parsed.Num() != Active.Num()) return Fail(TEXT("Le suivi ne couvre pas exactement le manifeste actif."));
	Out = MoveTemp(Parsed);
	return true;
}

FString FGridWorkshopArtProgress::Serialize(const TMap<FName, FGridArtRecord>& Records)
{
	FString Csv;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Header); ++I)
	{
		if (I) Csv += TEXT(",");
		Csv += Header[I];
	}
	Csv += TEXT("\n");
	TArray<FName> Keys;
	Records.GetKeys(Keys);
	Keys.Sort([](FName A, FName B) { return A.LexicalLess(B); });
	for (const FName Id : Keys)
	{
		const auto& Record = Records.FindChecked(Id);
		Csv += Id.ToString();
		for (const auto Check : Record.Checks) { Csv += TEXT(","); Csv += CheckToken(Check); }
		Csv += Record.bAccepted ? TEXT(",Accepted,") : TEXT(",Pending,");
		Csv += Quote(OneLine(Record.Evidence)) + TEXT(",") + Quote(OneLine(Record.Notes)) + TEXT("\n");
	}
	return Csv;
}

bool FGridWorkshopArtProgress::Reload(FString& Error)
{
	TArray<FName> Active;
	FString Csv;
	TMap<FName, FGridArtRecord> Loaded;
	if (!ActiveIds(Active, Error) || !FFileHelper::LoadFileToString(Csv, *DefaultFile()) || !Parse(Csv, Active, Loaded, Error))
	{
		if (Error.IsEmpty()) Error = TEXT("Impossible de lire le suivi artistique.");
		// Keep an existing draft intact; block writes until an explicit successful reload.
		bLoaded = false;
		return false;
	}
	Records = MoveTemp(Loaded);
	Baseline = MoveTemp(Csv);
	bLoaded = true;
	bDirty = false;
	return true;
}

bool FGridWorkshopArtProgress::Save(FString& Error)
{
	Error.Reset();
	if (!bLoaded || !bDirty) return false;
	const FString File = DefaultFile();
	FString Current;
	if (!FFileHelper::LoadFileToString(Current, *File) || Current != Baseline)
	{
		Error = TEXT("Le fichier a changé sur disque. Conservez vos notes puis rechargez le suivi avant toute nouvelle écriture.");
		return false;
	}
	const FString Csv = Serialize(Records);
	TArray<FName> Active;
	TMap<FName, FGridArtRecord> Checked;
	if (!ActiveIds(Active, Error) || !Parse(Csv, Active, Checked, Error)) return false;
	const FString Temp = File + TEXT(".") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(Csv, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		Error = TEXT("Écriture temporaire impossible.");
		IFileManager::Get().Delete(*Temp);
		return false;
	}
	// Check again immediately before replacement; no overwrite of a known concurrent edit.
	if (!FFileHelper::LoadFileToString(Current, *File) || Current != Baseline ||
		!IFileManager::Get().Move(*File, *Temp, true, false))
	{
		IFileManager::Get().Delete(*Temp);
		Error = TEXT("Remplacement du suivi refusé ou impossible.");
		return false;
	}
	Baseline = Csv;
	bDirty = false;
	return true;
}

int32 FGridWorkshopArtProgress::Accepted() const
{
	int32 Count = 0;
	for (const auto& Pair : Records) Count += Pair.Value.bAccepted;
	return Count;
}

void FGridWorkshopArtProgress::SetCheck(FName Id, int32 Index, EGridArtCheck Value)
{
	auto* Record = Records.Find(Id);
	if (!bLoaded || !Record || Index < 0 || Index >= FGridArtRecord::CheckCount || Record->Checks[Index] == Value ||
		(Value == EGridArtCheck::NotApplicable && (Index == 7 || Index == 8 || Index >= 10))) return;
	Record->Checks[Index] = Value;
	Record->bAccepted = false;
	bDirty = true;
}

void FGridWorkshopArtProgress::SetText(FName Id, bool bEvidence, const FString& Text)
{
	auto* Record = Records.Find(Id);
	if (!bLoaded || !Record) return;
	FString& Target = bEvidence ? Record->Evidence : Record->Notes;
	const FString Value = OneLine(Text);
	if (Target == Value) return;
	Target = Value;
	if (bEvidence && Target.TrimStartAndEnd().IsEmpty()) Record->bAccepted = false;
	bDirty = true;
}

bool FGridWorkshopArtProgress::SetAccepted(FName Id, bool bValue)
{
	auto* Record = Records.Find(Id);
	if (!bLoaded || !Record || (bValue && !Record->IsReady())) return false;
	if (Record->bAccepted != bValue) { Record->bAccepted = bValue; bDirty = true; }
	return true;
}
