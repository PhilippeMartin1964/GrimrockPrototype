#include "GridItemWorkshopSession.h"
#include "GridItemWorkshopReport.h"
#include "GridWorkshopRecipe.h"
#include "Engine/StaticMesh.h"
#include "Runtime/Combat/GridDualWieldPolicy.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"

namespace
{
	// Identify the exact source member selected by the shared runtime selector;
	// equal arrays in different properties are deliberately not conflated.
	const TCHAR* SelectedImpactProperty(const FGridWorkshopStrikePlan& Plan)
	{
		const auto* Audio = &Plan.ImpactAudio();
		const auto& P = Plan.Profile;
		if (Audio == &P.ImpactMissAudio)
			return TEXT("ImpactMissAudio");
		if (Audio == &P.CriticalAudio)
			return TEXT("CriticalAudio");
		if (Audio == &P.ImpactFleshAudio)
			return TEXT("ImpactFleshAudio");
		if (Audio == &P.ImpactMetalAudio)
			return TEXT("ImpactMetalAudio");
		if (Audio == &P.ImpactWoodAudio)
			return TEXT("ImpactWoodAudio");
		if (Audio == &P.ImpactHitAudio)
			return TEXT("ImpactHitAudio");
		return TEXT("Non identifié");
	}

	void Route(int32& Routes, FGridWorkshopReport& Report, const FString& Group, const TCHAR* Role, const FString& Property, int32 Count)
	{
		if (Count > 0)
			++Routes;
		Report.Add(Group, Role, Property, {},
			FString::Printf(TEXT("%d variante(s) ; %s"), Count, Count ? TEXT("références sélectionnées, lecture non prouvée") : TEXT("aucun média configuré")));
	}

	void VFXRoute(FGridWorkshopRecipeLevel& Recipe, FGridWorkshopReport& Report, const FString& Group, const FString& Property, const FGridVFXVariants& VFX)
	{
		Route(Recipe.NiagaraRoutes, Report, Group, TEXT("Route Niagara"), Property, VFX.Systems.Num());
		if (!VFX.Systems.IsEmpty())
		{
			Report.Add(Group, TEXT("Référentiel et attachement"), UEnum::GetValueAsString(VFX.ReferenceFrame), {},
				FString::Printf(TEXT("attaché=%s ; socket=%s ; offset=%s ; rotation=%s ; échelle=%s"), VFX.bAttachToHeldItem ? TEXT("oui") : TEXT("non"),
					*VFX.SocketName.ToString(), *VFX.LocationOffset.ToString(), *VFX.RotationOffset.ToString(), *VFX.Scale.ToString()));
		}
	}

	void ReportSocket(FGridWorkshopReport& Report, const FString& Group, const FGridVFXVariants& VFX, const TSoftObjectPtr<UStaticMesh>& MeshReference)
	{
		if (VFX.Systems.IsEmpty() || !VFX.bAttachToHeldItem || VFX.SocketName.IsNone())
			return;
		const UStaticMesh* Mesh = MeshReference.LoadSynchronous();
		Report.Add(Group, TEXT("Socket d'attachement atelier"), VFX.SocketName.ToString(), {},
			!Mesh                                  ? TEXT("Mesh non résolu")
				: Mesh->FindSocket(VFX.SocketName) ? TEXT("Présent sur le mesh de prévisualisation")
												   : TEXT("À examiner : absent sur le mesh de prévisualisation"));
	}

	void ReportTiming(FGridWorkshopReport& Report, const FString& Group, const TCHAR* Mode, const FGridWorkshopStrikePlan& Plan)
	{
		Report.Add(Group, Mode,
			FString::Printf(
				TEXT("départ=0 ; impact=%s ; fin=%s"), *FGridWorkshopReport::Number(Plan.ImpactSeconds), *FGridWorkshopReport::Number(Plan.EndSeconds)),
			{}, TEXT("Secondes de présentation, pas un délai de résolution des dégâts ni une trace mesurée"));
	}
}

