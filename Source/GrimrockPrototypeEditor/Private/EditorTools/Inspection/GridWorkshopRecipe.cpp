#include "GridWorkshopRecipe.h"
#include "GridItemWorkshopReport.h"
#include "GridWorkshopArtProgress.h"
#include "Runtime/Items/GridItemLevel.h"

namespace
{
	FString List(const TArray<FString>& Entries)
	{
		return Entries.IsEmpty() ? FString(TEXT("Aucun scénario relevé")) : FString::Join(Entries, TEXT(" ; "));
	}

	// These instructions are indexed by the existing registry columns, not a
	// second checklist. Status and acceptance always come from the saved record.
	const TCHAR* const Instructions[] = {
		TEXT("Contrôler silhouette, proportions, axes/origine MESH01, faces, dimensions, UV, normales et collision du mesh réellement référencé."),
		TEXT("Contrôler BC/N/ORM, sRGB, matériaux/slots et rendu en Studio/Torche/Donjon ; comparer la base N1 et la progression si présente."),
		TEXT("Contrôler orientation, échelle, sol, décor, dépôt/ramassage et emplacement ; ne pas modifier les transforms sans preuve."),
		TEXT(
			"Écouter les variantes des routes retenues au niveau nominal ; vérifier événement, matière, résultat, volume, pitch, cadence et absence de double impact."),
		TEXT(
			"Observer les systèmes retenus, les effets persistants/prestige, les référentiels, attachements, sockets, offsets, durée et arrêt ; vérifier les absences attendues."),
		TEXT("Rejouer les chronologies applicables ; vérifier amplitude/pose si animée, cadence, retour à la pose initiale et absence de mouvement inventé."),
		TEXT("Parcourir les contextes disponibles de chaque niveau ; vérifier orientation et échelle, éclairages et absence de contamination entre vues."),
		TEXT(
			"Effectuer comparaison A/B, changement N1–N5 puis retour à N1, sélection/édition et lecture des médias applicables ; exporter les traces et observations."),
		TEXT(
			"En PIE isolé, vérifier Examiner, placement/équipement/dépôt/ramassage et scénarios applicables ; contrôler les sauvegardes et la restauration, sans altérer la partie utilisateur."),
		TEXT(
			"Reporter dans la fiche individuelle les données natives, exceptions, traces, références de tests/captures et justificatifs ; distinguer droits à vérifier et réception artistique."),
		TEXT("Vérifier le niveau exact N1, neutralité de la progression et absence de prestige non prévu ; comparer à la base."),
		TEXT("Vérifier le niveau exact N2 et sa finition, son aura et ses médias réellement disponibles."),
		TEXT("Vérifier le niveau exact N3 et sa finition, son aura et ses médias réellement disponibles."),
		TEXT("Vérifier le niveau exact N4 et sa finition, son aura et ses médias réellement disponibles."),
		TEXT("Vérifier le niveau exact N5 et ses finitions/effets attendus ; retour N1 sans rémanence."),
	};
	static_assert(UE_ARRAY_COUNT(Instructions) == FGridArtRecord::CheckCount);
}

