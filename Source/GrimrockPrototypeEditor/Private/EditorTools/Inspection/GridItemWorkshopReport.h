#pragma once

#include "CoreMinimal.h"

/** Human-readable snapshot; neither format is an import contract. */
struct FGridWorkshopReport
{
	struct FRow
	{
		FString Group, Parameter, Source, Proposed, Observation;
	};
	TArray<FRow> Rows;
	// Optional source-model payload, emitted only by the workshop export.
	FString MaskSourceJson;

	void Add(FString Group, FString Parameter, FString Source = {}, FString Proposed = {}, FString Observation = {})
	{
		Rows.Add({MoveTemp(Group), MoveTemp(Parameter), MoveTemp(Source), MoveTemp(Proposed), MoveTemp(Observation)});
	}
	static FString Number(double Value) { return FString::Printf(TEXT("%.6g"), Value); }

	FString Markdown() const
	{
		FString Result = TEXT("# Grimrock — propositions artistiques\n\n")
			TEXT("Instantané local : aucun asset modifié. Proposition != réglage sauvegardé. ")
			TEXT("Une requête de lecture ne garantit ni rendu ni audibilité.\n\n")
			TEXT("| Groupe | Paramètre | Source | Proposition | Observation |\n|---|---|---|---|---|\n");
		for (const auto& Row : Rows)
			Result += TEXT("| ") + MarkdownCell(Row.Group) + TEXT(" | ") + MarkdownCell(Row.Parameter) + TEXT(" | ") +
				MarkdownCell(Row.Source) + TEXT(" | ") + MarkdownCell(Row.Proposed) + TEXT(" | ") + MarkdownCell(Row.Observation) + TEXT(" |\n");
		return Result;
	}

	FString Csv() const
	{
		FString Result = TEXT("Groupe,Paramètre,Source,Proposition,Observation\r\n");
		for (const auto& Row : Rows)
			Result += CsvCell(Row.Group) + TEXT(",") + CsvCell(Row.Parameter) + TEXT(",") +
				CsvCell(Row.Source) + TEXT(",") + CsvCell(Row.Proposed) + TEXT(",") + CsvCell(Row.Observation) + TEXT("\r\n");
		return Result;
	}

private:
	static FString MarkdownCell(FString Value)
	{
		Value.ReplaceInline(TEXT("&"), TEXT("&amp;"));
		Value.ReplaceInline(TEXT("<"), TEXT("&lt;"));
		Value.ReplaceInline(TEXT(">"), TEXT("&gt;"));
		Value.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
		Value.ReplaceInline(TEXT("|"), TEXT("&#124;"));
		Value.ReplaceInline(*FString::Chr(96), TEXT("&#96;"));
		Value.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Value.ReplaceInline(TEXT("\r"), TEXT("\n"));
		Value.ReplaceInline(TEXT("\n"), TEXT("<br>"));
		return Value;
	}

	static FString CsvCell(FString Value)
	{
		const FString Trimmed = Value.TrimStartAndEnd();
		if (!Trimmed.IsEmpty() && !Trimmed.IsNumeric() &&
			(Trimmed[0] == TCHAR('=') || Trimmed[0] == TCHAR('+') || Trimmed[0] == TCHAR('-') || Trimmed[0] == TCHAR('@')))
			Value = TEXT("'") + Value;
		Value.ReplaceInline(TEXT("\""), TEXT("\"\""));
		return TEXT("\"") + Value + TEXT("\"");
	}
};
