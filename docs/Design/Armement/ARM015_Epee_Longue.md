# ARM015 — Épée longue

**ARM015.01 — géométrie et proportions : recette propriétaire validée 8/8 le 01.01.2027**

Base examinée : `962a713f6ace40145e03aa95707af4912b0608d3`. WORKSHOP-UI01 à UI09 clôturés. Référence [ARM014](ARM014_Epee_Droite.md), recette artistique 7/7, SHA SPATIAL-REF01 `0ec0ec0ee50a15aeef5bbec702ce1ac325580c05` : quatre statuts Windows SUCCESS vérifiés. Relevé documentaire initial du 12.12.2026 ; depuis, géométrie native révisée et acceptée (voir historique et clôture). Aucun code ni mécanique modifié.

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

| Paramètre | ARM014 historique | ARM015 révisé au 31.12.2026 (voir relevés en fin de fiche) |
|---|---|---|
| StaticMesh | SM_Weapon_StraightSword_01 | SM_Weapon_LongSword_01 présent |
| Dimensions AABB | env. 22 × 7 × 90 cm | 25,00 × 3,28 × 118,09 cm, pose native |
| LOD0 | 30 493 triangles / 20 289 sommets | 5 840 triangles / 3 777 sommets |
| UV / slots | UV0, Material_001 | UV0, Material_001 |
| Origine | pointe Z=0, pommeau Z=90 cm | pointe à (0,0,0) à la précision utile, pommeau Z=118,09 cm |
| Sockets | Motion_Grip (0,0,77) cm ; FX_BladeTip à l'origine | aucun ; besoin fonctionnel à vérifier |
| WorldMesh / EquippedMesh / transform | même mesh, transform local identité documenté | WorldMesh natif, EquippedMesh nul (repli WorldMesh), transform identité |
| Matériau | MI_StraightSword | MI_LongSword ; M_GrimrockSurface_Master, Material_001 |
| Source Blender/FBX et droits | voir fiche ARM014 | FBX local conservé ; variante ARM01501_Poignee16cm (voir ci-dessous) ; droits/source de création à renseigner |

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
| ARM015.01 — mesures et silhouette native | Validé 8/8 le 01.01.2027 ; prise de 16 cm, collision corrigée, mesh accepté |
| ARM015.02 — PBR | Prochain jalon (à engager après validation Windows du commit ARM015.01) |
| ARM015.03 — cinq niveaux | À traiter |
| ARM015.04 — placement | À traiter |
| ARM015.05 — SFX | À traiter |
| ARM015.06 — VFX/mouvement | À traiter |
| ARM015.07 — atelier/PIE | À traiter |
| ARM015.08 — clôture | Pending |

ARM015.01 est accepté dans son périmètre géométrique (8/8, voir clôture datée). La base N1 a passé le contrôle visuel de géométrie ; sa validation PBR détaillée et les recettes artistiques des étapes ultérieures ne sont pas anticipées. La décision globale du registre reste Pending.

## Sources

