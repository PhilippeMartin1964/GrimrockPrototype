# SPATIAL-REF01 — Contrat des référentiels et transformations spatiales

**12.12.2026 — SPATIAL-REF01.1 : contrat approuvé dans son principe par le propriétaire.** Base vérifiée : `6fd1d99db6b54084e0f73a2d61fe5d7b12e7ffc0`, SilentTask et LocalAuto SUCCESS. Le présent lot est documentaire. Les sections cibles ne décrivent pas du code déjà livré. Le pilote est ARM014.08.2 ; ARM014.08.1 est refusé artistiquement (impact masqué dans le corps), sans remise en cause des sons ni de la suppression du visuel flottant.

## 1. Invariants

- Unreal Engine 5.5.4, cm, rotations authorées en degrés, échelles sans unité. Monde X+ Est, Y+ Nord, Z+ haut ; Yaw Est 0, Nord 90, Sud -90, Ouest 180. Conserver les conventions et fonctions de direction existantes, y compris la convention de déplacement du projet.
- Un référentiel est une transformation et une sémantique d'origine/axes, pas un nouvel acteur, registre, système de coordonnées, catalogue, ni une nouvelle propriété de sauvegarde.
- L'identité logique (LevelId, cellule, GUID) n'est pas une position physique. Le niveau actif et son runtime restent l'autorité de conversion grille/monde. Le LogicalPosition du donjon ne représente pas une transformation Unreal. Une cellule possède une origine au coin et un centre ; le choix est explicite.
- Les composants, sockets et os utilisent les transformations Unreal effectives, y compris les décalages, rotations, échelles et poses animées. Ne pas supposer que le pivot d'un acteur correspond au centre visible de son mesh. Le groupe et sa caméra sont distincts. Un slot d'équipement logique n'est pas nécessairement un point d'attache physique ; ne pas matérialiser une arme pour afficher un impact.
- Aucune modification de PA, dégâts, portée, règles de main, occupation, physique des projectiles, identité, rareté ou sauvegarde. L'impact est une présentation d'un résultat déjà autoritaire.

## 2. Référentiels conceptuels

| Nom | Origine / axes | Autorité et emploi |
| --- | --- | --- |
| WORLD | Origine et axes absolus du UWorld courant | Placement final, diagnostics |
| DUNGEON / LEVEL | Origine du runtime actif et GridOrigin, axes de grille | Conversion existante CellToWorld/GetCellCenterWorld ; pas de nouveau support de rotation de niveau |
| CELL | Coin ou centre explicitement désigné | Placement logique ; coordonnées et altitude distinctes |
| WALL / BOUNDARY | Limite de cellule, X normale, Y tangente, Z vertical | GridDirectionUtils::ResolveBoundaryTransform ; conserver signe et convention U actuels |
| PARTY | Transform de l'acteur du groupe | Déplacement et orientation ; pas le transform de la caméra |
| CAMERA | Transform de la caméra effective | Vue, visée et présentation dépendant de l'observateur |
| HAND | Transform d'attache réel d'un objet tenu | Équipement visible ; ne pas inventer de mains ou de sockets absents |
| ITEM / WORLD OBJECT | Transform de l'acteur physique | Pose, physique, réceptacles ; distinct du placement de définition |
| MONSTER / TARGET | Transform de l'acteur cible | Identité et localisation ; pas la surface du corps |
| MESH | Transform du composant visuel | Géométrie, import, bounds, Physics Asset |
| BONE / SOCKET | Transform de l'os ou socket effectivement résolu | Attache et effets liés au composant ; validation de l'existence |
| ATTACK | Direction de l'attaquant vers la cible, source explicite | Recherche du contact, pas une collision mécanique |
| CONTACT | Point de surface et base orthonormale, cf. §4 | Impact ponctuel détaché ou repère de contact réel |
| PROJECTILE | Transform de l'acteur projectile et direction de vol | Vol, traînée, collisions effectives |
| WORKSHOP | UWorld EditorPreview indépendant | Données et règles communes, cible/attaquant synthétiques explicites ; aucune position de jeu réutilisée par accident |

Cette liste documente les sémantiques ; elle n'est pas une énumération obligatoire de tous les choix exposés dans chaque DataAsset. Les cellules ne sont pas nécessairement des parents d'attachement. Un référentiel conceptuel ne justifie pas un nouveau type C++ s'il existe déjà une API claire.

### Convention de fabrication des armements (ARMEMENT-MESH01)

