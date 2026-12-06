# ARMEMENT-LEVEL05 — Cinq niveaux physiques d'armement

**Décision fonctionnelle approuvée le 06.12.2026.** Base Git `6f3d6b0c598cdc40a7e127ac21b10da7b9ffcd90` : SilentTask et LocalAuto SUCCESS. Le propriétaire valide le passage de vingt à cinq niveaux et confirme la séparation niveau / rareté / identité unique. Le contrat courant est celui de la [bascule LEVEL05.4](#17-bascule-level054). Les sections 7 à 16 retracent les étapes antérieures.

## 1. Invariants et périmètre

- ARM : cinq niveaux entiers physiques N1–N5 ; non ARM : N0 inchangé. Le niveau des personnages, leur XP et les autres progressions ne sont pas modifiés.
- Un niveau d'armement est fixé à la création de l'instance. Forge, runes, alchimie, réparation et affixes ne font pas monter ce niveau.
- Les cinq raretés existantes restent indépendantes du niveau : Commun (#92999F), Rare (#42A75B), Épique (#368DDF), Légendaire (#9B59D0), Unique (#D4A23A). Le dernier libellé est une catégorie narrative, pas un sixième niveau ni une garantie de puissance. Une arme Commune N5 et une Rare N1 sont légitimes. Aucun multiplicateur WD automatique de rareté. Les nombres d'affixes et chasses du classeur restent des propositions existantes ; ne pas les implémenter ici.
- Les objets uniques nommés conservent leur identité, archétype de base, niveau fixe, pouvoir propre et acquisition. Leur niveau ne dérive pas du nom ou de la rareté ; les douze concepts UNI001–UNI012 du classeur restent des concepts tant qu'ils ne sont pas matérialisés. Ne pas créer de nouvelles définitions ni de bonus inventés.
- Conserver les 82 ArchetypeId, 48 définitions concrètes dont 22 ARM, la possession unique, ItemId, RuntimeObjectId, les quatre catalogues et DA_ItemSystem. UGridItemSubsystem::ResolveItem reste l'unique point de lecture. Aucun second registre, aucune table de 410 DataAssets, aucun nouveau mesh ni changement de politique de main, PA, portée, classe, type de dégâts, projectile ou action.
- Suspendre la suite d'ARMEMENT-INSPECTION02.3B.7 (dorure) et 02.4A/B jusqu'au nouveau socle. Ne pas perdre les matériaux/masques et la recette artistique locale. La bascule reprend les réglages authorés de rugosité et de gravures.

## 2. Provenance et source éditoriale courante

Classeur source : `ARMEMENT01_Catalogue_Armes_Boucliers_Niveaux_1_20_ARMEMENT01_2.xlsx` (historique Git), blob Git `c89e0b1a6c14956820b5d8f2fcb765d239768d71` au SHA de base. Lecture du ZIP/XML interne via les octets fournis par GitHub : 14 onglets (les documents historiques en annoncent 12), 82 lignes d'archétypes (4–85), 1640 profils (4–1643), 22 colonnes A:V dans la table de niveaux. Les colonnes M:N:O (nombre de dés, faces officielles, constante) sont l'autorité des dégâts ; E/F/L/U sont les projections, Q/R/S les cibles et écarts. G/H sont les protections, I/J/K les PA/portée/poids. Les dés légaux restent d4/d6/d8/d10/d12/d20 ; 260 profils passifs historiques n'ont pas de dés offensifs. La courbe de cibles utilise k1=0,11 et k2=0,016 sur le niveau historique ; elle ne régénère pas les dés.

Le [classeur N1–N5](../ARMEMENT01_Catalogue_Armes_Boucliers_Niveaux_1_5.xlsx) est l’autorité éditoriale courante. Il garde les 14 onglets, les formats, les unités et les textes approuvés. Le classeur N1–N20 reste consultable dans l’historique Git.

| Onglet | Travail LEVEL05.2 |
| --- | --- |
| Lisez-moi | N1–5, 410 profils, 14 onglets, lien de provenance |
| Catalogue | 82 identités et valeurs N1 inchangées ; réparer les liens vers la table de profils |
| Niveaux 1-20 | Renommer Niveaux 1-5, 410 lignes, colonnes existantes et provenance historique explicite |
| Raretés | Conserver les 5 catégories et codes ; exemples de niveau valides |
| Classes | Préserver les six classes et leurs affinités |
| Améliorations | Conserver le niveau immuable et les recettes, revoir uniquement exemples/seuils ARM |
| Uniques | 12 concepts, préserver noms/pouvoirs/acquisition ; convertir le niveau natif avec la règle de migration |
| Paramètres | Maximum ARM 5 ; cibles historiques remappées, pas de simple remplacement de 20 dans la formule |
| Implémentation UE5 | Contrat actuel et cible, ne pas restaurer les pipelines retirés |
| Affixes | Préserver le contenu et le statut proposé |
| Pénalités de niveau | Proposition non approuvée : ne plus comparer directement niveau ARM N1–5 et niveau personnage ; suspendre les exemples et recalibrer séparément |
| Contrat synthèse | Actualiser les règles de niveau et distinguer anciennes propositions / contrat courant |
| Narratif | Préserver intégralement (82 archétypes, textes et statuts) |
| Dimensions 3D | Préserver intégralement les gabarits, formats et statuts |

## 3. Base mécanique de conversion

Séparer deux fonctions : (a) la sélection de cinq profils de référence dans la source ; (b) la conversion d'un niveau historique d'une instance ou d'un placement. Elles ne sont pas des fallbacks runtime.

| Nouveau niveau | Finition | Ancien niveau de référence des stats (candidat initial) | Ancienne bande à migrer |
| --- | --- | ---: | --- |
| 1 | Brut | 1 | 1–4 |
| 2 | Soigné | 6 | 5–8 |
| 3 | Gravé | 10 | 9–12 |
| 4 | Magistral | 15 | 13–16 |
| 5 | Mythique | 20 | 17–20 |

Les ancres sont la proposition acceptée comme point de départ du chantier, pas un équilibrage final. Prélever chaque profil de dés et protections à l'identique, sans arrondir/interpoler les faces, sans multiplier le WD. Les anciens niveaux 1 et 20 gardent leurs profils respectifs. La conversion regroupe les niveaux historiques par bande (`1 + (OldLevel - 1) / 4`, division entière sur une valeur validée 1..20). Elle peut augmenter ou diminuer les caractéristiques d'un objet intermédiaire ; ne pas promettre la parité exacte d'un N2–19. N0 non ARM est inchangé ; valeurs invalides refusées, jamais clampées. Après bascule, aucune conversion dans ResolveItem ; N6–20 refusés. Les références de seuil historiques sont converties explicitement ; tester notamment le glint des catalyseurs N17 → N5 et les seuils d'ornement, pas la création d'effets nouveaux.

Exemple réel lu dans l'onglet de niveaux (ARM014, lignes 264, 269, 273, 278, 283) :

| Nouveau N | Ancien N | Jet | Min | Max | Moyenne |
| --- | ---: | --- | ---: | ---: | ---: |
| 1 | 1 | 1d4 + 2 | 3 | 6 | 4,5 |
| 2 | 6 | 1d4 + 8 | 9 | 12 | 10,5 |
| 3 | 10 | 1d8 + 12 | 13 | 20 | 16,5 |
| 4 | 15 | 1d12 + 22 | 23 | 34 | 28,5 |
| 5 | 20 | 2d10 + 33 | 35 | 53 | 44 |

L'épée conserve 2 PA, portée 1, poids 1,4 kg et armures nulles. La moyenne N5/N1 est ~9,78 ; c'est l'amplitude existante, non un nouvel objectif d'équilibrage. Examiner les sauts de puissance, la hiérarchie des familles, les résistances/armures, PV des monstres et la cadence de butin avant validation de la cible. Le test d'oracle doit couvrir tous les profils, pas seulement ARM014. Attendus structurels : 82×5=410 profils, dont 65 passifs (13 archétypes, sous réserve du contrôle de passivité de toutes les lignes), 22×5=110 profils jouables. Les 60 archétypes non matérialisés restent non jouables.

Le catalogue natif existant repose sur cinq règles de croissance par archétype et exceptions absolues. Recalculer les règles sur cinq points en conservant exactement les profils du nouveau XLSX validé ; ne pas réintroduire les anciennes structures retirées. Choisir la représentation la plus simple après contrôle de la capacité des règles actuelles. Aucun calcul de croissance depuis le classeur à l'exécution.

## 4. Progression artistique ARM014

Les cinq FinishId existants deviennent une correspondance directe N1..5, au lieu de quatre niveaux par bande. Les valeurs finales déjà authorées peuvent être conservées au niveau 5 ; renommer proprement les champs N20 vers N5 avec protection de la migration native (pas de perte de valeur sérialisée, pas de doublon permanent). Coefficient alpha=(N−1)/4, unique, dérivé du niveau physique. N1 conserve strictement le matériau original ; même mesh, masques, UV et MID par instance.

| N | Alpha | Rugosité delta | Gravures x | Dorure cible (à raccorder) |
| --- | ---: | ---: | ---: | ---: |
| 1 | 0 | 0 | 1 | 0 |
| 2 | 0,25 | -0,075 | 1,1875 | 0,25 |
| 3 | 0,5 | -0,150 | 1,375 | 0,5 |
| 4 | 0,75 | -0,225 | 1,5625 | 0,75 |
| 5 | 1 | -0,300 | 1,75 | 1 |

Rugosité (11/11), gravures (9/9), combinaison (7/7) déclarées validées en N1–20 ; catalogue combiné `6f3d6b0c` validé Windows. Dorure : recette native propriétaire 10/10, valeur finale choisie 1,0. Les modifications natives de dorure ne sont pas publiées au SHA de base, le troisième canal n'est pas encore raccordé en C++. Préserver ces modifications utilisateur ; publication native séparée si elles sont encore locales. La dorure décorative ne constitue pas une rareté ou un pouvoir. Les cinq grades restent à tester sous les éclairages Studio/Torche/Donjon et dans le jeu.

## 5. Persistance et bascule atomique

Décision propriétaire du 06.12.2026 : les parties du prototype sont jetables. Abandon définitif de la migration v27→v28, du transfert intermédiaire et de la rétrocompatibilité. À la bascule, CurrentSaveVersion=28 ; refus exact des versions antérieures, sans fallback. Les tests vérifient Save/Continue sur des parties neuves du format courant. Aucun export de sauvegarde personnelle, aucun nouvel archivage, aucun convertisseur. Préserver les deux Readables et les références authorées.

Adopter les deux packages convertis et vérifiés dans un seul lot avec le code N1–5 et les tests adaptés. Ne pas publier les données seules ni activer le plafond sans elles. Conserver les modifications locales des matériaux ARM014 et de L_MainMenu hors lot. Les changements de niveaux des personnages et des dés d20 sont exclus.

## 6. Plan de livraison

| Lot | Livrable | Porte |
| --- | --- | --- |
| LEVEL05.1 | Contrat et décision, inventaire structurel du vrai XLSX, correspondance initiale | Validation documentaire et agent Windows |
| LEVEL05.2 | Candidat XLSX N1–5, 410 profils vérifiés, formules/liens/14 onglets conservés, rapport des écarts et balance | Relecture mécanique du candidat ; aucun remplacement prématuré |
| LEVEL05.3 | Préflight de conversion et tests du modèle cible, constante centrale du niveau ARM, contrôle des références et des sauvegardes | Les tests N1–20 de l'existant restent valides jusqu'à la bascule |
| LEVEL05.4 | Bascule cohérente C++ + catalogues et packages natifs concernés, version v28 sans migration des parties anciennes, publication du classeur cible | Build Editor/Shipping, Grimrock, validation native, Save/Continue sur partie neuve |
| LEVEL05.5 | Atelier, Examiner, tooltips, outils de placement, labels et sélecteurs N1–5 (intégrer à la bascule si nécessaires à l'intégrité du runtime) | Contrat UMG/localisation, GPU et PIE |
| LEVEL05.6 | Recette globale : 410 profils, 110 jouables, 5 grades, loot, combat, réceptacles, monde, save, cook/package | SHA exact des validations Windows, preuve native et recette propriétaire |
| INSPECTION02 | Reprise ARM014 dorure N5, garde/pommeau/poignée selon besoin, puis laboratoire 02.4A/B | Recette artistique des cinq niveaux, puis audiovisuel |

Les jalons techniques ne sont pas des commits arbitraires par fichier. Respecter AGENTS.md : master exclusivement, parent/diff vérifiés, un commit par lot cohérent réversible, deux statuts Windows SUCCESS avant le lot technique suivant. Les statuts GPU/PIE et cook sont distincts. Aucune modification du moteur UE. Les nouveaux textes UI passent par UI.csv → ST_UI → WBP et le workflow localisé. Supprimer les anciennes constantes/règles/champs réellement devenus inutiles, après conversion native vérifiée. Ne pas transformer le chantier en audit général.

**Tests minimum de la cible :** résolution exacte des 410 profils depuis oracle XLSX indépendant, identités et passivité, vrais dés et moyennes, limites ARM N0/N6 refusées, non ARM N0, déterminisme, absence de mutation mécanique par rareté/effets, refus du format v27, round-trip du format courant, maintien des GUID et réserves dans les parties neuves, sources de loot/placements/réceptacles, cinq grades et MID indépendants, parité atelier/Examiner/runtime, thresholds, tests UI/GPU/PIE et packaging.

## Historique de préparation

Les sections suivantes décrivent le code et les preuves de chaque étape à sa date.

## 7. Situation du premier lot

Les données structurées du classeur source sont inspectées via le connecteur GitHub ; aucune édition XLSX ni écriture native réalisée. Le fichier binaire n'a pas encore pu être transféré vers l'environnement d'édition de classeur ; conserver la version Git intacte et obtenir les octets exacts avant LEVEL05.2. Le fichier du projet indexé sous le même nom n'a pas de chemin autorisé de matérialisation. La dorure locale est préservée. Le contrat courant de résolution N1–20 reste en vigueur jusqu'au lot de bascule.

## 8. LEVEL05.2 accepté et préflight des ancres

Le propriétaire a accepté le candidat N1–N5. Fichier `ARMEMENT01_Catalogue_Armes_Boucliers_Niveaux_1_5.xlsx`, 250 526 octets, SHA-256 `3a59de4ec9ef05ba70bf9120baee2b746ce25d2f224ccf58cf6bf3d45f9ef167`, blob Git attendu `a81154d863b5aabeeefa1649167aca93017fe199`. Les 14 onglets sont présents, les 410 lignes et leurs ancres W=1/6/10/15/20 ont été relues ; 65 lignes passives, colonnes T/V OK et moyennes calculées cohérentes. Le binaire accepté est disponible dans le clavardage ; son transfert vers GitHub nécessite le checkout local (le connecteur ne lit pas les octets de ce fichier sandbox). Le classeur historique reste l'autorité effective du runtime N1–20 jusqu'à la bascule.

Préflight `Grimrock.RPG.ARMEMENT.LEVEL05.AnchorPreflight` : oracle de test indépendant extrait des colonnes M/N/O/G/H du candidat accepté, index ARM001–082 et niveau cible 1–5. Comparaison des 410 ancres via le résolveur canonique **historique**, des cinq valeurs mécaniques variables et de la passivité (65). Aucun accès Excel au runtime, aucun second catalogue ; les 410 entrées sont exclusivement un oracle d'automatisation, réutilisable pour la validation N1–N5 à la bascule. Les propriétés invariantes authorées (PA, portée, etc.) ne sont pas réécrites par ce préflight ; elles seront conservées et vérifiées lors de la conversion native. Si une ancre diffère, diagnostiquer avant écriture native, ne pas masquer la divergence. Aucune modification du resolver ou des assets, aucune conversion de sauvegarde. Le résultat Windows du nouveau test n'est pas encore connu.

## 9. Catalogue publié et conversion compacte (LEVEL05.3)

Le classeur approuvé a été publié sur `4785ee98` ; le blob vérifié est `a81154d863b5aabeeefa1649167aca93017fe199`. Le préflight indépendant `09089d9b` a obtenu SilentTask et LocalAuto SUCCESS, donc les 410 ancres concordent avec le catalogue natif historique. L'ancien fichier reste nécessaire jusqu'à la bascule.

Le convertisseur temporaire de l'éditeur `GridArmamentLevel05Conversion` échantillonne les cinq ancres de chaque archétype via TryResolve, copie le profil et remplace exclusivement ses cinq règles de croissance. Il conserve N1 et les données invariantes. Pour chaque règle, une base constante avec exceptions constitue un résultat de secours exact ; les intervalles 1..4 et les pentes entières déduites des cinq valeurs sont examinés, en conservant la première solution nécessitant le moins d'exceptions. Aucun arrondi de dé ou interpolation numérique. La conversion ne s'applique qu'au catalogue historique identifié ; elle ne doit pas être répétée sur un catalogue déjà converti. Le test de préflight n'écrit aucun package et n'active pas N1–5 en production. Le dispositif de bascule devra ensuite garantir le format source exact et l'application unique avant toute écriture.

Calcul indépendant sur l'oracle validé : 410 règles, dont 214 sans exception, 73 avec une exception, 57 avec deux et 66 avec trois ; total 385 exceptions. Le test `Grimrock.RPG.ARMEMENT.LEVEL05.GrowthConversion` doit vérifier les 410 profils en mémoire, 65 passifs, les bornes des règles, les invariants et les cas synthétiques ; la référence de 385 exceptions est vérifiée à l'exécution. Les tests AnchorPreflight et GrowthConversion se complètent : source XLSX vs source UE, puis source UE vs cible temporaire. Aucun changement du format sérialisé, des lecteurs de sauvegarde ni des limites runtime. Le convertisseur sera retiré après bascule, sauf besoin d'outil d'authoring démontré. Validation Windows requise avant la suite.

## 10. Centralisation des bornes actives (LEVEL05.3)

Le lot de conversion compacte `135e6bfe` a obtenu SilentTask et LocalAuto SUCCESS. Le nouvel en-tête `Runtime/Items/GridItemLevel.h` définit MaxArmament=20, IsArmament, IsPhysical et la progression normalisée. Il remplace les bornes numériques dispersées dans les contrôles de catalogue, résolution, inventaire, kits, réceptacles, loot, palette et atelier. IsPhysical vérifie seulement la plage numérique N0–Nmax : la résolution canonique doit toujours vérifier le type réel (N0 non ARM, N1–Nmax ARM). Aucun niveau personnage ou dé d20 modifié. Les cinq finitions gardent leurs bandes actuelles ; le nombre de profils passifs attendus dépend du nombre de niveaux (13 × MaxArmament). Les sliders et le formatage gardent exactement le comportement N1–20. Les métadonnées UPROPERTY, libellés historiques, tests de production spécifiques et autres seuils de données seront adaptés à la bascule native ; aucune nouvelle clé UI, aucun WBP modifié. Le test RangePolicy contrôle la plage actuelle et la neutralité des bornes. Pas de modification d'asset ni de format SaveGame, pas de changement effectif de plafond ; ne changer la constante qu'avec la bascule cohérente des données et tests.

## 11. Préparation de la conversion des références natives (LEVEL05.4)

Centralisation `6f9bfc05` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE SUCCESS. La conversion historique est maintenant explicitement isolée dans GridArmamentLevel05Conversion::TryMapSourceLevel : ARM N1–20 vers 1+(N−1)/4, non ARM N0 vers N0, refus hors contrat sans écrire la destination. Le test SourceLevelMapping couvre les 20 niveaux et les cas invalides. Ce helper n'est jamais appelé par le runtime et ne constitue pas une migration idempotente sans contrôle externe de version/source.

Le test NativePlacementPreflight lit les DataAssets natifs via AssetRegistry, puis vérifie l'identité et le niveau source via le registre canonique et calcule les changements sans les appliquer. Périmètre : GridLevelAsset (loose items, item spawns, contenu initial des réceptacles), palettes (entrées collectables), définitions monde (contenu initial), MonsterDefinitionAsset (loot), RPGClassAsset (kits), seuils visuels ornement/effets. Les changements sont tracés avec package, champ et niveau source/cible ; le test vérifie l'absence de changement du dirty flag et les classes d'assets attendues. La cartographie des packages et le nombre de changements seront établis lors de l'exécution Windows. Aucun SavePackage, aucun changement de limite active. Les données éventuellement portées directement par les .umap, les CDO Blueprint, les presets et les sauvegardes v27 ne sont pas couverts par ce test ; ils nécessitent le contrôle dédié de bascule, sans présumer qu'ils sont vides. La conversion de sauvegarde doit rester séparée et sur copies. Ne pas transformer le préflight en second registre.

## 12. Projection des sauvegardes v27 (LEVEL05.4)

Le préflight natif `5cba726d` a obtenu SilentTask et LocalAuto SUCCESS. Le nouveau helper Editor-only SaveProjection projette les instances dans une copie en mémoire de PartyInventoryState et DungeonRuntimeState, marquée v28, sans modifier la sauvegarde source ni l'encodeur. Il réutilise ValidateDungeon pour les conteneurs monde/PIT/réceptacles, puis le registre historique pour chaque identité et le mapping source. Il visite inventaires actifs et pool, équipements par champs réfléchis, curseur occupé, objets au sol y compris projectiles persistants, réceptacles et transit inter-niveaux. Il refuse les GUID dupliqués entre ces propriétaires, niveaux/quantités invalides, et identités résiduelles dans un slot déclaré vide. Les raccourcis référencent les identités et sont copiés sans modification. Pas de niveau de personnage, de ressource personnelle, de quête ou de timer modifié.

Décision de sécurité pour les réserves d'armure d'instance ARM : préserver le nombre absolu de points restants, plafonné à la nouvelle réserve nominale, plutôt que recharger l'objet ou conserver un pourcentage susceptible d'augmenter les points restants. Le champ Absorbed est recalculé sur l'ancre mécanique, ou conservé si le nominal est identique. Une réserve épuisée reste épuisée. Les non-ARM restent inchangés. Les états du monde ne possèdent pas de champs Absorbed dans le schéma v27 ; le helper n'invente pas de nouvelle donnée. Les ressources personnage restent copiées telles quelles ; le traitement des agrégats/reconstruction et la validation du vrai round-trip doivent être vérifiés lors de la bascule.

Le test `Grimrock.RPG.ARMEMENT.LEVEL05.SaveProjection` couvre une sauvegarde synthétique multi-conteneurs, les cas d'armure, l'intégrité du source par projection réfléchie, le refus de doublon et de version cible. La projection n'est pas un fichier v28 utilisable : Serialize force actuellement CurrentSaveVersion=27, et le chargement vérifie strictement la version. Ne jamais sérialiser ces données converties en v27. L'encodage, la relecture cible, les ressources agrégées, l'outil de transfert entre versions et la recette sur copies réelles restent à faire. Aucun accès aux slots personnels, aucun fichier save ou package écrit par ce lot. Les cartes/CDO/presets restent à contrôler séparément.

## 13. Export natif isolé (LEVEL05.4)

Projection des sauvegardes `0a2fc4e0` : SilentTask et LocalAuto SUCCESS. Les 18 recettes C++ de RPGStartingEquipmentPresetCatalog sont N1 ARM/N0 non ARM ; aucune conversion requise. Le parcours des DataAssets validé par NativePlacementPreflight est désormais partagé avec le commandlet `GridArmamentLevel05Stage`. Il contrôle les 410 ancres source indépendantes, convertit les règles compactes et les références authorées en mémoire, puis exporte uniquement les packages DataAsset concernés vers un répertoire externe neuf. Aucune sauvegarde dans Content, aucun accès aux fichiers .sav, aucune publication automatique. Contrôle de non-modification des SHA1 source, empreintes des packages exportés, détail des changements et marqueur COMPLETE seulement en fin de succès ; une sortie incomplète est à écarter. Le commandlet ne constitue pas une validation du format cible.

Avant export, garde ciblée des cartes / Blueprint packages : inspection des contenus initiaux des réceptacles, des inventaires de composants, des conteneurs runtime authorés et des littéraux non connectés ItemLevel >1. Si un cas demande une migration directe, refuser l'export et examiner la référence ; aucune exclusion systématique de L_Dungeon. Cette garde n'analyse pas toute la logique dynamique des graphes ni toutes les structures personnalisées ; la recette native finale demeure nécessaire. Le commandlet est réservé à la version source N1–20 et doit être lancé dans un checkout propre, au SHA validé, sans Unreal ouvert, avec `-Stage -Output=<nouveau répertoire absolu extérieur au projet>`. Ne jamais recopier les packages exportés dans le runtime N1–20 ni publier les données seules. Après la validation du commandlet et la préparation du code cible, la bascule atomique doit adopter les packages dans un worktree isolé et valider N1–5 avant commit. Le commandlet et le convertisseur historique seront retirés de la cible, sans dépendance runtime au classeur.

## 14. Export DataAssets vérifié et transfert privé des sauvegardes

Le commandlet `f4274166` a obtenu SilentTask et LocalAuto SUCCESS. Export Windows exécuté le 06.12.2026 : COMPLETE profiles=410 packages=2 fields=5, quatre cartes et 76 Blueprints examinés. Les cinq changements authorés sont exclusivement les seuils Effects 17→5 pour VIS_ArcaneOrb_01, VIS_ArcaneWand_01, VIS_ElementalStaff_01, VIS_FireWand_01 et VIS_HolyScepter_01. Aucun niveau de placement/loot/kit/réceptacle modifié. SHA1 source/export confirmés True/True pour les deux packages : DA_WeaponCatalogue 1EC4603CC1B0C514B30EA7D878127B195C3B83A4 → 1ED41C665EDF5A1DBEFAD0F6845B50AD0346879C ; DA_WeaponVisualCatalogue 78221ED39376F84671A994C631BC14C40F0963F6 → 42AA224402E9E40F950FC2AD6585401C32F99D8B. Le Main a renvoyé 0 mais le bilan Unreal signale une erreur de redirection Niagara dans LVL_Showroom_A (carte démo locale non versionnée ; les seules cartes Git sont L_Dungeon et L_MainMenu). Ne pas réparer le moteur ni adopter cette carte dans la migration. Export retenu pour recette cible, pas encore validé en N1–5. Les deux matériaux locaux ARM014 et L_MainMenu sont hors lot ; les protéger.

Avant retrait de l'autorité N1–20, le mode `-ExportSave -SnapshotRoot=<répertoire externe> -File=<nom.sav>` du commandlet existant lit exclusivement une copie dans Original et écrit sans écrasement Handoff/<nom>.level05. Les répertoires doivent exister et être ordinaires, sans jonctions. Il réutilise le lecteur v27 exact, la projection déjà validée et un transport temporaire de propriétés UE5.5.4 marqué v28 (magic GRL5, version de transport et SHA1 du payload). Il contourne volontairement l'override Serialize de la sauvegarde uniquement pour ce transport editor-only, jamais pour produire un faux .sav v27. Il relit les propriétés et compare leur projection durable avant toute écriture, puis vérifie les octets du fichier produit et de la copie source. Le test SaveProjection est étendu au round-trip du transport et à la corruption ; un cas minimal passe par le vrai encodeur/lecteur v27. Le transport n'est pas une sauvegarde jouable, ne doit pas être publié ni placé dans Saved/SaveGames. Le futur outil cible devra reconstruire les caches d'identité/progression/status, valider les références et ressources dans le registre N1–5, produire et relire un vrai v28. Les fichiers v27 originaux restent inchangés et protégés. Aucun nouveau package ni sauvegarde modifié par ce commit. Retirer les helpers historiques après la recette, conserver le transport uniquement jusqu'à la conversion validée.

## 15. Correction du crash de duplication (LEVEL05.4)

Le lot `48edd771` a compilé mais LocalAuto a échoué pendant SaveProjection. Le journal Windows fourni le 06.12.2026 indique le refus du CharacterId de CharacterPool[0] par le sérialiseur, suivi d'une violation d'accès dans DuplicateObject<UGrimrockPartySaveGame>, GridArmamentLevel05SaveProjectionTests.cpp:123. Le préflight précédent est positif (146 champs, 45 références ARM, 5 seuils, 1 package de références). Le problème provient de la duplication UObject qui déclenche l'override Serialize et ses règles v27, pas du transport lui-même démontré à ce stade.

Correction : supprimer DuplicateObject des deux chemins LEVEL05. L'exporteur réutilise exclusivement l'objet privé désérialisé par LoadExact, après validation de la projection ; les octets d'entrée restent constants et les fichiers originaux intacts. Le test synthétique construit un nouvel objet de transport et attribue un GUID valide au personnage de réserve ; il conserve tous les contrôles de projection, de corruption, de comparaison des propriétés durables et de round-trip natif minimal. Ne pas assouplir Serialize, ne pas modifier le moteur ou les packages, ne pas masquer les erreurs du test. Le transport et l'export réel de copies restent soumis à la validation Windows de la correction. Les deux packages natifs précédemment exportés restent inchangés.

## 16. Décision finale de périmètre — prototype sans migration de sauvegarde

Le propriétaire demande explicitement d'arrêter la conservation/migration des anciennes parties : elles sont jetables. Cette décision remplace toutes les exigences de migration et de protection spécifique des parties v27 figurant dans les sections historiques précédentes. Les outils LEVEL05 de conversion native et de sauvegarde (commandlet Stage, NativePlan, Conversion, tests de préflight historiques, SaveProjection, SaveExport et SaveHandoff) sont retirés après l'export des deux packages vérifiés. Les deux catalogues cibles et l'oracle indépendant restent utiles. Le journal de l'exécution locale indique une compilation réussie puis un export de sauvegarde refusé par le commandlet (code 1) ; ne pas le diagnostiquer ni le relancer. Aucun fichier de sauvegarde local supprimé par ce lot. À la bascule, porter MaxArmament à 5 et CurrentSaveVersion à 28, adapter les limites, les finitions, les métadonnées et les tests au modèle cible, refuser v27 et valider une partie neuve. Le nouveau catalogue XLSX est publié. L'ancien classeur sera retiré de l'autorité courante lors de la bascule. Le code actif reste N1–20 tant que les deux packages n'ont pas été adoptés simultanément avec la cible C++.

## 17. Bascule LEVEL05.4

Les armements utilisent N1–N5 et les autres objets utilisent N0. Les limites d’édition, d’inspection, de placement et de butin appliquent ce contrat. Le niveau des personnages et le d20 sont indépendants.

La bascule adopte les deux DataAssets de l’export natif vérifié au §14. Le test `Grimrock.RPG.ARMEMENT.LEVEL05.CatalogueProfiles` compare les 410 profils natifs aux valeurs issues du classeur. Il contrôle les 65 profils passifs et le refus des niveaux N0 et N6 pour les armements.

Les cinq finitions correspondent directement à N1–N5. L’effet persistant des cinq catalyseurs s’applique à N5. Deux redirections de propriété Unreal chargent les réglages sérialisés de rugosité et de gravures dans `BladeRoughnessDeltaN5` et `EngravingHighlightN5`. Les deux canaux utilisent le même coefficient calculé sur quatre intervalles.

Une nouvelle partie utilise le format v28. Le lecteur exige cette version exacte et refuse v27. Le raccordement de la dorure et la recette visuelle des cinq grades relèvent de la suite du chantier.