void GridWorkshopRecipe::Append(
	FGridWorkshopReport& Report, const TArray<FGridWorkshopRecipeLevel>& Levels, const FGridArtRecord* Record, bool bIdentityMatches)
{
	const FString Summary = TEXT("Recette / Synthèse");
	const FString Criteria = TEXT("Recette / Contrôles du registre");
	Report.Add(Summary, TEXT("Contrat"), TEXT("ARMEMENT-PRODUCTION01.6"), {},
		TEXT("Fiche préparatoire, pas un fichier à importer ni une décision automatique ; le registre existant reste l'unique autorité."));
	Report.Add(Summary, TEXT("Identité native / manifeste"), bIdentityMatches ? TEXT("Concordante") : TEXT("À réconcilier"), {},
		TEXT("Ne pas conclure sur un objet dont l'identité n'est pas confirmée."));
	Report.Add(Summary, TEXT("Décision enregistrée"), Record ? (Record->bAccepted ? TEXT("Accepted") : TEXT("Pending")) : TEXT("Non disponible"), {},
		Record && Record->bAccepted
			? TEXT("Acceptation historique conservée. Réutiliser les preuves d'une propriété inchangée ; aucune réouverture automatique.")
			: TEXT("Décision du propriétaire à consigner explicitement dans l'atelier après réception."));
	int32 Resolved = 0, AudioRoutes = 0, NiagaraRoutes = 0;
	bool bAnyMotion = false, bAnyPrestige = false, bGaps = !bIdentityMatches;
	for (const auto& L : Levels)
	{
		const FString Group = FString::Printf(TEXT("Recette / N%d"), L.Level);
		Report.Add(Group, TEXT("Résolution native"), L.bResolved ? TEXT("Résolu") : TEXT("Non résolu"), {},
			TEXT("Constat technique, jamais une validation artistique."));
		if (!L.bResolved)
		{
			bGaps = true;
			continue;
		}
		++Resolved;
		AudioRoutes += L.AudioRoutes;
		NiagaraRoutes += L.NiagaraRoutes + L.PersistentEffects;
		bAnyMotion |= L.bMotion;
		bAnyPrestige |= L.Prestige > 0.f;
		bGaps |= !L.Gaps.IsEmpty();
		Report.Add(
			Group, TEXT("VisualId / mesh monde"), L.VisualId + TEXT(" / ") + L.WorldMesh, {}, TEXT("Références résolues ; géométrie visuelle à vérifier."));
		Report.Add(Group, TEXT("Poids (kg)"), L.WeightKg, {}, TEXT("Valeur de définition, pas une mesure physique."));
		Report.Add(Group, TEXT("Contextes disponibles"), List(L.Contexts), {}, TEXT("Capacité statique ; si Main absent, ne pas inventer de mesh tenu."));
		Report.Add(Group, TEXT("Progression / prestige"),
			FString::Printf(TEXT("Localisée=%s ; prestige=%s"), L.bLocalProgression ? TEXT("oui") : TEXT("non"), *FGridWorkshopReport::Number(L.Prestige)), {},
			TEXT("Comparer aux finitions résolues et à la base N1 ; absence de progression localisée n'exclut pas les autres finitions."));
		Report.Add(Group, TEXT("Routes audio / Niagara / effets persistants"),
			FString::Printf(TEXT("%d / %d / %d"), L.AudioRoutes, L.NiagaraRoutes, L.PersistentEffects), {},
			TEXT("Routes non vides de l'atelier et effets résolus ; nombres non distincts, ne prouvent ni chargement, lecture, audibilité ni rendu."));
		Report.Add(Group, TEXT("Frappe"), List(L.Strikes), {},
			TEXT("Départ, raté, hit/critique et surfaces du routage joint ; si non applicable, justifier l'absence."));
		Report.Add(Group, TEXT("Double frappe"), List(L.DualSources), {},
			TEXT("Sources de définition admissibles ; choisir la seconde arme réelle, tester ordre des frappes et premier fatal si applicable."));
		Report.Add(Group, TEXT("Projectile"), List(L.Projectiles), {},
			TEXT("Si plan résolu : départ, vol, collision+arrêt, arrêt seul ; vol de munition distinct de l'arme ; 0,5 s est un exemple réglable."));
		Report.Add(Group, TEXT("Défense"), List(L.Defense), {},
			TEXT("Vérifier les canaux configurés et le résultat réel ; audition sans réserve n'est pas une absorption magique."));
		Report.Add(Group, TEXT("Mouvement configuré"), L.bMotion ? TEXT("Oui (animation ou vol)") : TEXT("Non relevé"), {},
			TEXT("Absence de mouvement d'arme ne dispense pas de la vérification des cadences et de l'absence d'animation parasite."));
		Report.Add(
			Group, TEXT("Scénarios non couverts"), List(L.Gaps), {}, TEXT("À qualifier avant toute proposition N/A ; aucune autorisation de combat déduite."));
	}
	Report.Add(Summary, TEXT("Couverture native"), FString::Printf(TEXT("%d/%d"), Resolved, GridItemLevel::MaxArmament), {},
		TEXT("Résolution des niveaux uniquement ; ne remplace pas les contrôles natifs détaillés ni la recette."));
	Report.Add(Summary, TEXT("Périmètre non couvert"),
		(bGaps || Resolved != GridItemLevel::MaxArmament) ? TEXT("À examiner") : TEXT("Pas d'écart de périmètre relevé"), {},
		TEXT("Cela ne signifie pas que tous les assets ou tests ont réussi."));
	for (int32 I = 0; I < FGridArtRecord::CheckCount; ++I)
	{
		FString Action(Instructions[I]);
		if (I == 3 && AudioRoutes == 0)
			Action = TEXT(
				"Aucune route audio non vide relevée ; vérifier l'absence attendue et justifier une éventuelle non-applicabilité, après résolution des lacunes.");
		if (I == 4 && NiagaraRoutes == 0 && !bAnyPrestige)
			Action = TEXT(
				"Aucune route Niagara non vide ni effet persistant relevé ; vérifier l'absence attendue et justifier une éventuelle non-applicabilité après résolution des lacunes.");
		if (I == 5 && !bAnyMotion)
			Action += TEXT(" Aucun mouvement configuré relevé : vérifier cadence et absence d'animation parasite.");
		// Existing tokens (including historical NA) are observations only.
		Report.Add(Criteria, FGridArtRecord::CheckName(I), Record ? FGridArtRecord::Token(Record->Checks[I]) : TEXT("Non disponible"), {},
			Action + TEXT(" | Résultat propriétaire : ____ ; niveau/contexte/mode : ____ ; preuve datée : ____ ; observations/exception : ____"));
	}
	const FString Evidence = TEXT("Recette / Preuves à associer");
	Report.Add(Evidence, TEXT("Révision effectivement testée"), TEXT("À renseigner"), {},
		TEXT(
			"Git HEAD local dans Préflight / Identité ne prouve pas que les assets en mémoire ou les modifications non commitées correspondent au SHA exact."));
	Report.Add(Evidence, TEXT("Automation ciblée"), TEXT("À renseigner"), {},
		TEXT(
			"Scripts/ValidateUE.ps1 -AutomationFilter Grimrock.Editor.Items.Inspection ; joindre filtre, résultat, rapport et SHA ; ne pas confondre NullRHI avec rendu."));
	Report.Add(Evidence, TEXT("Validation publiée"), TEXT("À renseigner"), {},
		TEXT(
			"Sur le SHA exact : UE5.5.4/SilentTask et LocalAuto, InspectionGPU et InspectionPIE si applicables ; joindre les preuves du harness/agent, sans lancer un nouveau dispositif."));
	Report.Add(Evidence, TEXT("Recette perceptive et sauvegardes"), TEXT("À renseigner"), {},
		TEXT(
			"Joindre écoute propriétaire, captures et traces contextualisées, preuve d'isolement/restauration des sauvegardes et décision ; une requête de lecture acceptée ne prouve ni écoute ni rendu."));
	Report.Add(Evidence, TEXT("Décision ou réutilisation de preuve"), TEXT("À renseigner si changement / nouvelle production"), {},
		TEXT(
			"Conserver les décisions antérieures ; renseigner personne, date, résultat, périmètre, liens et exceptions ; jamais de validation automatique, même si les 15 champs sont renseignés."));
}