Le référentiel MESH des armements nouveaux ou révisés suit [ARMEMENT-MESH01](ARMEMENT_MESH01_MESH_AUTHORING_CONTRACT.md) : X largeur, Y épaisseur, Z hauteur ; origine à la base de la pose de fabrication, orientation par famille et sockets indépendants. Cette convention locale ne change ni les axes monde, ni HAND, ni CONTACT, ni PROJECTILE ; elle ne présume pas la conformité des meshes existants. Aucun réexport global.

## 3. Composition et nommage

- Nommer les points et directions selon leur espace (WorldPoint, LocalOffset, ContactToWorld, SurfaceNormalWorld). Ne jamais ajouter directement un vecteur local à un point monde.
- Transformer un point avec TransformPosition, une direction sans translation avec TransformVector/TransformVectorNoScale selon le contrat, un décalage physique en cm avec TransformPositionNoScale quand il ne doit pas hériter de l'échelle du parent. L'échelle du Niagara est indépendante de celle du monstre.
- Composer les rotations locales par quaternions/FTransform dans l'ordre Unreal, pas par addition d'Euler pour un nouveau mode local. Tester la composition avec rotations non triviales.
- Les comportements déjà authorés restent inchangés avant migration explicite. Notamment les attaches de mesh et collisions de projectile ont leur propre convention. Le mode existant d'impact de mêlée additionne LocationOffset en axes monde à l'origine acteur, et calcule séparément la rotation d'attaque.
- Refuser les données non finies, normale dégénérée, socket introuvable pour un mode qui l'exige. Choisir un repli explicite et diagnostic plutôt qu'une origine zéro silencieuse. Aucune requête physique de présentation ne décide si l'attaque touche.

## 4. CONTACT : contrat cible du pilote

**Cause prouvée dans le code.** GridPlayerAttackPresentationComponent::PresentEvent (chemin de présentation autour des lignes 631–757 à la base) utilise l'origine de l'acteur cible et un offset monde. Le Niagara ARM014 à Z+60 est masqué dans le corps du rat ; abaisser Z à 25 le déplace vers ses jambes et ne résout pas la profondeur. Dans l'atelier, l'aperçu isolé utilise le centre des bounds de l'arme, et la frappe une cible virtuelle ; ces deux références ne sont pas une surface de monstre.

**Source à réutiliser.** GridThrownItemActor::TryEmbedInMonster utilise les bounds du SkeletalMesh dans sa pose courante et K2_GetClosestPointOnPhysicsAsset, avec surface, normale et os. Le chantier LOT02.13.6A.2 a explicitement invalidé la boîte de collision logique comme approximation fiable du corps. Ne pas dupliquer ce calcul pour chaque arme.

Contrat d'implémentation :
1. Capturer la source de présentation (caméra du groupe ou source pertinente explicitement choisie), la cible visuelle et la direction d'approche. Résoudre au moment du toucher, sans déplacer le résultat de combat ; préserver le contexte du toucher létal même si la mort désactive la collision logique.
2. Rechercher une surface de la pose courante depuis le côté de l'attaquant, en s'appuyant sur le Physics Asset existant et les bounds visuels. La hauteur de recherche est distincte de la marge post-contact : utiliser le centre visuel comme référence initiale, ou une hauteur authorée séparée si un besoin démontré existe. Ne pas imposer Z+60 à toutes les morphologies ni transformer l'ancien Z+60 en décalage tangent. Le résultat n'est pas nécessairement la surface exacte des triangles rendus.
3. Vérifier la validité et l'orientation de la normale obtenue. Construire une base orthonormale : +X normale sortante, +Z projection de la verticale monde sur le plan tangent, +Y complète la base suivant la convention Unreal ; pour normale quasi verticale, choisir un axe de secours déterministe. Tester les cas dégénérés et les orientations cardinales. Le transform de contact a une échelle unitaire.
4. Appliquer le décalage local en cm sans échelle. X+ éloigne l'effet de la surface, Y/Z sont tangents. Valeur pilote proposée : (5,0,0) cm, rotation locale identité, échelle (1,1,1). Ajuster X dans l'atelier et en PIE. Vérifier que la normale ou la direction de sortie choisie n'enfouit pas le burst côté opposé à l'observateur. Si la surface physique est approximative, vérifier le résultat GPU plutôt que déclarer un contact visible par assertion seule.
5. Sans Physics Asset exploitable, privilégier une approximation conservatrice depuis la face proche des bounds visuels, avec normale de repli orientée vers la source et diagnostic de qualité. Sans géométrie fiable ni direction valide, omettre le VFX Contact avec diagnostic ; garder l'audio, le résultat et les réactions. Ne pas activer de collision ni faire de la boîte logique une preuve de contact visuel.
6. L'impact reste ponctuel et détaché, y compris létal. Aucun effet de contact sur Miss. Ne pas réintroduire arme flottante, sillage ni raycast de dégâts. Respecter nettoyage et survie du dernier burst de WORKSHOP-UI02.

