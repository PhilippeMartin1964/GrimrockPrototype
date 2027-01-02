#include "GridItemWorkshopSession.h"
#include "GridItemWorkshopReport.h"
#include "GridWorkshopGeometry.h"
#include "GridWorkshopRecipe.h"
#include "GridItemWorkshopContext.h"
#include "GridWorkshopArtProgress.h"
#include "Materials/MaterialInstance.h"
#include "ARMEMENT/GridWeaponPipelineManifest.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EditorFramework/AssetImportData.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformProcess.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Serialization/Csv/CsvParser.h"
#include "Sound/SoundWave.h"
#include "PhysicsEngine/BodySetup.h"
#include "Runtime/Items/GridItemDefinitionAsset.h"

namespace
{
	const TCHAR* YesNo(bool bValue)
	{
		return bValue ? TEXT("Oui") : TEXT("Non");
	}

	const TCHAR* CollisionName(ECollisionTraceFlag Flag)
	{
		switch (Flag)
		{
			case CTF_UseDefault:
				return TEXT("CTF_UseDefault");
			case CTF_UseSimpleAndComplex:
				return TEXT("CTF_UseSimpleAndComplex");
			case CTF_UseSimpleAsComplex:
				return TEXT("CTF_UseSimpleAsComplex");
			case CTF_UseComplexAsSimple:
				return TEXT("CTF_UseComplexAsSimple");
			default:
				return TEXT("Mode inconnu");
		}
	}

	FString AssetPath(const FSoftObjectPath& Path)
	{
		return Path.IsNull() ? FString(TEXT("Non configuré")) : Path.ToString();
	}

	template <typename T> FString NativeStruct(const T& Value)
	{
		FString Result;
		T::StaticStruct()->ExportText(Result, &Value, nullptr, nullptr, PPF_None, nullptr);
		return Result;
	}

	FString ImportSource(const UAssetImportData* Data)
	{
		if (!Data)
			return TEXT("Non disponible");
		TArray<FString> Files;
		Data->ExtractFilenames(Files);
		return Files.IsEmpty() ? FString(TEXT("Non disponible")) : FString::Join(Files, TEXT(" ; "));
	}

	FString ParameterKey(const FMaterialParameterInfo& Info)
	{
		return FString::Printf(TEXT("%s [%d:%d]"), *Info.Name.ToString(), static_cast<int32>(Info.Association), Info.Index);
	}

	void ReportTextureRole(FGridWorkshopReport& Report, const FString& Group, const FMaterialParameterInfo& Info, const UTexture* Texture)
	{
		// Classify only the actual named parameters of the project's surface/finish materials.
		// A parameter reference alone is not proof of an active graph connection or of packing.
		const FName Name = Info.Name;
		const bool bBC = Name == TEXT("BaseColorTexture");
		const bool bNormal = Name == TEXT("NormalTexture");
		const bool bLinearMask = Name == TEXT("ORMTexture") || Name == TEXT("ProgressionMaskTexture") || Name == TEXT("EngravingMaskTexture");
		if (!bBC && !bNormal && !bLinearMask)
			return;
		const FString Role = TEXT("PBR / ") + ParameterKey(Info);
		if (!Texture)
		{
			Report.Add(Group, Role, TEXT("Non disponible"), {}, TEXT("Aucune texture résolue pour ce paramètre"));
			return;
		}
		const bool bExpectedSRGB = bBC;
		const bool bExpectedCompression = bNormal ? Texture->CompressionSettings == TC_Normalmap
			: bLinearMask                         ? Texture->CompressionSettings == TC_Masks
												  : Texture->CompressionSettings != TC_Normalmap && Texture->CompressionSettings != TC_Masks;
		Report.Add(Group, Role, bExpectedSRGB == Texture->SRGB && bExpectedCompression ? TEXT("Réglages attendus") : TEXT("À examiner"), {},
			TEXT("sRGB/compression selon le rôle ; activation, packing, couleurs et mips non prouvés"));
	}

