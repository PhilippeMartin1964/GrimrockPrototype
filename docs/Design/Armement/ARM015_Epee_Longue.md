# ARM015 — Épée longue

**ARM015.01 — fiche artistique et relevé de l'existant — 12.12.2026**  
Base examinée : `962a713f6ace40145e03aa95707af4912b0608d3`. WORKSHOP-UI01 à UI09 clôturés. Référence [ARM014](ARM014_Epee_Droite.md), recette artistique 7/7, SHA SPATIAL-REF01 `0ec0ec0ee50a15aeef5bbec702ce1ac325580c05` : quatre statuts Windows SUCCESS vérifiés. Relevé documentaire réalisé ; recette géométrique native à effectuer. Aucun Codex, code, asset ni mécanique modifié.

Fiche structurée suivant les 12 rubriques de [DESIGN01](ARMEMENT_DESIGN01_FICHE_MAITRESSE.md). Les faits documentaires et historiques sont distingués des mesures natives manquantes et des propositions. Les pointeurs LFS attestent les fichiers versionnés, pas leurs propriétés sérialisées ni leur rendu.

## 01 — Identité et intention artistique

| Paramètre | ARM014 | ARM015 |
|---|---|---|
| ArchetypeId | ARM014 | ARM015 |
| ItemId | Weapon_StraightSword_01 | Weapon_LongSword_01 |
| Nom FR (matrice FX01) | Épée droite | Épée longue |
| VisualId | VIS_StraightSword_01 | VIS_LongSword_01 |
| Famille | Sword | Sword |
| BuildKind / slot | MeleeOneHand / MainHand | MeleeOneHand / MainHand |
| ClassId manifeste | Warrior | Warrior |
| ActionId | Attack_StraightSword_01 | Attack_LongSword_01 |
| MigrationPresentationId | PRES_ARM014 | PRES_ARM015 |
| Acceptation artistique | Acquise | Pending |

Source : manifeste de production et matrice FX01. Le test `Grimrock.RPG.ARMEMENT01.10.3.ProductionBindings` exerce les identités, la liaison MainHand, l'icône et le mesh. La clé MigrationPresentationId n'est pas une autorité runtime : vérifier l'action/présentation réellement résolue dans l'atelier. Les deux anciens chemins de définition sous Core/DataAssets/Weapons du manifeste ne figurent plus dans l'arbre ; les packages canoniques existent sous Core/DataAssets/Items/Definitions. Écart documentaire consigné, sans changement de manifeste ni restauration de package historique. Description FR/EN, nom EN, WeightKg et Tags : à relever dans la définition native. ClassId indique une orientation, pas une nouvelle restriction.

**Intention proposée** : lame plus longue et silhouette distincte de l'épée droite, acier travaillé, sensation de poids plus marquée, univers médiéval fantastique sobre. Conserver les formes et motifs réellement présents. Ne pas changer le maniement à une main, les statistiques ni imposer une longueur chiffrée arbitraire.

## 02 — Géométrie, fabrication et import (ARM015.01)

| Paramètre | ARM014 historique | ARM015 |
|---|---|---|
| StaticMesh | SM_Weapon_StraightSword_01 | SM_Weapon_LongSword_01 présent |
| Dimensions AABB | env. 22 × 7 × 90 cm | À mesurer en pose neutre |
| LOD0 | 30 493 triangles / 20 289 sommets | À relever si nécessaire |
| UV / slots | UV0, Material_001 | À relever |
| Origine | pointe Z=0, pommeau Z=90 cm | À mesurer |
| Sockets | Motion_Grip (0,0,77) cm ; FX_BladeTip à l'origine | Présence et positions à contrôler, pas de socket inutilisé |
| WorldMesh / EquippedMesh / transform | même mesh, transform local identité documenté | À relever dans l'atelier |
| Matériau | MI_StraightSword | MI_LongSword présent ; slot et parent effectifs à vérifier |
| Source Blender/FBX et droits | voir fiche ARM014 | À renseigner, aucune source inventée |

Contrôler les deux faces, silhouette, normales, échelle dans une cellule de 200 cm, contact et clipping en Sol/Décor. L'AABB affichée est celle du composant ; une pose tournée peut fausser la longueur intrinsèque. Noter les axes et la pose. Ne pas refabriquer le mesh si ces contrôles sont satisfaisants.

## 03 — Matériaux et textures PBR (ARM015.02)

Packages confirmés dans l'arbre, préfixe UE /Game/GrimrockPrototype/ :

- Meshes/Weapons/SM_Weapon_LongSword_01
- UI/Icons/Weapons/T_Weapon_LongSword_01
- Art/Materials/Instances/Weapons/MI_LongSword
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_BC
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_N
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_ORM

Vérifier liaisons effectives, parent/slots, sRGB BC oui / N et ORM non, compression, résolution et aspect réel de la lame, garde, poignée, pommeau. N1 conservé si satisfaisant. Le dépôt contient MI_StraightSword_Progression et les masques StraightSword ProgressionMask et EngravingMask, mais aucun équivalent nommé LongSword ; cela n'exclut pas un autre raccordement. Vérifier VIS_LongSword_01. Les masques ARM014 dépendent de sa géométrie et UV, ne pas les recopier. Réutiliser le master compatible et fabriquer uniquement les ressources spécifiques indispensables si le relevé le justifie. Aucun changement de master partagé sans contrôle des utilisateurs.