## 5. Données et compatibilité

Le catalogue existant DA_ActionPresentationCatalogue reste l'autorité. Étudier une propriété explicite de référentiel pour le canal VFX dans FGridVFXVariants et la projection FGridPlayerAttackVFXDefinition via GridAttackPresentationReadModel ; ne pas créer de deuxième autorité. Pour le pilote, seuls deux modes sont nécessaires : comportement natif existant (valeur sérialisée par défaut, sémantique propre au canal) et Contact (opt-in limité à ImpactHit de mêlée). Le nom exact du champ/type relève de l'implémentation. Éviter une liste de référentiels non implémentés ou non pertinents. Documenter explicitement la compatibilité des anciennes données ; ne pas généraliser ni réinterpréter LocationOffset sur tous les événements. Un profil Contact ne dépend pas de bAttachToHeldItem ou SocketName ; rendre le contrat et les combinaisons valides explicites dans l'édition et la projection. N'ajouter que les champs nécessaires et ne pas introduire de migration de sauvegarde.

Migrer uniquement PRES_ARM014/ImpactHitVFX. Conserver NS_Impact_Generic_01 existant et les réglages locaux ARM014.08.1 (8 sprites, 3–6 cm, 0,15–0,25 s, alpha 0,60→0) jusqu'à recette. Conserver sons, autres canaux et profils ; aucun nouvel asset. Le passage au mode Contact implique de remplacer l'ancien offset (0,0,60) par une marge locale ; ce n'est pas une conversion numérique automatique.

## 6. Atelier

La cotation montre explicitement le mode actif, l'origine de cible, le point de contact, ses axes, le décalage local et l'origine Niagara monde finale. Les contrôles authorables restent des propositions réversibles, avec nom natif, copie et restauration ; rien n'est sauvé implicitement. Une cible synthétique peut fournir un contact et une normale connus à la scène EditorPreview ; elle doit utiliser le même constructeur de repère et la même composition d'offset que le runtime, sans prétendre mesurer un vrai Physics Asset si aucun monstre n'est prévisualisé. Une rotation de vue d'inspection ne doit pas changer silencieusement une direction d'attaque figée. Les modes de projectile, les sockets et l'aperçu isolé existants restent inchangés pour les canaux non migrés. Ne pas afficher l'impact Contact au centre de l'arme comme s'il s'agissait d'une cible valide ; indiquer clairement l'aperçu neutre ou utiliser la cible virtuelle explicite.

## 7. Lots et recette

| Lot | Livrable | État au présent commit |
| --- | --- | --- |
| SPATIAL-REF01.1 | Contrat français, sources et périmètre | Document livré ; validation Windows de ce SHA à relever |
| SPATIAL-REF01.2 | Résolution géométrique commune minimale ; préserver le comportement flèche (approche, jitter, pénétration, os, repli, attache) ; mutualiser seulement la primitive réellement identique | À implémenter |
| SPATIAL-REF01.3 | Mode Contact opt-in, projection canonique, raccordement runtime et PRES_ARM014 | À implémenter |
| SPATIAL-REF01.4 | Parité de composition atelier/runtime, cotation et propositions natives | À implémenter |
| SPATIAL-REF01.5 / ARM014.08.2 | Recette GPU/PIE et validation artistique du propriétaire, puis publication | À faire |

Les lots 2–4 peuvent être une seule transaction fonctionnelle cohérente si séparer les changements crée une interface transitoire inutile ; un commit par lot effectivement validé, master uniquement. Ne pas publier une demi-migration qui rend le catalogue inexécutable. Préserver les modifications locales non commitées (notamment Niagara, fiche ARM014 et L_Dungeon si présentes) ; jamais de git add . ni de restauration arbitraire. Validation exacte du SHA sur Windows et recette humaine distinctes.