	void ReportBaseParity(FGridWorkshopReport& Report, const FString& Group, const FGridItemInspectionView& Current)
	{
		const auto& Finish = Current.Item.WeaponFinish;
		UStaticMesh* Mesh = Current.Item.WorldMesh.LoadSynchronous();
		UMaterialInterface* Progression = Finish.ProgressionMaterial.LoadSynchronous();
		const FStaticMaterial* Slot = Mesh ? Mesh->GetStaticMaterials().FindByPredicate(
												 [&](const FStaticMaterial& S)
												 {
													 return S.MaterialSlotName == Finish.ProgressionMaterialSlot;
												 })
										   : nullptr;
		const UMaterialInterface* Base = Slot ? Slot->MaterialInterface.Get() : nullptr;
		if (!Base || !Progression)
		{
			Report.Add(Group, TEXT("Parité PBR base/progression"), TEXT("Non disponible"), {}, TEXT("Slot ou matériau non résolu"));
			return;
		}
		TArray<FMaterialParameterInfo> Infos;
		TArray<FGuid> Ids;
		TArray<FString> Differences;
		int32 Compared = 0;
		const auto IsFinishParam = [](FName Name)
		{
			for (int32 I = 0; I < static_cast<int32>(EGridWorkshopFinishField::Count); ++I)
				if (Name == FGridWorkshopFinishTrial::Parameter(static_cast<EGridWorkshopFinishField>(I)))
					return true;
			return Name == TEXT("ProgressionMaskTexture") || Name == TEXT("EngravingMaskTexture") || Name == TEXT("FinishPommelAxis") ||
				Name == TEXT("FinishPommelSplit") || Name == TEXT("FinishPommelHalfWidth") || Name == TEXT("FinishFittingsStart");
		};
		const auto Compare = [&](const TCHAR* Type, const auto& Read)
		{
			for (const auto& Info : Infos)
			{
				if (IsFinishParam(Info.Name))
					continue;
				++Compared;
				if (!Read(Info))
					Differences.Add(FString(Type) + TEXT("/") + ParameterKey(Info));
			}
			Infos.Reset();
			Ids.Reset();
		};
		Base->GetAllScalarParameterInfo(Infos, Ids);
		Compare(TEXT("scalar"),
			[&](const auto& I)
			{
				float A = 0, B = 0;
				return Base->GetScalarParameterValue(I, A) && Progression->GetScalarParameterValue(I, B) && A == B;
			});
		Base->GetAllVectorParameterInfo(Infos, Ids);
		Compare(TEXT("vector"),
			[&](const auto& I)
			{
				FLinearColor A, B;
				return Base->GetVectorParameterValue(I, A) && Progression->GetVectorParameterValue(I, B) && A == B;
			});
		Base->GetAllTextureParameterInfo(Infos, Ids);
		Compare(TEXT("texture"),
			[&](const auto& I)
			{
				UTexture* A = nullptr;
				UTexture* B = nullptr;
				return Base->GetTextureParameterValue(I, A) && Progression->GetTextureParameterValue(I, B) && A == B;
			});
		Base->GetAllStaticSwitchParameterInfo(Infos, Ids);
		Compare(TEXT("switch"),
			[&](const auto& I)
			{
				bool A = false, B = false;
				FGuid GA, GB;
				return Base->GetStaticSwitchParameterValue(I, A, GA) && Progression->GetStaticSwitchParameterValue(I, B, GB) && A == B;
			});
		Differences.Sort();
		Report.Add(Group, TEXT("Parité PBR base/progression"), FString::Printf(TEXT("%d/%d paramètres de base égaux"), Compared - Differences.Num(), Compared),
			{},
			Compared == 0               ? TEXT("Non disponible : aucun paramètre de base exposé")
				: Differences.IsEmpty() ? TEXT("Valeurs exposées uniquement, pas équivalence des graphes")
										: FString::Join(Differences, TEXT(" ; ")));
	}

	/** Inspect each distinct physical asset once; all level-specific roles remain in the report. */
	struct FPreflightAssets
	{
		FGridWorkshopReport& Report;
		IAssetRegistry& Registry;
		TSet<FSoftObjectPath> Paths;
		TSet<FSoftObjectPath> InspectedMeshes, InspectedMaterials, InspectedTextures, InspectedSounds, InspectedSystems;
		TMap<FString, TArray<FString>> SfxCandidateNames;
		bool bSfxManifestRead = false;

		void ReadSfxManifest()
		{
			FString Csv;
			const FString Relative = TEXT("docs/Design/ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.csv");
			if (FFileHelper::LoadFileToString(Csv, *FPaths::Combine(FPaths::ProjectDir(), Relative)))
			{
				FCsvParser Parser(Csv);
				const auto& Rows = Parser.GetRows();
				if (Rows.Num() > 1 && Rows[0].Num() == 8 && FString(Rows[0][0]) == TEXT("OriginalWav") && FString(Rows[0][1]) == TEXT("UnrealWav") &&
					FString(Rows[0][7]) == TEXT("MappingStatus"))
				{
					bSfxManifestRead = true;
					for (int32 I = 1; I < Rows.Num(); ++I)
					{
						const auto& Cells = Rows[I];
						if (Cells.Num() != 8 || FString(Cells[1]).IsEmpty())
						{
							bSfxManifestRead = false;
							SfxCandidateNames.Reset();
							break;
						}
						SfxCandidateNames.FindOrAdd(FPaths::GetBaseFilename(Cells[1])).Add(FString(Cells[0]) + TEXT(" [") + Cells[7] + TEXT("]"));
					}
				}
			}
			Report.Add(TEXT("Préflight / Provenance médias"), TEXT("Manifeste SFX01"), bSfxManifestRead ? Relative : TEXT("Non disponible"), {},
				TEXT("Correspondance de nom documentaire uniquement ; aucun fournisseur ni droit commercial déduit"));
		}