## 04 — Progression esthétique N1–N5 (ARM015.03)

Réutiliser LEVEL05.4, cinq finitions et MID indépendantes. Référence ARM014, calculée par interpolation des endpoints documentés (ce ne sont pas des valeurs ARM015) :

| N | Delta rugosité lame | Gravures × | Dorure |
|---|---:|---:|---:|
| 1 | 0 | 1 | 0 |
| 2 | -0,075 | 1,1875 | 0,25 |
| 3 | -0,150 | 1,375 | 0,50 |
| 4 | -0,225 | 1,5625 | 0,75 |
| 5 | -0,300 | 1,75 | 1 |

Observer d'abord le rendu actuel ARM015, les quatre transitions et N1/N5 en Studio, Torche, Donjon. Si nécessaire, raccordement localisé : rugosité lame puis gravures/dorure selon motifs réellement présents. Ne pas imposer ces endpoints à ARM015, ne pas modifier les Finishes communes ni créer cinq meshes. UI07 transfère les endpoints uniquement en N5 pour les profils compatibles. Pas de halo physique systématique.

## 05 — Représentation, placement et manipulation (ARM015.04)

Contrôler Examen, Sol, Décor, Main selon disponibilités réelles ; pas de projectile inventé. Pivot, axes, pose, collision, taille dans une cellule, clipping, icône lisible à 48 × 48, mesh équipé et rendu réel. La vue Main de l'atelier ne constitue pas une animation de bras. Réutiliser SPATIAL-REF01 et conserver les placements corrects. Ne pas modifier L_Dungeon.

## 06 — Mécaniques et usage (lecture seule)

Oracle indépendant LEVEL05 : `Source/GrimrockPrototype/Private/Tests/GridArmamentLevel05Oracle.h`, issu du classeur approuvé. Les expressions sont les dés de base, pas les dégâts effectifs.

| N | ARM014 | ARM015 |
|---|---|---|
| 1 | 1d4+2 | 1d4+3 |
| 2 | 1d4+8 | 2d4+6 |
| 3 | 1d8+12 | 2d6+11 |
| 4 | 1d12+22 | 2d10+20 |
| 5 | 2d10+33 | 3d10+32 |

Protections physique et magique de l'oracle : 0 pour les deux à tous niveaux. Portée, PA, précision, type, attribut, réactions : lire dans le profil résolu, ne pas déduire de la lame. Les tests fonctionnels ne valent pas approbation artistique. Aucune attaque lourde/parade/défense fictive.

## 07 — SFX (ARM015.05)

FX01 documente les deux épées pilotes : Standard au départ, Fast au raté, quatre variantes chair, contacts métal/bois et quatre Critical Flesh. Vérifier les liaisons actuelles de PRES_ARM015, le fallback ImpactHitAudio, les variantes, volume et pitch. Réutiliser les ressources ElevenLabs déjà documentées et acceptées pour ARM014 si leur écoute convient ; ne pas générer de nouveaux sons sans besoin avéré. Intention : souffle légèrement plus ample, contact crédible, pas de matière inventée pour un contact inconnu. Respecter le routage critique chair et les résultats réels. Contrôler la séquence et les utilisateurs du profil avant changement, ne pas modifier les ressources partagées. Voir le manifeste SFX01 pour les sources et droits.

## 08 — VFX (ARM015.06)

La matrice historique FX01 prévoyait un sillage plus large. La direction ARM014.08.2 prévaut désormais : ni épée flottante, ni traînée systématique, impact discret visible sur toucher, aucun burst sur raté. SPATIAL-REF01 n'a migré que PRES_ARM014 ; ARM015 reste à relever, ne pas présumer CONTACT.

Candidat à essayer : NS_Impact_Generic_01 existant inchangé, ImpactHitVFX.ReferenceFrame=Contact, LocationOffset=(5,0,0) cm dans la normale extérieure, RotationOffset identité, Scale=(1,1,1), non attaché, socket vide. Le système de référence conserve 8 sprites de 3–6 cm et 0,15–0,25 s. Référentiel et références à éditer nativement (UI07 ne les transfère pas). Vérifier AttackVFX et ImpactMissVFX, viser des canaux vides si sans usage propre. Pas d'effet persistant sans justification. Reprendre la preuve rat/gobelin, quatre orientations, mortel/raté et torche secondaire.

## 09 — Mouvement et cadence (ARM015.06/07)

Relever MotionStyle, bAnimateHeldItem, MotionDurationSeconds, ImpactDelaySeconds, RecoveryDelaySeconds, PeakLocationOffset/RotationOffset, FeedbackDurationSeconds. Cible proposée : aucune épée flottante ; bAnimateHeldItem=false si nécessaire. Ne pas copier les délais ARM014 sans recette. Ne pas modifier l'intervalle global de frappe multiple ou les règles de combat. Contrôler départ, impact, raté, critique et fin.