Tests ciblés : quatre orientations, source décalée, mesh décalé/rotaté/échelonné, deux tailles de cible, normale inclinée et quasi verticale, point monde différent du pivot, marge sans héritage d'échelle, composition locale, repli sans Physics Asset et données invalides. Prouver l'absence de régression des modes existants, flèches fichées, collisions de projectiles, torches, dual-wield, impact létal détaché et nettoyage. La suite Grimrock, Development Editor et Shipping doivent réussir, ainsi que les gates InspectionGPU/InspectionPIE si déclenchées. En PIE D3D12 à vitesse réelle, vérifier un raté, un toucher normal et un toucher létal, quatre orientations et deux morphologies réelles ; la surface du mesh doit rester lisible devant l'observateur, sans sillage ni épée flottante. La présence de particules dans le Sim Cache ne vaut pas validation visuelle. Recette propriétaire obligatoire avant clôture artistique et reprise ARM015.

### Implémentation SPATIAL-REF01.2 à .4

`GridImpactContact` partage la requête de surface du Physics Asset entre la flèche et la mêlée. La flèche conserve son point de recherche, sa dispersion déterministe, sa pénétration, le choix de l’os et son repli d’origine. La mêlée cherche la surface de la pose courante depuis le côté caméra, en prenant le centre des bounds visuels comme référence. Une surface utilisable doit se trouver du côté proche et présenter une normale orientée vers la source. Le repli place le contact sur l’intersection proche du rayon avec les bounds visuels. Le journal `[ImpactContact]` distingue la surface physique, le repli et l’absence de géométrie exploitable.

`ReferenceFrame` vaut `Native` par défaut dans les données existantes. Seul `ImpactHitVFX` de mêlée accepte `Contact`, avec attache désactivée et socket vide. Dans ce mode, le résultat autoritaire fournit l’instant de capture du transform. La présentation séquencée conserve ce transform jusqu’au burst, y compris si la mort a libéré l’occupation de la cellule. Un échec de recherche omet le Niagara et conserve la présentation audio.

La cotation de l’atelier utilise le plan de cible virtuel. Son centre est à la fois l’origine de la cible et le point de contact synthétique. Les axes locaux et l’origine monde du Niagara sont calculés avec les mêmes fonctions que le runtime. Les propositions d’offset, de rotation et d’échelle restent réversibles dans la session de l’atelier. Aucune donnée de niveau ou de sauvegarde n’est nécessaire à cette projection.

Le pilote migre uniquement `PRES_ARM014/ImpactHitVFX` avec `LocationOffset = (5, 0, 0) cm`, une rotation identité et une échelle unitaire. Les réglages Niagara d’ARM014.08.1 sont repris tels quels.

## 8. Sources et limites

- [Noyau Donjon / Niveau / Grille](CORE_DUNGEON_LEVEL_GRID.md), [contrat normatif des objets](ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md).
- [Flèche fichée, correction du vrai contact](../Design/ARMEMENT_LOT02_13_6A_EMBEDDED_HIT.md), [fiche ARM014](../Design/Armement/ARM014_Epee_Droite.md), [atelier et cotation](../Design/Armement/ARMEMENT_INSPECTION02_2_ATELIER_V1.md).
- Sources à la base : Core/GridDirectionUtils.h, Runtime/GridLevelRuntimeActor.cpp, Runtime/GridPlacementTransformResolver.cpp, Runtime/GrimrockPartyPawnHeldItem.cpp, Runtime/GridThrownItemActor.cpp, Runtime/Combat/GridPlayerAttackPresentationComponent.cpp, Runtime/Combat/GridPlayerAttackPresentationTypes.h, Runtime/Items/GridItemCatalogues.h, Runtime/Combat/GridAttackPresentationReadModel.h, EditorTools/Inspection/SGridItemWorkshopViewport.cpp.
- Aucune révision générale du placement, des pivots, des DataAssets de niveaux, des meshes, de l'architecture des items ou de leurs sauvegardes. Les autres référentiels sont documentés pour les besoins futurs ; aucune migration globale. Aucun nouveau système de coordonnées Unreal.

### Validation artistique du propriétaire — 12.12.2026

Recette ARM014.08.2 acceptee a 7/7 :
- Impact visible devant le rat.
- Positionnement correct a la surface de la cible.
- Impact discret mais perceptible.
- Impact mortel satisfaisant.
- Positionnement independant de l'orientation.
- Absence de regression visuelle et sonore.
- Referentiel CONTACT valide dans l'atelier.

Validation artistique acquise.
Cloture technique conditionnee aux validations Windows du SHA publie.