		void Sound(const TSoftObjectPtr<USoundBase>& Reference)
		{
			if (Reference.IsNull() || InspectedSounds.Contains(Reference.ToSoftObjectPath()))
				return;
			const FSoftObjectPath Path = Reference.ToSoftObjectPath();
			InspectedSounds.Add(Path);
			Paths.Add(Path);
			const FString Group = TEXT("Préflight / Audio / ") + Path.ToString();
			const USoundBase* Audio = Reference.LoadSynchronous();
			Report.Add(Group, TEXT("Lecture native"), Audio ? Audio->GetClass()->GetName() : TEXT("Non résolue"));
			if (!Audio)
				return;
			const float Duration = Audio->GetDuration();
			Report.Add(Group, TEXT("Durée native (s)"),
				Audio->IsLooping() || !FMath::IsFinite(Duration) || Duration < 0.f ? FString(TEXT("Non déterminée / boucle"))
																				   : FGridWorkshopReport::Number(Duration),
				{}, TEXT("Métadonnée, pas durée audible ni cadence effective avec pitch"));
			const USoundWave* Wave = Cast<USoundWave>(Audio);
			Report.Add(
				Group, TEXT("Import"), ImportSource(Wave ? Wave->AssetImportData : nullptr), {}, TEXT("Chemin déclaré, fichier et justificatifs non vérifiés"));
			const auto* Matches = SfxCandidateNames.Find(Audio->GetName());
			Report.Add(Group, TEXT("SFX01 / nom candidat"),
				!bSfxManifestRead ? FString(TEXT("Manifeste non disponible"))
					: !Matches    ? FString(TEXT("Aucune correspondance de nom"))
								  : FString::Join(*Matches, TEXT(" ; ")),
				{},
				Matches && Matches->Num() > 1 ? TEXT("Ambigu : vérifier les sources effectives")
											  : TEXT("Nom UE seul : ne prouve ni l'origine ni la licence ; vérifier le justificatif"));
		}

		void Niagara(const TSoftObjectPtr<UNiagaraSystem>& Reference)
		{
			if (Reference.IsNull() || InspectedSystems.Contains(Reference.ToSoftObjectPath()))
				return;
			const FSoftObjectPath Path = Reference.ToSoftObjectPath();
			InspectedSystems.Add(Path);
			Paths.Add(Path);
			const UNiagaraSystem* System = Reference.LoadSynchronous();
			Report.Add(TEXT("Préflight / Niagara / ") + Path.ToString(), TEXT("Lecture native"), System ? System->GetClass()->GetName() : TEXT("Non résolue"),
				{}, TEXT("Visibilité, durée et lifecycle à prouver en lecture réelle ; pas d'origine ni de licence déduite"));
		}

		void Reference(const FString& Group, const FString& Role, const FSoftObjectPath& Path)
		{
			if (!Path.IsNull())
				Paths.Add(Path);
			Report.Add(Group, Role, AssetPath(Path), {},
				Path.IsNull()                                       ? TEXT("Absence de référence (pas un échec en soi)")
					: Registry.GetAssetByObjectPath(Path).IsValid() ? TEXT("Référencé dans Asset Registry")
																	: TEXT("Incohérence : référence non trouvée dans Asset Registry"));
		}

		void Texture(UTexture* Texture)
		{
			if (!Texture)
				return;
			const FSoftObjectPath Path(Texture);
			if (InspectedTextures.Contains(Path))
				return;
			InspectedTextures.Add(Path);
			Paths.Add(Path);
			const FString Group = TEXT("Préflight / Texture / ") + Path.ToString();
			Report.Add(Group, TEXT("Import"), ImportSource(Texture->AssetImportData), {}, TEXT("Chemin déclaré, existence externe non vérifiée"));
			Report.Add(Group, TEXT("sRGB"), YesNo(Texture->SRGB));
			Report.Add(Group, TEXT("Compression"), UEnum::GetValueAsString(Texture->CompressionSettings.GetValue()));
			if (const UTexture2D* T = Cast<UTexture2D>(Texture))
				Report.Add(Group, TEXT("Dimensions (pixels)"), FString::Printf(TEXT("%d × %d"), T->GetSizeX(), T->GetSizeY()));
			else
				Report.Add(Group, TEXT("Dimensions (pixels)"), TEXT("Non disponible pour ce type"));
		}

		void Material(const FSoftObjectPath& Path)
		{
			if (Path.IsNull() || InspectedMaterials.Contains(Path))
				return;
			InspectedMaterials.Add(Path);
			Paths.Add(Path);
			const FString Group = TEXT("Préflight / Matériau / ") + Path.ToString();
			const UMaterialInterface* Mat = Cast<UMaterialInterface>(Path.TryLoad());
			if (!Mat)
			{
				Report.Add(Group, TEXT("Lecture"), TEXT("Non disponible"));
				return;
			}
			if (const UMaterialInstance* MI = Cast<UMaterialInstance>(Mat))
				Reference(Group, TEXT("Parent"), FSoftObjectPath(MI->Parent.Get()));
			else
				Report.Add(Group, TEXT("Parent"), TEXT("Matériau de base"));
			TArray<FMaterialParameterInfo> Infos;
			TArray<FGuid> Ids;
			const auto Sort = [&]()
			{
				Infos.Sort(
					[](const auto& A, const auto& B)
					{
						return ParameterKey(A) < ParameterKey(B);
					});
			};
			Mat->GetAllScalarParameterInfo(Infos, Ids);
			Sort();
			for (const auto& Info : Infos)
			{
				float Value = 0.f;
				Report.Add(Group, TEXT("Scalar / ") + ParameterKey(Info),
					Mat->GetScalarParameterValue(Info, Value) ? FGridWorkshopReport::Number(Value) : FString(TEXT("Non disponible")));
			}
			Infos.Reset();
			Ids.Reset();
			Mat->GetAllVectorParameterInfo(Infos, Ids);
			Sort();
			for (const auto& Info : Infos)
			{
				FLinearColor Value;
				Report.Add(Group, TEXT("Vector / ") + ParameterKey(Info),
					Mat->GetVectorParameterValue(Info, Value) ? Value.ToString() : FString(TEXT("Non disponible")));
			}
			Infos.Reset();
			Ids.Reset();
			Mat->GetAllTextureParameterInfo(Infos, Ids);
			Sort();
			for (const auto& Info : Infos)
			{
				UTexture* Value = nullptr;
				const bool bRead = Mat->GetTextureParameterValue(Info, Value);
				Report.Add(Group, TEXT("Texture / ") + ParameterKey(Info), bRead ? AssetPath(FSoftObjectPath(Value)) : FString(TEXT("Non disponible")));
				Texture(Value);
				ReportTextureRole(Report, Group, Info, Value);
			}
			Infos.Reset();
			Ids.Reset();
			Mat->GetAllStaticSwitchParameterInfo(Infos, Ids);
			Sort();
			for (const auto& Info : Infos)
			{
				bool Value = false;
				FGuid Guid;
				Report.Add(Group, TEXT("Static switch / ") + ParameterKey(Info),
					Mat->GetStaticSwitchParameterValue(Info, Value, Guid) ? FString(YesNo(Value)) : FString(TEXT("Non disponible")));
			}
			Report.Add(Group, TEXT("Portée"), TEXT("Paramètres exposés résolus, hors MID et textures non paramétrées"));
		}