## 10 — Examen 3D et atelier

ARM015 N1, Examen, Studio, Recentrer, cotation active, Identité/propriétés/matériaux : relever AABB/axe, poids, mesh, transform, slots, source/parent et état de progression. Examiner les deux faces. ARM014 N1 séparément dans le même contexte ; A/B compare deux niveaux d'un même objet, pas deux armes différentes. Observer ARM015 N1/N5 sans modifier les propositions. Les rapports exportés dans Saved/DevTemp/Inspection documentent les sources et le canal sélectionné, mais pas l'AABB ; joindre les mesures ou une capture séparée. Aucun asset à sauvegarder pour ce relevé. Ouvrir les propriétés natives seulement si nécessaire.

## 11 — Autorités d'édition

DA_ItemSystem et ses quatre catalogues restent l'autorité de résolution. Définition actuelle : /Game/GrimrockPrototype/Core/DataAssets/Items/Definitions/DA_Weapon_LongSword_01.DA_Weapon_LongSword_01. DA_WeaponCatalogue : mécanique ; DA_WeaponVisualCatalogue : visuels/finition ; DA_ActionCatalogue : actions et bindings ; DA_ActionPresentationCatalogue : médias et timing. Les deux derniers profils à vérifier par identité résolue, jamais par index figé. Les meshes, MI, textures, NS et sons sont les ressources natives. WeaponArtisticProgress.csv porte uniquement les décisions humaines.

## 12 — Recette et approbation

| Étape | État |
|---|---|
| ARM015.01 — fiche et relevé GitHub | Réalisé |
| ARM015.01 — mesures et silhouette native | 4/6 ; proportions à corriger par le propriétaire |
| ARM015.02 — PBR | À traiter |
| ARM015.03 — cinq niveaux | À traiter |
| ARM015.04 — placement | À traiter |
| ARM015.05 — SFX | À traiter |
| ARM015.06 — VFX/mouvement | À traiter |
| ARM015.07 — atelier/PIE | À traiter |
| ARM015.08 — clôture | Pending |

Recette immédiate sans écriture : ARM015 N1 résolu et distinct d'ARM014 ; silhouette satisfaisante ; dimensions XYZ et axe notés ; mesh/slots/MI/transform relevés ; deux faces et pose Sol/Décor sans défaut majeur ; progression actuelle et rendu N1/N5 identifiés. Si une mesure manque, ouvrir seulement la ressource native nécessaire. Pas d'audit ni nouveau test sans anomalie. La ligne ARM015 du suivi pointe vers cette fiche ; tous contrôles et décision restent Pending. Prochaine décision : conserver ou corriger la géométrie après relevé. Ne pas commencer ARM015.02 avant cette recette ou décision explicite.

## Sources

- [ARM014](ARM014_Epee_Droite.md), [DESIGN01](ARMEMENT_DESIGN01_FICHE_MAITRESSE.md), [atelier](ARMEMENT_INSPECTION02_2_ATELIER_V1.md).
- [LEVEL05.4](ARMEMENT_LEVEL05_SPECIFICATION.md#17-bascule-level054), [FX01](../ARMEMENT_FX01_AUDIO_VFX_PROGRESSION_N1_N20.md), [matrice](../ARMEMENT_FX01_ACTIVE22_CUE_MATRIX.csv), [SFX01](../ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.md).
- [SPATIAL-REF01](../../Architecture/SPATIAL_REF01_COORDINATE_SYSTEMS.md), [norme objets](../../Architecture/ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md).
- [Manifeste](../../../Config/Armement/WeaponProductionManifest.csv), [suivi](../../../Config/Armement/WeaponArtisticProgress.csv), GridArmamentLevel05Oracle.h, GridEditorARMEMENT01103WarriorFunctionalTests.cpp, GridItemCatalogues.cpp, SGridItemWorkshop.cpp.

## 12.12.2026 — Recette ARM015.01 et convention MESH

Recette propriétaire **4/6** : silhouette distincte d'ARM014, deux faces satisfaisantes, base N1 matériau/textures satisfaisante, placement Sol/Décor satisfaisant. Proportions et conservation du mesh non acceptées : l'épée longue évoque une épée à deux mains. Le propriétaire effectuera la correction de géométrie. Dimensions XYZ et poids non relevés ; aucune valeur inventée. Les domaines Geometry et PBR du suivi ne sont pas clôturés par cette recette partielle.

Décision : appliquer [ARMEMENT-MESH01](../../Architecture/ARMEMENT_MESH01_MESH_AUTHORING_CONTRACT.md), X largeur, Y épaisseur, Z hauteur, pointe à l'origine et pommeau vers +Z, face dans XZ. Corriger les proportions sans changer les règles MainHand/MeleeOneHand. Préserver UV, MI, textures, identité et slots autant que possible ; vérifier collisions, sockets et transformations après réimport. Relever les dimensions natives et refaire la recette de géométrie/placement avant ARM015.02. Aucune modification binaire dans le lot documentaire.