- [ARM014](ARM014_Epee_Droite.md), [DESIGN01](ARMEMENT_DESIGN01_FICHE_MAITRESSE.md), [atelier](ARMEMENT_INSPECTION02_2_ATELIER_V1.md).
- [LEVEL05.4](ARMEMENT_LEVEL05_SPECIFICATION.md#17-bascule-level054), [FX01](../ARMEMENT_FX01_AUDIO_VFX_PROGRESSION_N1_N20.md), [matrice](../ARMEMENT_FX01_ACTIVE22_CUE_MATRIX.csv), [SFX01](../ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.md).
- [SPATIAL-REF01](../../Architecture/SPATIAL_REF01_COORDINATE_SYSTEMS.md), [norme objets](../../Architecture/ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md).
- [Manifeste](../../../Config/Armement/WeaponProductionManifest.csv), [suivi](../../../Config/Armement/WeaponArtisticProgress.csv), GridArmamentLevel05Oracle.h, GridEditorARMEMENT01103WarriorFunctionalTests.cpp, GridItemCatalogues.cpp, SGridItemWorkshop.cpp.

## 12.12.2026 — Recette ARM015.01 et convention MESH

Recette propriétaire **4/6** : silhouette distincte d'ARM014, deux faces satisfaisantes, base N1 matériau/textures satisfaisante, placement Sol/Décor satisfaisant. Proportions et conservation du mesh non acceptées : l'épée longue évoque une épée à deux mains. Le propriétaire effectuera la correction de géométrie. Dimensions XYZ et poids non relevés ; aucune valeur inventée. Les domaines Geometry et PBR du suivi ne sont pas clôturés par cette recette partielle.

Décision : appliquer [ARMEMENT-MESH01](../../Architecture/ARMEMENT_MESH01_MESH_AUTHORING_CONTRACT.md), X largeur, Y épaisseur, Z hauteur, pointe à l'origine et pommeau vers +Z, face dans XZ. Corriger les proportions sans changer les règles MainHand/MeleeOneHand. Préserver UV, MI, textures, identité et slots autant que possible ; vérifier collisions, sockets et transformations après réimport. Relever les dimensions natives et refaire la recette de géométrie/placement avant ARM015.02. Aucune modification binaire dans le lot documentaire.

## 31.12.2026 — ARM015.01 : état initial après réimport du propriétaire (historique avant correction)

**Base Git contrôlée :** `5f36e1d6d8adef9887fffd0b058358c75eb82c9a` sur master local et distant ; SilentTask et LocalAuto SUCCESS sur cette base. Le mesh et les trois textures ARM015 ont été modifiés localement par le propriétaire ; les quatre ressources diffèrent des objets LFS du commit. La carte L_Dungeon et trois suppressions de pièges sont hors lot. Les cinq fichiers locaux existants modifiés ont été comparés par SHA-256 avant/après la lecture native et l'Automation : identiques ; les trois suppressions sont conservées. Aucun code, mécanique, matériau, catalogue ou package n'a été écrit par l'audit.

### Mesures natives comparées (UE 5.5.4, LOD0, pose du mesh)

| Mesure | ARM014 de référence | ARM015 local réimporté |
|---|---:|---:|
| Dimensions X × Y × Z (cm) | 22,62 × 7,36 × 90,00 | 25,00 × 3,28 × 128,00 |
| Z min / max (cm) | 0 / 90 | 0 / 128 |
| Triangles LOD0 | 30 493 | 5 840 |
| Sommets rendus LOD0 | 20 289 | 3 733 |
| LOD / UV | 1 / 1 | 1 / 1 |
| Poids natif déclaré (kg) | 1,4 | 1,7 |
| Slot / MI | Material_001 / MI_StraightSword | Material_001 / MI_LongSword |
| Parent MI | M_GrimrockSurface_Master | M_GrimrockSurface_Master |
| Collision simple convexe / autres primitives | 4 / 0 | 1 / 0 |
| CollisionTraceFlag | UseDefault | UseDefault |
| Nanite | désactivé | désactivé |

La pointe réelle ARM015 (sommet de Z minimal) est à (-0,000011 ; ~0 ; 0) cm, centre de la base. AABB locale X [-12,50 ; 12,50], Y [-1,64 ; 1,64], Z [0 ; 128]. Lame et garde dans XZ, épaisseur Y, pommeau vers +Z : convention ARMEMENT-MESH01 vérifiée. L'épée est 42,2 % plus longue qu'ARM014 et son LOD0 comporte 80,8 % de triangles en moins. Attention : les 3,28 cm sont l'épaisseur maximale de l'arme entière, non celle de la lame. À Z=45 cm, lame X=4,31 et Y=0,50 cm.

![Projection orthographique à échelle identique des triangles natifs](ARM01501_Orthographic.png)

La comparaison à échelle commune montre une lame nettement plus longue et fine ; la garde se trouve vers Z=91–96 cm, le pommeau vers 122–128 cm, et la zone de prise entre garde et pommeau s'étend approximativement sur 26 cm. La silhouette est distincte mais conserve une poignée longue, susceptible d'évoquer un maniement à deux mains. **Décision artistique à prendre par le propriétaire** : conserver cette silhouette ou raccourcir la prise (proposition, non norme : environ 15–17 cm de prise, conserver la lame et la garde). Ne pas modifier l'arme ni les statistiques sans cette décision.

### UV, normales, liaison PBR et sockets

Copie transitoire de la géométrie source dans Geometry Script, sans sauvegarde du package : 5 840/5 840 triangles ARM015 ont trois UV0 valides, zéro triangle géométrique ou UV dégénéré selon le seuil de l'audit, aucun hors [0,1] (marge approximative 0,00586–0,99414). Pas de mesure des recouvrements UV ni de validation visuelle des coutures/densités : réservées à la recette et ARM015.02. Les normales importées sont conservées, tangentes recalculées MikkTSpace, échelle de build 1/1/1. L'absence de triangles dégénérés ne démontre pas la qualité perceptuelle des normales.

| Texture effective MI_LongSword | Taille UE | sRGB | Compression |
|---|---|---|---|
| BaseColorTexture → T_LongSword_01_BC | 4096 × 4096 | oui | Default |
| NormalTexture → T_LongSword_01_N | 4096 × 4096 | non | Normalmap |
| ORMTexture → T_LongSword_01_ORM | 2048 × 2048 | non | Masks |

Les trois textures locales sont effectivement référencées par le slot unique. L'ORM n'a pas la même résolution que BC/N ; ce n'est pas un défaut automatique. Les canaux AO/Roughness/Metallic, les reflets, normales, coutures et qualité sous plusieurs éclairages restent à examiner lors d'ARM015.02. Path de source import renseigné dans le mesh, mais l'audit ne garantit pas la présence du FBX à cet emplacement ni les droits/source de création.

ARM014 : FX_BladeTip (0,0,0), Motion_Grip (0,0,77), rotations identité et échelles 1. ARM015 : **aucun socket natif**. Aucune nécessité démontrée d'ajouter FX_BladeTip pour le jeu (pas de sillage), ni d'inventer un socket. Si une simulation de mouvement exige Motion_Grip, vérifier son pivot réel après décision sur la poignée ; ne pas reprendre Z=77 d'ARM014.

DA_ItemSystem référence le catalogue canonique. VIS_LongSword_01 : WorldMesh ARM015, EquippedMesh non renseigné (le résolveur revient au WorldMesh), WorldTransform identité et aucun ornement ; aucune progression localisée raccordée (matériau nul, bornes neutres). Le manifeste historique mentionne MeleeOneHand/MainHand ; la lecture native de DA_WeaponCatalogue donne Kind=Weapon, HandPolicy=EitherHand, bHandAndKindProven=true pour les deux armes. Cela signifie une arme utilisable dans l'une ou l'autre main, **pas** une arme à deux mains ; aucune règle modifiée.

### Anomalie initiale — enveloppe de collision (corrigée dans la révision ci-dessous)

La collision simple convexe a été lue nativement via Geometry Script. Sa boîte locale est X [-12,786 ; 12,757], Y [-2,167 ; 2,106], Z [-0,10 ; 120,10] cm, contre Z [0 ; 128] du mesh. Elle ne couvre donc pas le pommeau et reste excessivement large sur la lame et la poignée.

| Section à Z (cm) | Largeur X du mesh (cm) | Largeur X de la collision (cm) |
|---:|---:|---:|
| 30 | 3,83 | 25,54 |
| 45 | 4,31 | 25,54 |
| 60 | 4,56 | 25,54 |
| 107 | 3,63 | 25,54 |
| 126 | 5,69 | absente |

![Projection orthographique de la collision simple native et du mesh](ARM01501_Collision.png)

Conclusion : enveloppe non représentative du mesh réimporté, susceptible de produire un contact invisible, un décalage au sol ou du clipping. Corriger la collision **après** la décision sur les proportions, via l'éditeur Static Mesh (collision simple adaptée aux différents volumes lame/garde/poignée/pommeau, sans ComplexAsSimple pour un objet physique). Ne pas modifier les règles de combat ni de physique métier ; vérifier la forme et les contacts effectifs ensuite. La cause historique de cette enveloppe n'est pas affirmée. Aucun changement de collision réalisé.

### Contrôles locaux et recette finale

`ValidateUE.ps1 -EngineRoot D:\UE_5.5 -UseRHI` : Development Editor OK ; filtre `Grimrock.Items.Inspection+Grimrock.Editor.Items.Inspection+Grimrock.Editor.Items.ArmamentPreview+Grimrock.UI.Items.Inspection+Grimrock.RPG.ARMEMENT01.10.3.ProductionBindings+Game.UI.Items.Inspection.WorkshopGPU+Game.UI.Items.Inspection.PIEEvidence` : 38 réussis, 1 réussi avec avertissements, 0 échec, 0 non exécuté, code 0. Rapport TD04-20261231-100901 ; isolation des sauvegardes confirmée. WorkshopGPU exerce ARM015 N1 sur le mesh canonique avec lecture de pixels visibles ; PIEEvidence inclut ARM015 depuis l'inventaire et vérifie Examiner. Les tests de parité du donjon sont principalement ARM014 ; ils ne prouvent pas la pose ni la collision d'ARM015. Le rendu perceptuel et la réception manuelle des contextes ne sont pas déclarés validés.

**Proposition préparatoire de recette — remplacée par les huit critères de la clôture du 01.01.2027 :**

- [ ] Comparer ARM014 et ARM015 en Examen / Studio, vue XZ et YZ à même échelle : silhouette distincte, proportions d'une arme à une main, acceptation visuelle de la prise de 16 cm.
- [ ] Vérifier pointe/origine, lame, garde, poignée, pommeau sur les deux faces et à 360°, sans inversion des axes, défaut de normale, jonction ou étirement UV visible.
- [ ] Vérifier le slot et les trois textures N1, sans défaut majeur ; contrôle PBR détaillé reporté à ARM015.02.
- [ ] Afficher la collision simple dans Static Mesh Editor : lame, garde et poignée/pommeau correctement couverts ; pas de volume invisible excessif ; si nécessaire, vérifier la prise de simulation plutôt que créer un socket inutilisé.
- [ ] Atelier Sol/Décor et éditeur du donjon (placement N1, rotation, sélection, déplacement puis retrait sans sauvegarder de modification non voulue) : taille et pose cohérentes.
- [ ] En PIE : Examiner depuis inventaire, déposer et ramasser, vérifier le contact au sol, absence de flottement/clipping, équipement dans une main ; aucune modification mécanique.
- [ ] Confirmer explicitement que le mesh géométrique peut être conservé.

À ce stade historique, les domaines du registre étaient Pending, dans l'attente de la réception du propriétaire. Voir la clôture ci-dessous pour les décisions prises le 01.01.2027.

Preuves natives locales : `Saved/DevTemp/ARM01501_Audit_20261231_100430/` (relevé, UV, sections de collision, deux projections). Les deux planches jointes sont des projections des coordonnées de triangles extraites d'Unreal, sans matériau ni simulation de lumière.
## 31.12.2026 — ARM015.01 : révision de la prise et de la collision

Le propriétaire a explicitement approuvé le raccourcissement de la poignée afin de renforcer l'identité d'une épée longue à une main. Cible artistique retenue pour cette révision : 16,00 cm de prise entre garde et pommeau, sans raccourcir ni redessiner la lame, la garde ou le pommeau. Cette cible est propre à ARM015 et n'est pas une norme générale.

| Mesure native | ARM014 de référence | ARM015 avant révision | ARM015 révisée |
|---|---:|---:|---:|
| Longueur Z (cm) | 90,00 | 128,00 | 118,09 |
| Largeur X (cm) | 22,62 | 25,00 | 25,00 |
| Épaisseur Y (cm) | 7,36 | 3,28 | 3,28 |
| Prise ARM015 (cm) | — | 25,91 | 16,00 |
| Triangles LOD0 | 30 493 | 5 840 | 5 840 |
| Sommets rendus LOD0 | 20 289 | 3 733 | 3 777 |
| Canal UV | 1 | 1 | 1 |
| Convexes de collision simple | 4 | 1 | 4 |
| Poids déclaré (kg) | 1,4 | 1,7 | 1,7 |

ARM015 reste 31,2 % plus longue qu'ARM014. La prise a été réduite de 9,91 cm (38,2 %) ; la pointe, la largeur et l'épaisseur sont conservées, le pommeau déplacé vers la garde sans déformation propre. Aucune mise à l'échelle globale. Le FBX original du propriétaire est conservé sans écrasement.

![Révision géométrique native avant/après et quatre convexes, à échelle commune](ARM01501_GripRevision.png)

### Fabrication et vérification native

- Source locale initiale : `Meshes/Swords/Meshy_AI_SM_Longsword_AI_Ready_20261212_texture_fbx/SM_Weapon_LongSword_01.fbx` ; variante dans le sous-répertoire `ARM01501_Poignee16cm/` (sources locales hors Git conformément à l'exclusion Meshes).
- Blender : compression axiale uniquement dans la prise entre Z=95,30 et 121,21 cm ; déplacement rigide des parties au-dessus de cette zone de -9,91 cm. Les 749 sommets de la lame/garde sous la zone sont inchangés ; 1 993 sommets supérieurs sont translatés. Les normales des faces comprimées sont adaptées avec l'inverse transposée ; tangentes MikkTSpace recalculées par UE. 2 942 sommets source, 5 840 triangles et 17 520 coordonnées de boucle UV d'origine conservés.
- Import dans le package canonique existant : même chemin, slot Material_001, MI_LongSword et références de production. La comparaison indépendante des 5 840 triangles importés à la géométrie attendue donne une erreur maximale de position de 0,00001986 cm et une erreur UV maximale de 0,0. La relecture du package confirme 5 840 UV-triangles valides et zéro UV dégénéré. Le nombre de sommets rendus varie du fait du découpage des attributs de rendu ; la topologie en triangles reste constante.
- X largeur, Y épaisseur, Z longueur ; origine à la pointe, garde et lame dans XZ, échelle de build 1/1/1. Aucun socket ajouté (aucun besoin fonctionnel démontré à ce stade). Aucun changement de catalogue, transform monde/équipé, poids, règles ni code de combat.
- Collision : quatre volumes convexes simples UCX de lame, garde, poignée et pommeau, avec léger chevauchement aux jonctions ; 160 triangles de collision. Emprise Z=0 à 118,09 cm, largeur maximale 25 cm, CollisionTraceFlag=UseDefault conservé. À Z=45 cm, la largeur de collision est passée de 25,54 à 3,82 cm (lame visible : 4,31 cm), épaisseur 0,45 cm (visible : 0,50 cm). L'enveloppe est une approximation, légèrement en retrait sur certaines portions de la lame et du pommeau (à Z=116 cm : 5,28 contre 5,75 cm) et légèrement débordante sur la prise/garde ; vérifier le contact physique en PIE.
- Le premier réimport a conservé l'ancien convex : résultat non sauvegardé. Au second, transfert des quatre convexes de l'import candidat dans le BodySetup du mesh canonique ; le script a validé puis enregistré le package. Le processus de réimport a émis un ensure UE `!ChaosConvex` (BodySetup.cpp, ligne 1761) et est sorti avec code 1, malgré la sauvegarde. Une nouvelle instance indépendante UE 5.5.4 a relu le package sauvegardé, avec code 0 et contrôles de géométrie, UV, matériau et collision conformes aux valeurs ci-dessus. L'ensure n'est pas considéré comme une validation réussie de l'importeur ; la recette de contact demeure requise.

### Validation et protection des modifications locales

`ValidateUE.ps1` sous UE 5.5.4, Development Editor, -UseRHI ; mêmes filtres ciblés que le relevé initial. Rapport `Saved/Automation/TD04/TD04-20261231-130459` : **38 réussis, 1 réussi avec avertissements, 0 échec, 0 non exécuté, code 0**, isolation des sauvegardes confirmée. PIEEvidence rapporte les refus attendus des cas négatifs Examiner (classe/caméra ou mesh manquant). WorkshopGPU et PIEEvidence réussissent ; cette couverture ne remplace pas le contrôle artistique de la nouvelle silhouette ni la manipulation physique d'ARM015.

Les trois textures du propriétaire et L_Dungeon sont byte à byte identiques à leur état avant audit ; les trois suppressions d'assets de pièges restent intactes. Aucune modification de code C++, de mécanique ou de matériau. Copie exacte du mesh avant révision : `Saved/DevTemp/ARM01501_GripRevision/PreRevision_SM_Weapon_LongSword_01.uasset` (SHA-256 48EB8D31FC44D46D3BE21F37F3B4E50E294C786FF6B85271F1E8AE1153CE8BA9). Les preuves détaillées et scripts locaux restent dans ce même répertoire (reimport_report.json, reload_report.json, Reimport2.log, BlenderRevision.log).

**État au 31.12.2026 :** révision géométrique appliquée et prête à la recette finale ; voir la réception du 01.01.2027 ci-dessous.

## 01.01.2027 — ARM015.01 : clôture de la recette géométrique

Le propriétaire confirme explicitement « Recette ARM015.01 validée : 8/8. Procéder à la clôture documentaire, au commit et au push sur master. » Cette confirmation porte sur les huit critères présentés après la révision du 31.12.2026 :

- [x] Comparer ARM014 et ARM015 dans l'atelier à la même échelle.
- [x] Valider les nouvelles proportions de la poignée, de la garde et de la lame.
- [x] Examiner les deux faces et la rotation à 360°.
- [x] Vérifier l'aspect des textures N1 sur la poignée raccourcie.
- [x] Vérifier les présentations Sol et Décor dans l'atelier.
- [x] Vérifier le placement et l'orientation dans l'éditeur du donjon.
- [x] En PIE, examiner, déposer et ramasser l'épée sans défaut de collision visible.
- [x] Confirmer que le Static Mesh peut être définitivement conservé.

**Décision ARM015.01 : acceptée.** Le mesh canonique `SM_Weapon_LongSword_01` (25,00 × 3,28 × 118,09 cm, prise 16 cm) est la base définitive de géométrie pour ARM015.02. La collision simple à quatre convexes a passé la recette de manipulation du propriétaire. L'ensure historique de l'importateur reste documenté ; il n'a pas été rencontré lors de la relecture indépendante validée. Les tests locaux avec RHI (38 réussis, 1 réussi avec avertissements, 0 échec) s'appliquent aux quatre assets dont les SHA-256 ont été revérifiés sans différence à la clôture. L'approbation est celle de la recette proposée, et non une mesure manuelle séparée de chaque manipulation.

Le registre passe Geometry et Placement à Validated pour la géométrie et les poses au sol/décor acceptées. Contexts, Workshop et PIE restent Pending pour leurs recettes intégrales ultérieures (dont Main et progression N1–N5) ; les vérifications N1 effectuées sont acquises dans le périmètre ARM015.01. PBR, Audio, Niagara, Motion, Documentation globale, N1 à N5 et décision artistique globale restent Pending. ARM015.04 conservera les placements acceptés et traitera les contrôles complémentaires, notamment l'icône et le mesh équipé.

Publication atomique autorisée sur master : les quatre assets ARM015, la fiche, le registre, les trois projections comparatives et la référence dans le contrat MESH01. La carte L_Dungeon et les trois suppressions de pièges restent strictement hors lot. Aucune mécanique, statistique, identité, pose de catalogue ni ressource partagée modifiée. La validation Windows du SHA publié reste régie par VALIDATION-AUTO01 (SilentTask et LocalAuto).

Prochain jalon : **ARM015.02 — Validation PBR**, en conservant la géométrie acceptée. Examiner les canaux BC/N/ORM, les coutures et reflets sur la lame, la garde, la prise et le pommeau sous les éclairages de référence ; ne pas anticiper les matériaux de progression N1–N5.