void FGridItemWorkshopSession::AppendMediaRouting(
	FGridWorkshopReport& Report, const FString& Group, const FGridItemInspectionView& InView, FGridWorkshopRecipeLevel& Recipe) const
{
	const FString Base = Group + TEXT(" / Routage");
	const auto& Item = InView.Item;
	TArray<FString> Hands;
	for (const auto Hand : Item.Weapon.AttackSourceSlots)
		Hands.Add(UEnum::GetValueAsString(Hand));
	Report.Add(Base, TEXT("Mains sources natives"), Hands.IsEmpty() ? TEXT("Aucune") : FString::Join(Hands, TEXT(" ; ")), {},
		TEXT("Politique de définition, pas une permission d'exécution"));
	for (const auto Hand : { EGridEquipmentSlot::MainHand, EGridEquipmentSlot::OffHand })
	{
		FName DualAction;
		if (FGridDualWieldPolicy::TryResolveDefinition(Registry.Get(), Item.ItemId, Item.ItemLevel, Hand, DualAction))
		{
			Recipe.DualSources.Add(UEnum::GetValueAsString(Hand) + TEXT(" / ") + DualAction.ToString());
			Report.Add(Base, TEXT("Double frappe / ") + UEnum::GetValueAsString(Hand), DualAction.ToString(), {},
				TEXT("Source admissible ; second objet et résultats à sélectionner dans l'atelier"));
			Report.Add(Base, TEXT("Intervalle minimal de départ / ") + UEnum::GetValueAsString(Hand),
				FGridWorkshopReport::Number(GetDefault<UGridPlayerAttackPresentationComponent>()->MinimumStrikeStartIntervalSeconds), {},
				TEXT("Réglage source, calendrier de la paire calculé par l'atelier existant"));
		}
	}
	for (const auto& Binding : Item.AvailableActions)
	{
		FGridResolvedBoundAction Bound;
		const FString Action = Base + TEXT(" / ") + Binding.ActionId.ToString();
		if (!Registry->ResolveBoundAction(Item, Binding.ActionId, Bound))
		{
			Recipe.Gaps.Add(Binding.ActionId.ToString() + TEXT(" : liaison non résolue"));
			Report.Add(Action, TEXT("Résolution"), TEXT("Non résolue"));
			continue;
		}
		const FString Key = Action + TEXT(" / ") + Bound.PresentationId.ToString();
		FGridWorkshopStrikePlan Plan;
		if (ResolveStrikeForView(InView, Bound.ActionId, true, false, EGridAttackImpactSurface::Unknown, true, Plan))
		{
			Recipe.Strikes.Add(Bound.ActionId.ToString() + TEXT(" / ") + Bound.PresentationId.ToString());
			Recipe.bMotion |= Plan.Profile.bAnimateHeldItem;
			Report.Add(Key, TEXT("Résolution"), TEXT("Frappe atelier"));
			Report.Add(Key, TEXT("Mouvement actif"), Plan.Profile.bAnimateHeldItem ? TEXT("Oui") : TEXT("Non"), {},
				TEXT("Aucun mouvement supplémentaire déduit du style ; voir les champs natifs"));
			ReportTiming(Report, Key, TEXT("Cadence différée"), Plan);
			FGridWorkshopStrikePlan Immediate;
			if (ResolveStrikeForView(InView, Bound.ActionId, true, false, EGridAttackImpactSurface::Unknown, false, Immediate))
				ReportTiming(Report, Key, TEXT("Cadence immédiate"), Immediate);
			Route(Recipe.AudioRoutes, Report, Key + TEXT(" / Attack"), TEXT("Route audio"), TEXT("AttackAudio"), Plan.Profile.AttackAudio.Sounds.Num());
			VFXRoute(Recipe, Report, Key + TEXT(" / Attack"), TEXT("AttackVFX"), Plan.AttackVFX);
			ReportSocket(Report, Key + TEXT(" / Attack"), Plan.AttackVFX, Item.WorldMesh);

			const auto ReportOutcome = [&](bool bHit, bool bCritical, EGridAttackImpactSurface Surface, const FString& Outcome)
			{
				FGridWorkshopStrikePlan OutcomePlan;
				const FString OutcomeKey = Key + TEXT(" / ") + Outcome;
				if (!ResolveStrikeForView(InView, Bound.ActionId, bHit, bCritical, Surface, true, OutcomePlan))
				{
					Recipe.Gaps.Add(Bound.ActionId.ToString() + TEXT(" / ") + Outcome);
					Report.Add(OutcomeKey, TEXT("Résolution"), TEXT("Non résolue"));
					return;
				}
				Route(Recipe.AudioRoutes, Report, OutcomeKey, TEXT("Route audio"), SelectedImpactProperty(OutcomePlan), OutcomePlan.ImpactAudio().Sounds.Num());
				VFXRoute(Recipe, Report, OutcomeKey, bHit ? TEXT("ImpactHitVFX") : TEXT("ImpactMissVFX"), OutcomePlan.ImpactVFX);
			};
			ReportOutcome(false, false, EGridAttackImpactSurface::Unknown, TEXT("Miss"));
			for (const auto Surface :
				{ EGridAttackImpactSurface::Unknown, EGridAttackImpactSurface::Flesh, EGridAttackImpactSurface::Metal, EGridAttackImpactSurface::Wood })
			{
				const FString Name = UEnum::GetValueAsString(Surface);
				ReportOutcome(true, false, Surface, TEXT("Hit / ") + Name);
				ReportOutcome(true, true, Surface, TEXT("Critical / ") + Name);
			}
			Report.Add(Key, TEXT("Surface Unknown"), TEXT("Contact sans matière déterminée"), {},
				TEXT("Le runtime utilise Unknown notamment pour l'absorption d'armure ; scénarios hypothétiques, non un jet de combat"));
			continue;
		}

		// Scripted contact time is an explicit example, never a measured flight time.
		constexpr float ExampleContact = .5f;
		FGridWorkshopProjectilePlan Projectile;
		if (ResolveProjectileForView(InView, Bound.ActionId, ExampleContact, true, Projectile))
		{
			Recipe.Projectiles.Add(FString::Printf(TEXT("%s / %s : %s / N%d"), *Bound.ActionId.ToString(), *Bound.PresentationId.ToString(),
				*Projectile.ProjectileItemId.ToString(), Projectile.ProjectileItemLevel));
			Recipe.bMotion = true;
			Report.Add(Key, TEXT("Résolution"), TEXT("Projectile atelier"));
			Report.Add(Key, TEXT("Projectile réel / niveau"),
				FString::Printf(TEXT("%s / N%d"), *Projectile.ProjectileItemId.ToString(), Projectile.ProjectileItemLevel), {},
				TEXT("Identité de définition, sans instance ni consommation"));
			Report.Add(Key, TEXT("Mesh de vol"), Projectile.FlightView.Item.WorldMesh.ToSoftObjectPath().ToString());
			Report.Add(Key, TEXT("Vitesse angulaire (deg/s)"), Projectile.AngularVelocity.ToString());
			const FString Release = Key + TEXT(" / Release");
			Route(Recipe.AudioRoutes, Report, Release, TEXT("Route audio"), TEXT("Projectile.ReleaseAudio"), Projectile.Cues.ReleaseAudio.Sounds.Num());
			VFXRoute(Recipe, Report, Release, TEXT("Projectile.ReleaseVFX"), Projectile.Cues.ReleaseVFX);
			const FString Flight = Key + TEXT(" / Flight");
			Report.Add(Flight, TEXT("Route audio"), TEXT("Non applicable"));
			VFXRoute(Recipe, Report, Flight, TEXT("ProjectileAppearance.FlightVFX (source offensive)"), Projectile.FlightVFX);
			Report.Add(Flight, TEXT("Attachement atelier"), TEXT("Racine de la prévisualisation du projectile"), {},
				TEXT("Un socket éventuel doit exister sur cette racine ; à vérifier en lecture"));
			const FString Collision = Key + TEXT(" / Collision");
			Route(Recipe.AudioRoutes, Report, Collision, TEXT("Route audio"), TEXT("Projectile.CollisionAudio"), Projectile.Cues.CollisionAudio.Sounds.Num());
			VFXRoute(Recipe, Report, Collision, TEXT("Projectile.CollisionVFX"), Projectile.Cues.CollisionVFX);
			const FString Stop = Key + TEXT(" / Stop");
			Report.Add(Stop, TEXT("Route audio"), TEXT("Non applicable"));
			VFXRoute(Recipe, Report, Stop, TEXT("Projectile.StopVFX"), Projectile.Cues.StopVFX);
			Report.Add(Key, TEXT("Chronologie collision"),
				FString::Printf(TEXT("Release 0 ; Flight ; Collision + Stop %s s"), *FGridWorkshopReport::Number(Projectile.ContactSeconds)), {},
				TEXT("Exemple atelier seulement ; contact réglable, pas une durée balistique runtime"));
			FGridWorkshopProjectilePlan NoCollision;
			if (ResolveProjectileForView(InView, Bound.ActionId, ExampleContact, false, NoCollision) && !NoCollision.bCollision)
				Report.Add(Key, TEXT("Chronologie arrêt seul"),
					FString::Printf(TEXT("Release 0 ; Flight ; Stop %s s"), *FGridWorkshopReport::Number(NoCollision.ContactSeconds)), {},
					TEXT("Aucun événement Collision dans ce scénario"));
			else
				Recipe.Gaps.Add(Bound.ActionId.ToString() + TEXT(" : arrêt seul non résolu"));
			continue;
		}
		Recipe.Gaps.Add(Bound.ActionId.ToString() + TEXT(" : aucun scénario frappe/projectile"));
		Report.Add(Key, TEXT("Résolution"), TEXT("Aucun scénario frappe/projectile disponible"), {},
			TEXT("Ne pas déduire une autorisation de jeu ni inventer un média pour ce type d'action"));
	}
	// The existing defense resolver supplies audition channels, not a combat transaction.
	for (const FName Event : { FName(TEXT("Parry")), FName(TEXT("Block")), FName(TEXT("MagicalBlock")) })
	{
		FGridWorkshopMediaChannel Cue;
		if (!ResolveDefenseForView(InView, Event, Cue))
			continue;
		Recipe.Defense.Add(Cue.PresentationId.ToString() + TEXT(" / ") + Event.ToString() +
			(Cue.bPreviewOnlyWithoutReserve                                   ? TEXT(" (audition sans réserve)")
					: Cue.Audio.Sounds.IsEmpty() && Cue.VFX.Systems.IsEmpty() ? TEXT(" (sans média)")
																			  : TEXT(" (canal configuré)")));
		const FString Key = Base + TEXT(" / Défense / ") + Cue.PresentationId.ToString() + TEXT(" / ") + Event.ToString();
		Report.Add(Key, TEXT("Résolution"),
			Cue.bPreviewOnlyWithoutReserve                                ? TEXT("Audition sans réserve")
				: Cue.Audio.Sounds.IsEmpty() && Cue.VFX.Systems.IsEmpty() ? TEXT("Canal natif sans média")
																		  : TEXT("Canal de défense résolu"),
			{}, TEXT("Déclenchement subordonné au résultat réel de parade/absorption et à l'équipement ; pas une attaque"));
		Route(Recipe.AudioRoutes, Report, Key, TEXT("Route audio"), Cue.PropertyPath(false), Cue.Audio.Sounds.Num());
		VFXRoute(Recipe, Report, Key, Cue.PropertyPath(true), Cue.VFX);
	}
	Report.Add(Base, TEXT("Preuve"), TEXT("Résolution statique"), {},
		TEXT("Utiliser la trace, les variantes, le contact, le mouvement et l'écoute/rendu de l'atelier existant ; aucune recette automatiquement acceptée"));
}