		void Mesh(const FSoftObjectPath& Path, bool bIncludeMaskSource = false)
		{
			if (Path.IsNull() || InspectedMeshes.Contains(Path))
				return;
			InspectedMeshes.Add(Path);
			Paths.Add(Path);
			const FString Group = TEXT("Préflight / Mesh / ") + Path.ToString();
			UStaticMesh* Mesh = Cast<UStaticMesh>(Path.TryLoad());
			if (!Mesh)
			{
				Report.Add(Group, TEXT("Lecture"), TEXT("Non disponible"));
				return;
			}
			Report.Add(Group, TEXT("Import"), ImportSource(Mesh->GetAssetImportData()), {}, TEXT("Chemin déclaré, existence externe non vérifiée"));
			Report.Add(Group, TEXT("Dimensions locales XYZ (cm)"), (Mesh->GetBounds().BoxExtent * 2.0).ToString(), {},
				TEXT("AABB du mesh : aucun redressement automatique"));
			Report.Add(Group, TEXT("Centre local (cm)"), Mesh->GetBounds().Origin.ToString());
			Report.Add(Group, TEXT("LOD"), FString::FromInt(Mesh->GetNumLODs()));
			if (Mesh->GetNumLODs() > 0)
				Report.Add(Group, TEXT("LOD0 triangles / sommets / UV"),
					FString::Printf(TEXT("%d / %d / %d"), Mesh->GetNumTriangles(0), Mesh->GetNumVertices(0), Mesh->GetNumUVChannels(0)));
			GridWorkshopGeometry::Inspect(*Mesh, Group, Report, bIncludeMaskSource ? &Report.MaskSourceJson : nullptr);
			const UBodySetup* Body = Mesh->GetBodySetup();
			Report.Add(Group, TEXT("Collision"),
				Body ? FString::Printf(TEXT("%s / formes simples : %d"), CollisionName(Body->CollisionTraceFlag.GetValue()), Body->AggGeom.GetElementCount())
					 : FString(TEXT("Non disponible")));
			Report.Add(Group, TEXT("Sockets"), FString::FromInt(Mesh->Sockets.Num()));
			for (const UStaticMeshSocket* Socket : Mesh->Sockets)
				if (Socket)
					Report.Add(Group, TEXT("Socket / ") + Socket->SocketName.ToString(),
						FTransform(Socket->RelativeRotation, Socket->RelativeLocation, Socket->RelativeScale).ToString());
			const auto& Slots = Mesh->GetStaticMaterials();
			for (int32 I = 0; I < Slots.Num(); ++I)
			{
				const FSoftObjectPath MaterialPath(Slots[I].MaterialInterface.Get());
				Reference(Group, FString::Printf(TEXT("Slot %d / %s"), I, *Slots[I].MaterialSlotName.ToString()), MaterialPath);
				Material(MaterialPath);
			}
		}
	};
}

