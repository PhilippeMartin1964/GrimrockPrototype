#pragma once

#include "CoreMinimal.h"

enum class EGridArtCheck : uint8 { Pending, Validated, NotApplicable };

struct FGridArtRecord
{
	static constexpr int32 CheckCount = 15;
	EGridArtCheck Checks[CheckCount] = {};
	bool bAccepted = false;
	FString Evidence;
	FString Notes;

	static const TCHAR* CheckName(int32 Index);
	static const TCHAR* Token(EGridArtCheck Check);
	bool IsReady() const;
	int32 Completed() const;
};

/** Editor-only, explicit human production decisions. The manifest owns membership.
 * A draft never modifies the file until Save. Invalid or externally changed files
 * fail closed, rather than replacing existing production decisions. */
class FGridWorkshopArtProgress
{
public:
	static FString DefaultFile();
	static bool Parse(const FString& Csv, const TArray<FName>& Active, TMap<FName, FGridArtRecord>& Out, FString& Error);
	static FString Serialize(const TMap<FName, FGridArtRecord>& Records);
	bool Reload(FString& Error);
	bool Save(FString& Error);
	const FGridArtRecord* Find(FName Id) const { return Records.Find(Id); }
	bool IsReady() const { return bLoaded; }
	bool IsDirty() const { return bDirty; }
	int32 Total() const { return Records.Num(); }
	int32 Accepted() const;
	void SetCheck(FName Id, int32 Index, EGridArtCheck Value);
	void SetText(FName Id, bool bEvidence, const FString& Text);
	bool SetAccepted(FName Id, bool bValue);
private:
	TMap<FName, FGridArtRecord> Records;
	FString Baseline;
	bool bLoaded = false;
	bool bDirty = false;
};