void FGridItemWorkshopSession::AppendPreflight(FGridWorkshopReport& Report, bool bIncludeMaskSource) const
{
	const FString Meta = TEXT("Préflight / Identité");
	if (!View.HasLevel() || !Registry.IsValid())
	{
		Report.Add(Meta, TEXT("Couverture"), TEXT("Non applicable : sélectionner un ARM résolu"));
		return;
	}
	Report.Add(
		Meta, TEXT("Contrat"), TEXT("ARMEMENT-PRODUCTION01.6"), {}, TEXT("Lecture seule ; aucune proposition, recette ou validation artistique automatique"));
	Report.Add(Meta, TEXT("ARM"), View.Item.ArchetypeId.ToString());
	Report.Add(Meta, TEXT("ItemId"), SelectedId.ToString());
	int32 GitCode = -1;
	FString Sha;
	FPlatformProcess::ExecProcess(
		TEXT("git.exe"), *FString::Printf(TEXT("-C \"%s\" rev-parse HEAD"), *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())), &GitCode, &Sha, nullptr);
	Report.Add(Meta, TEXT("Git HEAD"), GitCode == 0 ? Sha.TrimStartAndEnd() : FString(TEXT("Non disponible")), {},
		TEXT("Instantané local : modifications non commitées ou en mémoire possibles ; UTC dans Identité"));
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	const UGridItemDefinitionAsset* Definition = nullptr;
	if (Root)
		for (const auto& Candidate : Root->ItemDefinitions)
			if (Candidate && Candidate->ItemId == SelectedId)
			{
				Definition = Candidate;
				break;
			}
	Report.Add(Meta, TEXT("ItemSystem"), AssetPath(FSoftObjectPath(Root)));
	Report.Add(Meta, TEXT("ItemDefinition"), AssetPath(FSoftObjectPath(Definition)));
	Report.Add(Meta, TEXT("WeaponCatalogue"), AssetPath(FSoftObjectPath(Root ? Root->WeaponCatalogue.Get() : nullptr)));
	Report.Add(Meta, TEXT("WeaponVisualCatalogue"), AssetPath(FSoftObjectPath(Root ? Root->WeaponVisualCatalogue.Get() : nullptr)));
	Report.Add(Meta, TEXT("ActionCatalogue"), AssetPath(FSoftObjectPath(Root ? Root->ActionCatalogue.Get() : nullptr)));
	Report.Add(Meta, TEXT("ActionPresentationCatalogue"), AssetPath(FSoftObjectPath(Root ? Root->ActionPresentationCatalogue.Get() : nullptr)));
	TArray<FGridWeaponPipelineRow> Manifest;
	FString ManifestError;
	const bool bManifestRead = FGridWeaponPipelineManifest::Load(FGridWeaponPipelineManifest::DefaultFile(), Manifest, ManifestError);
	const auto* Row = bManifestRead ? FGridWeaponPipelineManifest::Find(Manifest, View.Item.ArchetypeId.ToString()) : nullptr;
	Report.Add(Meta, TEXT("Manifeste / ItemPath"), Row ? Row->ItemPath : FString(TEXT("Non disponible")), {},
		Row && Definition ? (Row->ItemPath == FSoftObjectPath(Definition).ToString() && Row->ItemDefinitionId == SelectedId.ToString()
									? TEXT("Conforme à la définition native")
									: TEXT("Incohérence avec la définition native"))
						  : ManifestError);
	const FGridWeaponVisual* Visual = Root && Root->WeaponVisualCatalogue ? Root->WeaponVisualCatalogue->FindForArchetype(View.Item.ArchetypeId) : nullptr;
	if (Visual)
	{
		const FString Group = TEXT("Préflight / Endpoints natifs");
		Report.Add(Group, TEXT("Famille"), Visual->FamilyTag.ToString());
		Report.Add(Group, TEXT("BladeRoughnessDeltaN5"), FGridWorkshopReport::Number(Visual->BladeRoughnessDeltaN5));
		Report.Add(Group, TEXT("EngravingHighlightN5"), FGridWorkshopReport::Number(Visual->EngravingHighlightN5));
		Report.Add(Group, TEXT("EngravingGoldAmountN5"), FGridWorkshopReport::Number(Visual->EngravingGoldAmountN5));
		Report.Add(Group, TEXT("GuardFinishN5"), FGridWorkshopReport::Number(Visual->GuardFinishN5));
		Report.Add(Group, TEXT("GripFinishN5"), FGridWorkshopReport::Number(Visual->GripFinishN5));
		Report.Add(Group, TEXT("PommelFinishN5"), FGridWorkshopReport::Number(Visual->PommelFinishN5));
		Report.Add(Group, TEXT("PhysicalPrestige"), NativeStruct(Visual->PhysicalPrestige));
	}
	else
		Report.Add(Meta, TEXT("Profil visuel"), TEXT("Non disponible"));

	FGridWorkshopArtProgress Progress;
	FString ProgressError;
	const bool bProgressRead = Progress.Reload(ProgressError);
	const FGridArtRecord* Record = bProgressRead ? Progress.Find(View.Item.ArchetypeId) : nullptr;
	Report.Add(Meta, TEXT("Registre artistique"), Record ? (Record->bAccepted ? TEXT("Accepted") : TEXT("Non accepté")) : TEXT("Non disponible"), {},
		Record ? FString::Printf(TEXT("%d/%d contrôles renseignés"), Record->Completed(), FGridArtRecord::CheckCount) : ProgressError);
	if (Record)
	{
		Report.Add(Meta, TEXT("Preuves enregistrées"), Record->Evidence);
		Report.Add(Meta, TEXT("Notes enregistrées"), Record->Notes);
	}
	Report.Add(Meta, TEXT("Licences et sources externes"), TEXT("Non vérifiées automatiquement"), {},
		TEXT("Consulter la fiche individuelle et les justificatifs ; aucun droit déduit d'un chemin UE"));

	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	AR.WaitForCompletion();
	FPreflightAssets Assets{ Report, AR };
	Assets.ReadSfxManifest();
	int32 Resolved = 0;
	TArray<FGridWorkshopRecipeLevel> RecipeLevels;
	for (int32 Level = 1; Level <= GridItemLevel::MaxArmament; ++Level)
	{
		const FString Group = FString::Printf(TEXT("Préflight / N%d"), Level);
		FGridItemInspectionView Current;
		const bool bResolved = ResolveComparison(Level, Current);
		auto& Recipe = RecipeLevels.AddDefaulted_GetRef();
		Recipe.Level = Level;
		Recipe.bResolved = bResolved;
		Report.Add(Group, TEXT("Résolution exacte"), bResolved ? TEXT("Résolu") : TEXT("Non disponible"));
		if (!bResolved)
			continue;
		++Resolved;
		const auto& Item = Current.Item;
		Recipe.VisualId = Item.VisualId.ToString();
		Recipe.WorldMesh = AssetPath(Item.WorldMesh.ToSoftObjectPath());
		Recipe.WeightKg = FGridWorkshopReport::Number(Item.WeightKg);
		Recipe.bLocalProgression = Visual && Visual->HasLocalizedProgression();
		Recipe.Prestige = Item.PhysicalPrestige.ResolveStrength(Level);
		Recipe.PersistentEffects = Item.VisualEffects.Effects.Num();
		Report.Add(Group, TEXT("VisualId"), Item.VisualId.ToString());
		Report.Add(Group, TEXT("Poids (kg)"), FGridWorkshopReport::Number(Item.WeightKg));
		Report.Add(Group, TEXT("Capacités natives"), NativeStruct(Item.Weapon), {}, TEXT("Lecture du profil résolu ; pas une transaction de combat"));
		Report.Add(Group, TEXT("Finition résolue"), NativeStruct(Item.WeaponFinish), {}, TEXT("Valeurs du niveau, non endpoints"));
		const auto& Finish = Item.WeaponFinish;
		Report.Add(Group, TEXT("FinishId"), Finish.FinishId.ToString());
		Report.Add(Group, TEXT("Progression / matériau"), AssetPath(Finish.ProgressionMaterial.ToSoftObjectPath()));
		Report.Add(Group, TEXT("Progression / slot"), Finish.ProgressionMaterialSlot.ToString());
		Report.Add(Group, TEXT("BladeRoughnessDelta"), FGridWorkshopReport::Number(Finish.BladeRoughnessDelta));
		Report.Add(Group, TEXT("EngravingHighlight"), FGridWorkshopReport::Number(Finish.EngravingHighlight));
		Report.Add(Group, TEXT("EngravingGoldAmount"), FGridWorkshopReport::Number(Finish.EngravingGoldAmount));
		Report.Add(Group, TEXT("GuardFinish"), FGridWorkshopReport::Number(Finish.GuardFinish));
		Report.Add(Group, TEXT("GripFinish"), FGridWorkshopReport::Number(Finish.GripFinish));
		Report.Add(Group, TEXT("PommelFinish"), FGridWorkshopReport::Number(Finish.PommelFinish));
		Report.Add(Group, TEXT("RoughnessScale"), FGridWorkshopReport::Number(Finish.RoughnessScale));
		Report.Add(Group, TEXT("NormalScale"), FGridWorkshopReport::Number(Finish.NormalScale));
		Report.Add(Group, TEXT("Tint"), Finish.Tint.ToString());
		Report.Add(Group, TEXT("Main / politique"), UEnum::GetValueAsString(Item.Weapon.HandPolicy));
		Report.Add(Group, TEXT("Type d'armement"), UEnum::GetValueAsString(Item.Weapon.Kind));
		Report.Add(Group, TEXT("Équiper main droite / gauche"),
			FString::Printf(TEXT("%s / %s"), YesNo(Item.Weapon.CanEquipInHand(EGridEquipmentSlot::MainHand)),
				YesNo(Item.Weapon.CanEquipInHand(EGridEquipmentSlot::OffHand))));
		Report.Add(Group, TEXT("Source d'attaque main droite / gauche"),
			FString::Printf(TEXT("%s / %s"), YesNo(Item.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand)),
				YesNo(Item.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand))));
		Report.Add(Group, TEXT("Armure nominale physique / magique"), FString::Printf(TEXT("%d / %d"), Item.Weapon.PhysicalArmor, Item.Weapon.MagicalArmor));
		Report.Add(Group, TEXT("Monde / mesh"), AssetPath(Item.WorldMesh.ToSoftObjectPath()), {},
			Item.WorldMesh.IsNull() ? TEXT("Incohérence : mesh monde absent") : TEXT("Référence native"));
		Report.Add(Group, TEXT("Équipé / mesh"), AssetPath(Item.EquippedMesh.ToSoftObjectPath()));
		Report.Add(Group, TEXT("Projectile / mesh"), AssetPath(Item.ProjectileMesh.ToSoftObjectPath()));
		Report.Add(Group, TEXT("Ornement / mesh"), AssetPath(Item.OrnamentMesh.ToSoftObjectPath()));
		Report.Add(Group, TEXT("Icône / texture"), AssetPath(Item.ItemIcon.ToSoftObjectPath()));
		if (Visual && Visual->HasLocalizedProgression())
		{
			FGridWorkshopFinishTrial Trial;
			Trial.Begin(Current);
			Report.Add(Group, TEXT("Progression localisée / profil"),
				Visual->IsLocalizedProgressionValid() ? TEXT("Valide structurellement") : TEXT("Incohérence : profil invalide"));
			for (int32 Index = 0; Index < static_cast<int32>(EGridWorkshopFinishField::Count); ++Index)
			{
				const auto Field = static_cast<EGridWorkshopFinishField>(Index);
				const bool bNeutral = Trial.OriginalValue(Field) == (Field == EGridWorkshopFinishField::Engraving ? 1.f : 0.f);
				Report.Add(Group, TEXT("Progression / support / ") + FGridWorkshopFinishTrial::Parameter(Field).ToString(),
					Trial.Supports(Field) ? TEXT("Paramètre accessible")
						: bNeutral        ? TEXT("Non requis à ce niveau")
										  : TEXT("Incohérence : canal actif non accessible"),
					{}, TEXT("Ne prouve pas la zone ni le résultat visuel"));
			}
			if (Level == 1)
			{
				const bool bNeutral = Finish.BladeRoughnessDelta == 0.f && Finish.EngravingHighlight == 1.f && Finish.EngravingGoldAmount == 0.f &&
					Finish.GuardFinish == 0.f && Finish.GripFinish == 0.f && Finish.PommelFinish == 0.f && Finish.RoughnessScale == 1.f &&
					Finish.NormalScale == 1.f && Finish.Tint == FLinearColor::White;
				Report.Add(Group, TEXT("Progression localisée / neutralité N1"), bNeutral ? TEXT("Neutre") : TEXT("Incohérence : N1 non neutre"), {},
					TEXT("Valeurs natives ; la recette vérifie aussi le matériau de base"));
				ReportBaseParity(Report, Group, Current);
			}
		}
		else
			Report.Add(Group, TEXT("Progression localisée / profil"), TEXT("Non configurée"), {},
				TEXT("Finition résolue existante conservée, aucune progression locale imposée"));
		Report.Add(Group, TEXT("Prestige résolu"), FGridWorkshopReport::Number(Item.PhysicalPrestige.ResolveStrength(Level)));
		Report.Add(Group, TEXT("Effets persistants résolus"), NativeStruct(Item.VisualEffects));
		Report.Add(Group, TEXT("Projectile résolu"), NativeStruct(Item.ProjectileAppearance));
		Report.Add(Group, TEXT("Transform monde"), Item.WorldVisualTransform.ToString());
		Report.Add(Group, TEXT("Transform ornement"), Item.OrnamentTransform.ToString());
		const TCHAR* Names[] = { TEXT("Examen"), TEXT("Sol"), TEXT("Décor"), TEXT("Main"), TEXT("Vol") };
		for (int32 C = 0; C < UE_ARRAY_COUNT(Names); ++C)
		{
			const auto Context = static_cast<EGridWorkshopContext>(C);
			const bool bAvailable = FGridWorkshopContext::CanShow(Current, Context);
			Report.Add(Group, TEXT("Contexte / ") + FString(Names[C]), YesNo(bAvailable), {},
				bAvailable ? TEXT("Capacité de l'atelier, rendu non vérifié") : TEXT("Non disponible dans l'atelier"));
			if (bAvailable)
			{
				Recipe.Contexts.Add(Names[C]);
				const auto Projected = FGridWorkshopContext::Project(Current, Context);
				Report.Add(Group, TEXT("Transform / ") + FString(Names[C]), Projected.Item.WorldVisualTransform.ToString());
			}
		}
		TArray<FGridWorkshopSourceLink> Links;
		GatherSourceLinks(Current, Links);
		for (const auto& Link : Links)
			Assets.Reference(Group, Link.Role, Link.Path);
		for (const auto& Effect : Item.VisualEffects.Effects)
			Assets.Niagara(Effect.NiagaraSystem);
		for (const auto& System : Item.ProjectileAppearance.FlightVFX.Systems)
			Assets.Niagara(System);
		Assets.Mesh(Item.WorldMesh.ToSoftObjectPath(), Level == 1 && bIncludeMaskSource);
		Assets.Mesh(Item.EquippedMesh.ToSoftObjectPath());
		Assets.Mesh(Item.ProjectileMesh.ToSoftObjectPath());
		Assets.Mesh(Item.OrnamentMesh.ToSoftObjectPath());
		Assets.Material(Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath());
		Assets.Texture(Item.ItemIcon.LoadSynchronous());
		Report.Add(Group, TEXT("Actions liées"), FString::FromInt(Item.AvailableActions.Num()));
		for (const auto& Binding : Item.AvailableActions)
		{
			const FString Key = Group + TEXT(" / Action / ") + Binding.ActionId.ToString();
			FGridResolvedBoundAction Bound;
			const bool bBound = Registry->ResolveBoundAction(Item, Binding.ActionId, Bound);
			Report.Add(
				Key, TEXT("Présentation liée"), Binding.PresentationId.ToString(), {}, bBound ? TEXT("Liée") : TEXT("Incohérence : résolution impossible"));
			if (!bBound)
				continue;
			Report.Add(Key, TEXT("Action résolue"), NativeStruct(Bound.Action));
			Report.Add(Key, TEXT("Présentation résolue"), Bound.PresentationId.ToString());
			const auto& P = Bound.Presentation;
			Report.Add(Key, TEXT("Mouvement"),
				FString::Printf(TEXT("%s ; animé=%s ; durée=%g ; impact=%g ; récupération=%g ; feedback=%g"), *UEnum::GetValueAsString(P.MotionStyle),
					YesNo(P.bAnimateHeldItem), P.MotionDurationSeconds, P.ImpactDelaySeconds, P.RecoveryDelaySeconds, P.FeedbackDurationSeconds));
			Report.Add(Key, TEXT("Pic / déplacement"), P.PeakLocationOffset.ToString());
			Report.Add(Key, TEXT("Pic / rotation"), P.PeakRotationOffset.ToString());
			Report.Add(Key, TEXT("Surface critique audio"), UEnum::GetValueAsString(P.CriticalAudioSurface));
		}
		AppendMediaRouting(Report, Group, Current, Recipe);
		TArray<TSharedPtr<FGridWorkshopMediaChannel>> Channels;
		TArray<FName> Unresolved;
		GatherMediaChannels(Current, Channels, Unresolved);
		for (const FName Id : Unresolved)
			Report.Add(Group, TEXT("Canal non résolu"), Id.ToString());
		Report.Add(Group, TEXT("Canaux recensés"), FString::FromInt(Channels.Num()));
		for (const auto& Channel : Channels)
		{
			const FString Key = Group + TEXT(" / Média / ") + Channel->ActionId.ToString() + TEXT(" / ") + Channel->PresentationId.ToString() + TEXT(" / ") +
				Channel->Event.ToString();
			const FString AudioProperty = Channel->PropertyPath(false);
			const FString VFXProperty = Channel->PropertyPath(true);
			Report.Add(Key, TEXT("Audio / propriété"), AudioProperty.IsEmpty() ? TEXT("Non applicable") : AudioProperty, {},
				AudioProperty.IsEmpty()               ? TEXT("Aucun champ natif")
					: Channel->Audio.Sounds.IsEmpty() ? TEXT("Non configuré")
													  : TEXT("Source native"));
			if (!AudioProperty.IsEmpty())
			{
				Report.Add(Key, TEXT("Audio / réglages et variantes"), NativeStruct(Channel->Audio), {},
					Channel->Audio.IsValid() ? TEXT("Structure valide") : TEXT("Structure invalide"));
				for (int32 I = 0; I < Channel->Audio.Sounds.Num(); ++I)
				{
					Assets.Reference(Key, FString::Printf(TEXT("Audio / variante %d"), I + 1), Channel->Audio.Sounds[I].ToSoftObjectPath());
					Assets.Sound(Channel->Audio.Sounds[I]);
				}
			}
			Report.Add(Key, TEXT("Niagara / propriété"), VFXProperty.IsEmpty() ? TEXT("Non applicable") : VFXProperty, {},
				VFXProperty.IsEmpty()                ? TEXT("Aucun champ natif")
					: Channel->VFX.Systems.IsEmpty() ? TEXT("Non configuré")
													 : TEXT("Source native"));
			if (!VFXProperty.IsEmpty())
			{
				Report.Add(Key, TEXT("Niagara / réglages et variantes"), NativeStruct(Channel->VFX), {},
					Channel->bPreviewOnlyWithoutReserve ? TEXT("Audition seulement, sans réserve")
						: Channel->VFX.IsValid()        ? TEXT("Structure valide")
														: TEXT("Structure invalide"));
				for (int32 I = 0; I < Channel->VFX.Systems.Num(); ++I)
				{
					Assets.Reference(Key, FString::Printf(TEXT("Niagara / variante %d"), I + 1), Channel->VFX.Systems[I].ToSoftObjectPath());
					Assets.Niagara(Channel->VFX.Systems[I]);
				}
			}
		}
	}
	Report.Add(Meta, TEXT("Couverture"), FString::Printf(TEXT("%d/%d niveaux résolus"), Resolved, GridItemLevel::MaxArmament));

	// Single traversal of the existing resolver, not a second production catalogue.
	TMap<FSoftObjectPath, TArray<FName>> Users;
	GatherKnownItemUsers(Assets.Paths, Users);
	TArray<FSoftObjectPath> Ordered = Assets.Paths.Array();
	Ordered.Sort(
		[](const auto& A, const auto& B)
		{
			return A.ToString() < B.ToString();
		});
	for (const auto& Path : Ordered)
	{
		TArray<FString> Names;
		for (FName Id : Users.FindOrAdd(Path))
			Names.Add(Id.ToString());
		Names.Sort();
		TArray<FName> Referencers;
		AR.GetReferencers(Path.GetLongPackageFName(), Referencers);
		TArray<FString> Packages;
		for (FName Ref : Referencers)
			Packages.AddUnique(Ref.ToString());
		Packages.Sort();
		Report.Add(TEXT("Préflight / Partages directs"), Path.ToString(),
			Names.IsEmpty() ? TEXT("Aucun lien direct résolu") : FString::Join(Names, TEXT(" ; ")), {},
			TEXT("Référents de package Asset Registry (non transitifs) : ") + FString::Join(Packages, TEXT(" ; ")));
	}
	GridWorkshopRecipe::Append(Report, RecipeLevels, Record,
		Row && Definition && Row->ItemPath == FSoftObjectPath(Definition).ToString() && Row->ItemDefinitionId == SelectedId.ToString());
}
