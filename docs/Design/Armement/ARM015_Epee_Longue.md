# ARM015 — Épée longue

**ARM015.08 — Acceptation artistique globale définitive le 01.01.2027.** Sept recettes propriétaire 8/8, soit 56/56 critères cumulés. Voir la clôture en fin de fiche pour les preuves et le contrôle distinct des justificatifs de licence avant une éventuelle diffusion commerciale.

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
| Acceptation artistique | Acquise | Acquise (ARM015.08, 01.01.2027) |

Source : manifeste de production et matrice FX01. Le test `Grimrock.RPG.ARMEMENT01.10.3.ProductionBindings` exerce les identités, la liaison MainHand, l'icône et le mesh. La clé MigrationPresentationId n'est pas une autorité runtime : vérifier l'action/présentation réellement résolue dans l'atelier. Les deux anciens chemins de définition sous Core/DataAssets/Weapons du manifeste ne figurent plus dans l'arbre ; les packages canoniques existent sous Core/DataAssets/Items/Definitions. Écart documentaire consigné, sans changement de manifeste ni restauration de package historique. Poids déclaré : 1,7 kg (relevé natif). Le nom FR « Épée longue » est confirmé ; le nom EN, les descriptions FR/EN et les Tags restent des données de la définition canonique, sans nouvelle décision artistique ni écriture dans ce lot. ClassId indique une orientation, pas une nouvelle restriction.

**Intention artistique acceptée** : lame plus longue et silhouette distincte de l'épée droite, acier travaillé, sensation de poids plus marquée, univers médiéval fantastique sobre. Conserver les formes et motifs réellement présents. Ne pas changer le maniement à une main, les statistiques ni imposer une longueur chiffrée arbitraire.

## 02 — Géométrie, fabrication et import (ARM015.01)

| Paramètre | ARM014 historique | ARM015 révisé au 31.12.2026 (voir relevés en fin de fiche) |
|---|---|---|
| StaticMesh | SM_Weapon_StraightSword_01 | SM_Weapon_LongSword_01 présent |
| Dimensions AABB | env. 22 × 7 × 90 cm | 25,00 × 3,28 × 118,09 cm, pose native |
| LOD0 | 30 493 triangles / 20 289 sommets | 5 840 triangles / 3 777 sommets |
| UV / slots | UV0, Material_001 | UV0, Material_001 |
| Origine | pointe Z=0, pommeau Z=90 cm | pointe à (0,0,0) à la précision utile, pommeau Z=118,09 cm |
| Sockets | Motion_Grip (0,0,77) cm ; FX_BladeTip à l'origine | aucun ; aucun besoin fonctionnel démontré dans les recettes de présentation |
| WorldMesh / EquippedMesh / transform | même mesh, transform local identité documenté | WorldMesh natif, EquippedMesh nul (repli WorldMesh), transform identité |
| Matériau | MI_StraightSword | MI_LongSword ; M_GrimrockSurface_Master, Material_001 |
| Source Blender/FBX et droits | voir fiche ARM014 | Sources locales Meshy (12.12.2026), adaptation Blender ARM01501_Poignee16cm et textures conservées ; justificatifs de licence à contrôler avant diffusion commerciale (ARM015.08) |

Contrôler les deux faces, silhouette, normales, échelle dans une cellule de 200 cm, contact et clipping en Sol/Décor. L'AABB affichée est celle du composant ; une pose tournée peut fausser la longueur intrinsèque. Noter les axes et la pose. Ne pas refabriquer le mesh si ces contrôles sont satisfaisants.

## 03 — Matériaux et textures PBR (ARM015.02)

Packages confirmés dans l'arbre, préfixe UE /Game/GrimrockPrototype/ :

- Meshes/Weapons/SM_Weapon_LongSword_01
- UI/Icons/Weapons/T_Weapon_LongSword_01
- Art/Materials/Instances/Weapons/MI_LongSword
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_BC
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_N
- Art/Textures/Final/Weapons/LongSword/T_LongSword_01_ORM

Liaisons effectives, parent/slot, sRGB BC oui / N et ORM non, compression, résolution et aspect PBR de la lame, garde, poignée et pommeau validés (recette 8/8, 01.01.2027). Conserver la base PBR N1 : MI_LongSword et les trois textures actuelles, y compris AO neutre et BC/N 4K, ORM 2K. ARM015.03 raccorde VIS_LongSword_01 à MI_LongSword_Progression et aux deux masques spécifiques LongSword (le masque de gravure est neutre). MI_LongSword, le master partagé et les trois textures N1 restent inchangés. Voir la recette ARM015.03 acceptée 8/8 en fin de fiche.

## 04 — Progression esthétique N1–N5 (ARM015.03)
**Progression physique validée 8/8 le 01.01.2027 : voir ARM015.03 en fin de fiche.** Les valeurs ARM014 ci-dessous constituent la référence historique, pas les valeurs ARM015.


Réutiliser LEVEL05.4, cinq finitions et MID indépendantes. Référence ARM014, calculée par interpolation des endpoints documentés (ce ne sont pas des valeurs ARM015) :

| N | Delta rugosité lame | Gravures × | Dorure |
|---|---:|---:|---:|
| 1 | 0 | 1 | 0 |
| 2 | -0,075 | 1,1875 | 0,25 |
| 3 | -0,150 | 1,375 | 0,50 |
| 4 | -0,225 | 1,5625 | 0,75 |
| 5 | -0,300 | 1,75 | 1 |

Réglage ARM015 accepté : bornes N5 delta rugosité lame −0,22 ; garde, cuir et pommeau 1,00 ; gravure ×1 et dorure 0 (neutres). Les quatre transitions, trois éclairages et le retour N1 ont été acceptés. Les Finishes communes restent inchangées ; aucun nouveau mesh ni halo de prestige. UI07 transfère les endpoints uniquement en N5 pour les profils compatibles.

## 05 — Représentation, placement et manipulation (ARM015.04)

Recettes ARM015.04 et ARM015.07 acceptées. Examen, Sol, Décor et Vol générique contrôlés N1–N5 ; Main persistante non applicable. Pivot, axes, pose, collision, taille dans une cellule, icône à 48 × 48, équipement, déséquipement, dépôt et récupération N1/N5 sont acceptés. Conserver les placements et l'identité de l'objet ; pas de projectile spécifique inventé ni d'épée flottante. Réutiliser SPATIAL-REF01 ; aucune modification de L_Dungeon.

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

**Recette auditive validée 8/8 le 01.01.2027 :** conserver les 28 références distinctes et les valeurs natives acceptées ; voir le relevé et la clôture en fin de fiche.

FX01 documente les deux épées pilotes : Standard au départ, Fast au raté, quatre variantes chair, contacts métal/bois et quatre Critical Flesh. Vérifier les liaisons actuelles de PRES_ARM015, le fallback ImpactHitAudio, les variantes, volume et pitch. Réutiliser les ressources ElevenLabs déjà documentées et acceptées pour ARM014 si leur écoute convient ; ne pas générer de nouveaux sons sans besoin avéré. Intention : souffle légèrement plus ample, contact crédible, pas de matière inventée pour un contact inconnu. Respecter le routage critique chair et les résultats réels. Contrôler la séquence et les utilisateurs du profil avant changement, ne pas modifier les ressources partagées. Voir le manifeste SFX01 pour les sources et droits.

## 08 — VFX (ARM015.06)

**Recette visuelle validée 8/8 le 01.01.2027.** La direction ARM014.08.2 prévaut sur la matrice FX01 historique : aucun sillage ni épée flottante, impact discret et unique sur toucher, aucun burst sur raté. ARM015 reprend le système partagé NS_Impact_Generic_01 sans le modifier. ImpactHitVFX.ReferenceFrame=Contact, LocationOffset=(5,0,0) cm selon la normale sortante, rotation identité, échelle (1,1,1), non attaché, socket vide. AttackVFX et ImpactMissVFX restent vides. Les valeurs natives, la preuve sur rat/gobelin dans les quatre orientations et la recette acceptée sont détaillées en fin de fiche. Aucune évolution de l'aura de prestige.

## 09 — Mouvement et cadence (ARM015.06/07)

**Mouvement et cadence validés 8/8 dans ARM015.06 le 01.01.2027.** MotionStyle=None, bAnimateHeldItem=false, MotionDurationSeconds=0,18, ImpactDelaySeconds=0,16, RecoveryDelaySeconds=0,18, offsets de mouvement nuls, FeedbackDurationSeconds=1,25. La présentation ne fait pas apparaître d'épée flottante, la torche secondaire reste stable. La séquence authorée se termine à 0,34 s ; une frappe simple réelle émet l'impact à la résolution. Ne modifier ni les délais ni les mécaniques. ARM015.07 a confirmé 8/8 la cohérence intégrée des acquisitions dans l'atelier et en PIE.

## 10 — Examen 3D et atelier

ARM015 N1, Examen, Studio, Recentrer, cotation active, Identité/propriétés/matériaux : relever AABB/axe, poids, mesh, transform, slots, source/parent et état de progression. Examiner les deux faces. ARM014 N1 séparément dans le même contexte ; A/B compare deux niveaux d'un même objet, pas deux armes différentes. Observer ARM015 N1/N5 sans modifier les propositions. Les rapports exportés dans Saved/DevTemp/Inspection documentent les sources et le canal sélectionné, mais pas l'AABB ; joindre les mesures ou une capture séparée. Aucun asset à sauvegarder pour ce relevé. Ouvrir les propriétés natives seulement si nécessaire.

## 11 — Autorités d'édition

DA_ItemSystem et ses quatre catalogues restent l'autorité de résolution. Définition actuelle : /Game/GrimrockPrototype/Core/DataAssets/Items/Definitions/DA_Weapon_LongSword_01.DA_Weapon_LongSword_01. DA_WeaponCatalogue : mécanique ; DA_WeaponVisualCatalogue : visuels/finition ; DA_ActionCatalogue : actions et bindings ; DA_ActionPresentationCatalogue : médias et timing. Les deux derniers profils à vérifier par identité résolue, jamais par index figé. Les meshes, MI, textures, NS et sons sont les ressources natives. WeaponArtisticProgress.csv porte uniquement les décisions humaines.

## 12 — Recette et approbation

| Étape | État |
|---|---|
| ARM015.01 — fiche et relevé GitHub | Réalisé |
| ARM015.01 — mesures et silhouette native | Validé 8/8 le 01.01.2027 ; prise de 16 cm, collision corrigée, mesh accepté |
| ARM015.02 — PBR | Validé 8/8 le 01.01.2027 ; MI_LongSword et les trois textures N1 conservés |
| ARM015.03 — cinq niveaux | Validé 8/8 le 01.01.2027 ; progression intégrale lame, garde, poignée et pommeau |
| ARM015.04 — placement | Validée 8/8 le 01.01.2027 |
| ARM015.05 — SFX | Validée 8/8 le 01.01.2027 |
| ARM015.06 — VFX/mouvement | Validée 8/8 le 01.01.2027 |
| ARM015.07 — atelier/PIE | Validée 8/8 le 01.01.2027 |
| ARM015.08 — clôture | Acceptation artistique globale définitive le 01.01.2027 ; contrôle de licence distinct avant diffusion commerciale |

ARM015.01 (géométrie), ARM015.02 (PBR), ARM015.03 (progression physique N1–N5), ARM015.04 (contextes), ARM015.05 (SFX), ARM015.06 (Niagara et mouvement) et ARM015.07 (recette intégrée atelier/PIE) sont acceptés, chacun 8/8, voir clôtures datées. La documentation du cycle artistique et la décision globale ARM015.08 sont clôturées ; le contrôle des justificatifs de licence avant une éventuelle diffusion commerciale ne constitue pas une réouverture artistique.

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

## 01.01.2027 — ARM015.02 : validation PBR de la base N1 (recette validée 8/8)

Base Git contrôlée : `5b6746d31d5445202bc7854ac7d900967f19fbf5` sur master local et distant, deux statuts Windows SUCCESS (Development Editor, Shipping, Grimrock : 2 067 réussis, 49 réussis avec avertissements, zéro échec). Aucun changement natif depuis la réception de la géométrie : le Static Mesh, la prise de 16 cm, les 5 840 triangles, les quatre convexes et les trois textures du propriétaire sont conservés. Le SHA-256 de chacun des quatre assets ainsi que celui de L_Dungeon ont été revérifiés à la fin de l'audit. Les trois suppressions de pièges restent hors lot. Ni code, ni règle, ni ressource native durable modifiés.

### Matériau et réglages natifs effectifs

Le slot `Material_001` du mesh canonique résout `MI_LongSword`, parent `M_GrimrockSurface_Master`, comme ARM014 N1. Render Surface / Opaque / Default Lit, normal tangent-space, pas de double face ni de Material Attributes. Le graphe lu nativement confirme le raccordement BaseColorTexture, NormalTexture et ORMTexture ; les noms des sorties du sample ORM en amont des entrées du master sont **R vers Ambient Occlusion (Lerp), G vers Roughness (Multiply), B vers Metallic (Reroute/Multiply)**. Les switches et les valeurs effectives de l'instance sont :

| Paramètre | ARM015 N1 | Conséquence |
|---|---:|---|
| UseORMTexture | true | Les trois canaux packés sont lus |
| UseNormalTexture | true | La normal map est active |
| UV_Tiling_U/V | 1 / 1 | Aucun tiling ajouté |
| UV_Offset_U/V | 0 / 0 | Aucun décalage |
| BaseColorStrength / BaseColorTint | 1 / blanc | Couleurs d'origine |
| DesaturationAmount | 0 | Pas de désaturation globale |
| NormalStrength / AO_Strength | 1 / 1 | Aucune atténuation |
| RoughnessMultiplier / MetallicMultiplier | 1 / 1 | Valeurs ORM conservées |
| UseRoughnessOverride / UseMetallicOverride | false / false | Overrides 0,8 et 1 non actifs |
| UseEmissive | false | Aucun emissif ; intensités à 0 |

Les mêmes paramètres sont retrouvés dans l'instance N1 ARM014. Aucune correction partagée et aucune activation de progression, aura, pierre ou enchantement. Les masques ARM014 n'ont pas été réutilisés.

| Texture réellement liée | Taille | Format source exporté | sRGB | Compression UE / Groupe |
|---|---:|---|---|---|
| T_LongSword_01_BC | 4096 × 4096 | RGB 8 bits/canal | oui | Default / World |
| T_LongSword_01_N | 4096 × 4096 | RGB 8 bits/canal | non | Normalmap / WorldNormalMap |
| T_LongSword_01_ORM | 2048 × 2048 | RGB 8 bits/canal | non | Masks / World |

Toutes les textures : mips FromTextureGroup, LODBias=0, MaxTextureSize=0 (aucune limite spécifique), NeverStream=false, VirtualTextureStreaming=false. Pour N, FlipGreenChannel=false. L'orientation DirectX de la source ne se déduit pas de ce seul réglage ; la carte exportée présente des normales orientées autour de R≈127/G≈127/B≈254, et aucun relief grossièrement inversé n'est observé dans les captures. À confirmer visuellement par rotation. Les données sont les exports natifs du niveau source, non la lecture des blocs BC compressés ou des mips GPU. ARM014 utilise trois textures 2048 ; la résolution 4K des BC/N d'ARM015 est un choix de conservation pour Examiner (quatre fois plus de texels par texture 4K que 2K), pas une exigence générale. Pas de mesure VRAM ni de décision de réduction.

### Contrôle des canaux et cohérence des surfaces

Export natif des trois Texture2D en TGA RGB 24 bits, puis échantillonnage déterministe de 250 000 points tirés proportionnellement à l'aire des triangles du LOD0 natif (UV0, texel le plus proche, sans mip). Le packing ORM du package est identique au PNG local pour les points échantillonnés : erreur absolue moyenne de 0,0 sur chacun des trois canaux. Le G est identique à la source roughness (corrélation 1,0, erreur moyenne 0) et le B à la source metallic (idem). Cela démontre l'ordre des canaux et l'absence de permutation G/B.

Le canal R est entièrement blanc (255, sur les 4 194 304 texels de l'export) : AO neutre, pas d'occlusion peinte. Ce n'est ni un canal manquant ni une anomalie d'import. Le modèle N1 n'a pas d'AO de texture détaillée ; ne pas confondre occlusion du matériau et ombres/éclairage Unreal. L'effet d'une AO nouvelle et son autorisation seraient des décisions distinctes.

Les zones sont approximées par bandes Z de la géométrie acceptée : lame sous 91,6 cm, garde 91,6–95,3, prise 95,3–111,3, pommeau au-dessus. Ces limites ne segmentent pas parfaitement les raccords décoratifs. Les valeurs sont normalisées de 0 à 1 à partir des bytes de source :

| Zone | Points | Roughness médiane | Métal moyen | Lecture |
|---|---:|---:|---:|---|
| Lame | 130 843 | 0,451 | 0,835 | Acier modérément rugueux et majoritairement métallique |
| Garde | 58 466 | 0,420 | 0,782 | Métal légèrement plus lisse |
| Poignée | 29 479 | 0,561 | 0,008 | Cuir plus rugueux, pratiquement non métallique |
| Pommeau | 31 212 | 0,431 | 0,727 | Métal nuancé/patiné |

AO = 1 partout. Rugosité source complète comprise entre 83/255 et 159/255 ; metallic entre 0 et 240/255. La métallisation intermédiaire des surfaces métalliques est une caractéristique des textures actuelles, pas une mesure physique de leur alliage. Ne pas binariser le B, polir uniformément le G ni inventer un nouveau baked AO pour ce jalon : la distinction acier/laiton/cuir est perceptible et la progression sélective est réservée à ARM015.03. Les accents d'aspect laiton sont une lecture visuelle, non une identification de la composition du métal.

### Preuves GPU N1 et avis artistique

Treize captures du vrai viewport Slate de l'atelier avec le lecteur canonique et le matériau N1 identique à celui du mesh (assertion d'identité de l'objet UE). RHI réel, distance commune de 75 cm et rotations opposées ±90° pour les vues d'ensemble ; détails Studio à cadrages rapprochés. Les trois presets Studio, Torche et Donjon sont ceux de l'atelier, sans modification. Planches recadrées/réduites, pas de correction de l'exposition ni de la couleur.

![Comparaison PBR N1 ARM014 et ARM015 dans les trois éclairages](ARM01502_PBR_LightPresets.png)

![Détails de la garde, poignée, pommeau et lame sur les deux faces](ARM01502_PBR_Details.png)

- Studio : acier gris texturé avec rayures et patine, reflets directionnels, gorge longitudinale lisible ; garde et bagues aux accents chauds, cuir à grain et spires lisibles malgré la prise raccourcie ; pommeau distinct. Les deux faces et jonctions observées ne montrent pas de couture/étirement grossier. Sur le revers, des reflets brillants localisés existent ; pas de polissage uniforme de la lame.
- Torche : revers éclairé chaud, face opposée très sombre ; le matériau ne devient pas émissif. Donjon : métal lisible côté éclairé, très discret côté ombre, comportement également visible sur ARM014 face. Ne pas compenser cet éclairage directionnel en modifiant la BC ou le master commun. La lisibilité en rotation et dans Examiner reste à confirmer par le propriétaire.
- Les captures sont des vues fixes de l'atelier (pas une rotation continue ni des captures PIE dédiées aux détails) ; la réception manuelle complète reste requise.

**Avis retenu à la clôture : conserver MI_LongSword et les trois textures actuelles comme base N1, sans modification native.** Le niveau brut est artistiquement crédible et laisse de la marge à la progression. Conserver AO neutre et les deux 4K à ce stade.

### Validation technique et limites de la recette

- Relevé natif des paramètres, géométrie/UV et exports : Read2.log, code 0, 5 840 triangles UV exploitables. Premier essai arrêté faute d'activation de GeometryScripting, relancé sans changement de projet via option de lancement.
- Une lecture supplémentaire des noms de sorties du graphe a provoqué une exception d'accès dans le processus Unreal de lecture (Graph.log, code 3, lecture d'adresse 0xB0 ; entrée non connectée non filtrée). Le script corrigé ignore les entrées nulles ; Graph2.log, code 0, confirme précisément les sorties R/G/B. Aucun package enregistré ; pas un défaut de rendu ou de l'asset.
- Preuve GPU et WorkshopGPU : 2/2 réussis sans avertissement, code 0 (TD04-20270101-084528). Instrumentation transitoire dans le test de preuve existant, conservée en texte local pour la reproductibilité ; le fichier C++ a été restauré byte à byte, SHA-256 C32587C70609B187CE0660613404591B255D03114EB8B683EA24BE16F14B914A. Les binaires de l'éditeur ont ensuite été recompilés depuis le source original.
- Validation habituelle UE 5.5.4 Development Editor + RHI, même filtre de 39 tests que ARM015.01 (Inspection, Editor.Items.Inspection, ArmamentPreview, UI.Items.Inspection, ProductionBindings, WorkshopGPU, PIEEvidence) : 38 réussis, 1 réussi avec avertissements, 0 échec, 0 non exécuté, code 0 (TD04-20270101-084621). Isolation des SaveGames confirmée. PIEEvidence exerce notamment Examiner depuis l'inventaire, et les avertissements des refus intentionnels ; ne constitue pas une inspection visuelle fine des textures en jeu.
- Les preuves et scripts utiles restent dans `Saved/DevTemp/ARM01502_PBRAudit/` (pbr_native.json, native_graph_links.json, texture_sampling.json, native_uv_triangles.json, Workshop, scripts). Les TGA intermédiaires régénérables ont été retirés après l'échantillonnage et la conservation des rapports ; les sources et assets originaux restent intacts.

### Recette propriétaire ARM015.02 — N1

- [x] Lame : acier usé crédible, gorge, grain, rayures et reflets acceptés en Studio.
- [x] Garde, bagues : distinction métal/accents chauds et jonction avec la lame acceptées.
- [x] Poignée : cuir mat et grain/spires lisibles, pas d'étirement gênant après raccourcissement.
- [x] Pommeau : métal et reflets acceptés, sans aspect plastique ni jonction visible gênante.
- [x] Deux faces et rotation 360° en Studio, contrôle du relief (normal map), des coutures et des raccords.
- [x] Torche et Donjon : variations directionnelles et face en ombre acceptables, sans émission artificielle.
- [x] Examiner depuis l'inventaire en PIE à N1 : même aspect de base, sans anomalie PBR visible.
- [x] Accepter la conservation des trois textures et de MI_LongSword, AO neutre et résolutions actuelles comprises, comme base définitive N1 avant progression ARM015.03.

Le propriétaire confirme explicitement le 01.01.2027 : « Recette ARM015.02 validée : 8/8. Procéder à la clôture documentaire, au commit et au push sur master. » Cette décision accepte les huit critères ci-dessus, dont les deux faces/rotation 360°, les trois éclairages et Examiner en PIE. Il ne s'agit pas d'une nouvelle campagne automatisée ou d'un relevé quantitatif individuel de chaque manipulation.

### ARM015.02 — Clôture (01.01.2027)

**Décision : PBR N1 accepté et à conserver intégralement.** Le résultat natif et artistique validé correspond au Static Mesh ARM015 de 118,09 cm (prise 16 cm), au slot Material_001, à MI_LongSword et aux trois textures BC et N 4096², ORM 2048², canal AO neutre (1). Les SHA-256 des quatre assets et de L_Dungeon sont inchangés par rapport à la preuve GPU et à la validation du 31.12.2026/01.01.2027. L'absence de modifications locales ARM015 a été confirmée avant clôture. Le même master partagé reste en service sans nouvelle substitution, émission ou correction d'exposition.

Le registre passe uniquement PBR à Validated ; Geometry et Placement restent Validated. La base physique PBR de N1 est acceptée, mais le champ N1 et les recettes Contexts/Workshop/PIE intégrales restent Pending (progression et autres domaines non encore recettés). N2–N5, Motion, Audio, Niagara, Documentation globale et décision artistique globale ne sont pas anticipés.

Les deux planches, la fiche et le registre constituent le lot documentaire de clôture, sans aucun asset ni code modifié durablement. Les sources d'auteur, rapports, captures natives et scripts de preuve utiles restent locaux. Les quatre modifications utilisateur hors périmètre (L_Dungeon et trois suppressions de pièges) sont préservées. Les avertissements et limites historiques de l'audit sont conservés ; la réception manuelle n'implique pas une mesure VRAM ni une preuve automatique de toutes les manipulations.

**Prochain jalon : ARM015.03 — progression artistique intégrale N1–N5**, après validation Windows du commit de clôture. Conserver N1, puis préparer des masques spécifiques des composants de l'épée longue en respectant ses UV ; examiner le raccordement compatible avec ARM014.09 et LEVEL05.4 sans copier les masques ARM014 ni imposer ses valeurs. Aucun nouveau matériau, masque ou effet n'est créé dans le présent lot.

## ARM015.03 — Progression intégrale N1–N5 (01.01.2027)

Base locale et distante identique avant intervention : `f8d7573e0fb63d0fdb4955429cd4b66bbfbc9b4f`, SilentTask et LocalAuto SUCCESS (Development Editor, Shipping et Grimrock : 2 067 réussis, 49 avec avertissements, aucun échec). Recettes ARM015.01 et ARM015.02 8/8 acquises. Le candidat natif a été présenté au propriétaire, qui l'a accepté 8/8 sans observation le 01.01.2027.

### Réutilisation d'ARM014.09

Le master `M_GrimrockSurface_WeaponProgression_Master` reste strictement inchangé. La MI de progression ARM015 est distincte de MI_LongSword (slot N1). Les six scalaires localisés existants sont compatibles avec le lecteur canonique, l'atelier et les MID indépendants. Seule la lame, la garde, la poignée et le pommeau ont ici une réponse artistique non neutre ; les gravures de lame d'ARM014 ne sont pas présentes sur ARM015. Le nom commun du niveau N3 (« Gravé ») n'implique pas la fabrication d'un nouveau motif sur cette arme. Aucun changement des noms de niveaux communs, finitions partagées, combat, rareté, effet de prestige, pierre, enchantement, impact, audio, géométrie, UV ou collision.

### Masques spécifiques et authoring natif

Création dans `Art/Textures/Final/Weapons/LongSword/` :
- `T_LongSword_01_ProgressionMask`, 2048 × 2048, RGB/8, compression Masks, sRGB non. Rasterisation barycentrique des 5 840 triangles UV0 exportés nativement lors d'ARM015.02. R = lame (plein jusqu'à Z=91,15 cm, transition jusqu'à 91,6 cm), B = cuir (fenêtre Z 95,15–111,45 cm avec transitions 0,4/0,5 cm, pondération inverse de la métallisation ORM entre .10 et .35), G = complément ferrures. Les bagues métalliques sont rattachées à la garde ou au pommeau, non au cuir. L'ORM source employée a déjà été comparée à l'export natif sans différence aux points sondés (ARM015.02).
- 707 966 texels couverts (16,88 % de la carte) ; marge de propagation jusqu'à 12 texels, 277 491 texels ajoutés. 128 recouvrements de centres échantillonnés, variation inter-triangles maximale 0/255. Échantillonnage surfacique indépendant de 180 000 points : erreur absolue moyenne de poids 0,000081 ; en cœur de chaque composant, 100 % des 93 232 points lame, 39 712 garde, 20 093 cuir et 20 655 pommeau ont le canal attendu à ≥ .90. Cette preuve source ne garantit pas le comportement des mips compressés ni des transitions de contours.
- `T_LongSword_01_EngravingMask`, 16 × 16, noir, Masks, sRGB non. Entrée neutre explicite du master partagé, empêchant d'employer par inadvertance le masque ARM014 ; aucune gravure ni dorure ajoutée.

Nouvelle instance `Art/Materials/Instances/Weapons/MI_LongSword_Progression` : même parent que la progression ARM014, mêmes valeurs et liaisons PBR que MI_LongSword, masques spécifiques, `FinishPommelAxis` = (0,0,1), `FinishPommelSplit` = 103 cm (milieu du cuir), `FinishPommelHalfWidth` = 0,25 cm, `FinishFittingsStart` = 91,6 cm. Tous les scalaires de progression sont neutres dans la MI (gravure ×1, autres 0) ; le catalogue porte uniquement les bornes N5. Premier essai d'authoring interrompu (retour faux du setter UV_Tiling_U déjà égal) sans package enregistré ; reprise avec comparaison de toutes les valeurs effectives, code 0. Les quatre packages natifs du candidat (les deux masques, la MI et le catalogue) sont écrits par API Unreal.

### Réglage validé

Bornes N5 choisies comme essai puis acceptées : delta lame −0,22 (N1 roughness médiane ≈ 0,45 ; réduction modérée, sans vitrification uniforme), garde/poignée/pommeau à 1,00. Les deux paramètres de gravure restent neutres. Interpolation commune existante `GridItemLevel::Progress(N)`, sans nouvelle table de cinq matériaux.

| Niveau | Delta rugosité lame | Garde | Cuir | Pommeau | Gravure / dorure |
|---|---:|---:|---:|---:|---|
| N1 Brut | 0 | 0 | 0 | 0 | ×1 / 0 |
| N2 Soigné | −0,055 | 0,25 | 0,25 | 0,25 | ×1 / 0 |
| N3 Gravé | −0,110 | 0,50 | 0,50 | 0,50 | ×1 / 0 |
| N4 Magistral | −0,165 | 0,75 | 0,75 | 0,75 | ×1 / 0 |
| N5 Mythique | −0,220 | 1,00 | 1,00 | 1,00 | ×1 / 0 |

Le profil `VIS_LongSword_01` reçoit uniquement le nouveau matériau, le slot Material_001 et les bornes artistiques décrites. Les 21 autres profils sont inchangés dans la comparaison textuelle native avant/après. Les SHA-256 du Static Mesh de 118,09 cm, de MI_LongSword, des trois textures originales, du master de progression et de L_Dungeon concordent avec la préintervention. Aucune réimportation de mesh ni d'une texture de base.

### Preuve GPU de production locale

46 captures du vrai viewport Slate de l'atelier (1000 × 1002), RHI réel : 30 vues d'ensemble (5 niveaux, 3 éclairages, 2 faces), 5 détails en Studio, 10 essais d'isolation temporaire des quatre paramètres et de leur état neutre sur deux faces, plus retour N1. Comparaison à cadrage fixe ; la preuve N1 est l'identité native du matériau du slot, pas l'identité numérique RGB entre images temporelles.

![Progression intégrale ARM015 N1–N5](ARM01503_Progression.png)

![Monture ARM015 N1–N5 en Studio](ARM01503_Fittings.png)

Les reflets sur la lame deviennent plus directionnels, les contrastes de la garde et du pommeau évoluent, le cuir conserve son grain et devient plus chaud/ciré. Sous la Torche et le Donjon, les transitions sont discrètes ; un acier poli n'est pas nécessairement plus lumineux à un angle fixe. Les mesures des petites régions du revers des captures isolées montrent une variation dominante sur la garde (17,41 niveaux RGB en moyenne), le cuir (6,96), le pommeau (18,96) quand le canal local est activé seul à N5 ; les autres régions présentent néanmoins des écarts d'éclairage temporel. Même les vues neutre/N1 du détail présentent des écarts moyens RGB allant de 0,65 à 1,51 sur les régions sondées. Ces images éclairées ne constituent pas une mesure stricte d'isolation pixel à pixel des masques GPU ; les défauts de bord restent à rechercher sur le vrai mesh lors de la rotation manuelle. Aucun renforcement de l'éclairage, ajout d'émission ou modification de N1 pour améliorer artificiellement les différences. Les intensités retenues ont ensuite été acceptées sans observation par le propriétaire.

Les captures source et scripts de reproduction sont conservés sous `Saved/DevTemp/ARM01503_Progression/` (notamment mask_report.json, catalogue_before/after.json, mi_params.json, gpu_diff.json et Workshop). Les deux planches sont uniquement assemblées et redimensionnées en conservant le rapport de proportions.

### Validation technique locale UE 5.5.4

- Development Editor : compilation réussie via ValidateUE.ps1, toolset 14.44.35207.
- Preuve GPU dédiée 1/1, 0 avertissement, 0 échec (TD04-20270101-093815). Instrumentation de capture transitoire conservée en texte dans le dossier de preuve, retirée du source permanent.
- Après extension des tests existants et formatage clang-format 19.1.5 : 40 réussis sans avertissement + 1 réussi avec avertissements, 0 échec, 0 non exécuté (TD04-20270101-094128, RHI réel). Filtre : Grimrock.Items.Inspection + Grimrock.Editor.Items.Inspection + Grimrock.Editor.Items.ArmamentPreview + Grimrock.UI.Items.Inspection + Grimrock.RPG.ARMEMENT.FX01.LevelFinishes + Grimrock.RPG.ARMEMENT01.10.3.ProductionBindings + Game.UI.Items.Inspection.WorkshopGPU + Game.UI.Items.Inspection.PIEEvidence.
- Nouveau test LongSwordProgression : valeurs canoniques N1–N5, prévisualisation/acteur monde, MID indépendants, retour N1 exact. WorkshopGPU et PIEEvidence : cinq niveaux ARM015 et matériau de slot original à N1 ; PIE exerce la salle native, pas une nouvelle recette manuelle d'inventaire à tous les niveaux. ArmamentPreview : cinq exemplaires ARM015 et cinq ARM014, huit MID indépendants, parité des paramètres de production. Aucune mécanique de production modifiée. Isolation des SaveGames confirmée. La recette manuelle en jeu et en éditeur a ensuite été acceptée dans le périmètre de la progression physique.

- Relecture native indépendante (Reload.log, code 0) : 22 profils, seul VIS_LongSword_01 diffère de la préintervention ; les deux masques relus sont TC_MASKS et sRGB=false, les paramètres de MI et le slot N1 concordent. Les cinq finitions communes et les 22 associations d'archétype sont identiques au relevé ARM014.09.3. Aucune réécriture suite à la relecture.

### Recette propriétaire ARM015.03 — validée 8/8

Le propriétaire confirme explicitement le 01.01.2027 :

- [x] N1 identique à la référence validée en ARM015.01 et ARM015.02.
- [x] Progression du polissage de la lame satisfaisante.
- [x] Progression de la garde et des bagues satisfaisante.
- [x] Progression du cuir de la poignée satisfaisante.
- [x] Progression du pommeau satisfaisante.
- [x] Cinq niveaux cohérents sous les éclairages Studio, Torche et Donjon.
- [x] Rotation à 360°, transitions, comparaison A/B et retour N5 → N1 satisfaisants.
- [x] Cohérence dans Examiner, au sol et dans l'éditeur de donjon ; ARM014 inchangée.

Observations : aucune. Demande explicite de clôture documentaire, commit et push sur master. Les preuves automatiques de MID indépendants restent celles du lot technique ; la validation manuelle ne constitue pas une mesure individuelle de chaque pixel ou un test de chaque contexte possible.

### Clôture ARM015.03 (01.01.2027)

**Décision : progression artistique physique N1–N5 acceptée.** Conserver les bornes N5 de VIS_LongSword_01 (lame −0,22 ; garde/cuir/pommeau 1,00 ; gravure ×1, dorure 0). La conservation du Static Mesh, de MI_LongSword, des trois textures N1, du master partagé et de L_Dungeon est confirmée par SHA-256. Les quatre packages natifs du candidat demeurent inchangés depuis leur enregistrement et leur relecture indépendante ; les deux tests source et leurs extensions couvrent le résolveur canonique, les MID indépendants, l'atelier, Examiner et l'éditeur de donjon. Le rendu et les mécaniques de production ARM014 ne changent pas.

Le registre marque N1 à N5, Workshop et PIE Validated pour la progression physique recettée. Geometry, PBR et Placement restent Validated. Contexts (revue détaillée de toutes les représentations), Audio, Niagara, Motion, Documentation globale et Decision restent Pending. Le statut global ne préjuge ni d'une aura de prestige ARM015 ni des jalons restants.

Le lot atomique contient les quatre packages natifs (MI, deux masques et catalogue), deux fichiers de tests C++, les deux planches, la fiche et le registre. Les quatre modifications utilisateur hors périmètre sont exclues du commit. La validation Windows du SHA publié doit confirmer les deux statuts obligatoires ; les preuves locales 46 captures GPU, 1/1 test de preuve et 41/41 tests ciblés (dont un avec avertissements) restent acquises. Les sources PNG des masques, leurs scripts de génération, les relevés natifs avant/après et les 46 captures originales sont conservés pour reproductibilité dans Saved/DevTemp/ARM01503_Progression ; les copies de sauvegarde vérifiées identiques à la base Git et les doubles des planches sont supprimés.

**Prochain jalon : ARM015.04 — représentation, placement et manipulation.** Consolider les différents contextes sans refaire la géométrie ni la progression déjà acceptées ; conserver l'arme et les mécaniques.

---

## ARM015.04 — Représentation, placement et manipulation — recette propriétaire validée (01.01.2027)

**Base :** clôture ARM015.03, commit `3c4c7b85`. `master` synchronisée au départ. Aucun changement de la géométrie, de la PBR N1, de la progression N1–N5, des UV, des collisions, des sockets, de l'icône, des profils d'attaque ou du niveau de donjon. Les modifications locales du propriétaire (carte et trois suppressions de pièges) restent exclues du jalon.

### Contrats et contexte réel

| Contexte | Constat |
|---|---|
| Examen (atelier et Examiner en PIE) | Mesh canonique, transform local identité, N1 matériau natif exact ; MID physique N2–N5. Ouverture par l'inventaire et retour à la caméra initiale. |
| Sol (atelier) | Plateau technique, arme verticale pointe en bas conformément à ARMEMENT-MESH01 ; ce n'est pas un dépôt Chaos. |
| Décor (atelier) | Même mesh, sol et mur natifs, sans collision de l'aperçu. |
| Main (mesh) | Indisponible dans l'atelier pour cette arme non lumineuse. `EquippedMesh` résout le WorldMesh faute de mesh séparé ; l'équipement réel dans MainHand conserve l'identité physique et le niveau, sans représentation permanente dans la caméra. Pas de socket ou de bras artificiel. Le mouvement d'attaque est hors de ce jalon. |
| Vol (pose) | Disponible par le lancer générique déjà authoré (bGenericThrowAuthored) ; pas de ProjectileAppearance dédiée, pas de nouveau projectile ni de modification de trajectoire, de rotation ou de mécanique. Pose statique uniquement. |
| Éditeur de donjon | Sélection, changement de cellule et d'offset, rotation 90°, retour N5 → N1 et suppression testés dans un niveau transitoire ; le mesh local, le MID et les identités restent canoniques. |
| Icône et équipement | Texture native `T_Weapon_LongSword_01` importée et chargée à 512 × 512 après compilation asynchrone ; le 32 × 32 provisoire d'Unreal n'est pas la taille réelle. Lisibilité à 48 × 48 contrôlée sur le rendu natif réduit et comparé à ARM014. UI de production capturée en PIE. |

![Atelier, contextes natifs N1 et N5](ARM01504_Contexts.png)

![Comparatif des icônes ARM014 / ARM015 à 48 pixels](ARM01504_Icons.png)

![Examen, équipement et dépôt physique réels en PIE](ARM01504_PIE.png)

### Correction de la pose de dépôt dans le monde

Le premier essai PIE a établi aux deux extrémités N1/N5 une pose de repos verticale de 118,09 cm de hauteur, en équilibre numérique sur la pointe, alors que le mesh bénéficie des quatre convexes précédemment validés. Le phénomène est celui déjà traité par [ITEM-PHYSICS01](../ITEM_PHYSICS01_WORLD_PICKUP_SETTLING.md). Le catalogue `DA_WeaponCatalogue` portait `WorldPhysicsInitialTiltDegrees=0` pour ARM015 comme pour ARM014.

La correction est limitée au champ `WorldPhysicsInitialTiltDegrees` de l'archétype ARM015 : **0 → 2°** (nudge déterministe par GUID, nouvelle pose physique uniquement). Le code existant applique ce nudge aux objets libres placés et aux dépôts frais, jamais à la reprise d'une pose sauvegardée. La pose de référence dans l'atelier/éditeur demeure verticale ; les collisions restent inchangées. Le poids joueur reste 1,7 kg et la masse Chaos mesurée 0,577 kg, conformément à la politique opt-in existante laissée désactivée. Ce sont deux valeurs distinctes ; ne pas imposer le poids de l'inventaire comme masse physique sans recette spécifique.

La sauvegarde native et le rechargement indépendant des 82 entrées du catalogue établissent **un seul champ modifié dans une seule entrée** ; toutes les autres entrées (dont ARM014), les valeurs numériques de combat et les profils visuels sont inchangés. 23 fichiers protégés contrôlés SHA-256, aucune différence. Après correction, les deux niveaux basculent au sol, restent dans l'emprise d'une cellule de 200 × 200 cm et sont récupérables au même GUID / même niveau. Les contacts entre objets physiques peuvent conserver un faible mouvement résiduel ; ce jalon ne modifie ni les réglages Chaos globaux ni les collisions pour l'éliminer. Une chute peut également faire rouler l'épée dans une cellule voisine : la portée de ramassage reste volontairement 200 cm. Un essai prolongé a bien refusé un ramassage à 277,6 cm ; le test doit rapprocher la fixture PIE dans une cellule jouable avant d'invoquer le véritable ramassage, sans téléporter l'objet ni modifier la portée.

### Validation locale UE 5.5.4

- `Grimrock.Editor.Items.ArmamentPreview` : ajoute la séquence sélection, déplacement, orientation, N5 → N1 et suppression d'ARM015 sur fixtures transitoires.
- `Game.UI.Items.Inspection.LongSwordContextsGPU` : les quatre contextes disponibles × cinq niveaux (20 captures natives) ; contrôle des tailles X=25, Y=3,28, Z=118,09 cm, matériaux, références, icône et indisponibilité de Main.
- `Game.UI.Items.Inspection.PIEEvidence` : examen réel via inventaire, équipements MainHand et retour à l'inventaire, dépôt et ramassage N1/N5, même GUID / niveau, collision et échelle, caméra restaurée. Captures réelles scène et UI. Les travaux existants d'ARM014 sont maintenus.
- Compilation Development Editor OK. Suite ciblée élargie `Saved/Automation/TD04/TD04-20270101-101216` : 39 réussis + 4 avec avertissements = 43/43, zéro échec. Les avertissements proviennent des refus intentionnels de chemin invalide (examen sans classe/ancres/mesh, identité incohérente ou inconnue).
- Premier contrôle du dépôt avant correction : `TD04-20270101-100656` ; après correction : `TD04-20270101-101024` puis `TD04-20270101-101216`. Les essais supplémentaires distinguent stabilisation pratique et immobilité angulaire stricte (non garantie en présence de contacts Chaos).
- Contrôle supplémentaire `TD04-20270101-145656` : critère d'immobilité linéaire/angulaire trop strict pour les contacts Chaos ; `TD04-20270101-145856` : portée de ramassage correctement refusée à 277,6 cm. Le test final distingue une pose basculée à faible vitesse de l'immobilité absolue, rafraîchit la cellule réelle et, seulement si nécessaire, rapproche la fixture du pickup sans toucher au rayon de ramassage.
- **Dernière compilation et recette PIE de contrôle : `TD04-20270101-150135`, 1/1 réussi avec avertissements intentionnels, zéro échec.** Dimensions projetées au repos pratique : N1 112,75 × 85,18 × 5,38 cm (vitesse 5,81 cm/s) ; N5 116,83 × 74,26 × 16,27 cm (vitesse 7,15 cm/s). Les deux objets ont été récupérés au GUID/niveau exact. Le seuil de contrôle de la vitesse linéaire est 10 cm/s, pas une garantie d'immobilité angulaire.
- Sauvegardes de test isolées ; aucune modification de la carte ou de la sauvegarde joueur. Preuves brutes, exports natifs, catalogue avant/après/rechargé et empreintes : `Saved/DevTemp/ARM01504_Contexts`.

### Recette propriétaire ARM015.04 — validée 8/8

Le propriétaire confirme explicitement la recette le 01.01.2027 :

- [x] Atelier : Examen, N1/N5, rotations et géométrie/PBR/progression intactes.
- [x] Sol et Décor : taille et silhouette cohérentes, sans clipping indésirable dans la présentation technique.
- [x] Main indisponible pour le mesh permanent non lumineux ; Vol montre uniquement la pose de lancer générique déjà prévue.
- [x] Examiner réel depuis l'inventaire : niveaux N1/N5, cadrage, manipulation et fermeture avec retour caméra.
- [x] Icône de l'épée longue identifiable à 48 × 48, notamment face à ARM014.
- [x] Équiper/déséquiper en main principale, identité à une main, niveau et item conservés.
- [x] Déposer N1 puis N5, laisser l'épée basculer sur le sol sans traverser le décor, puis ramasser les deux niveaux.
- [x] Dans l'éditeur, placer, sélectionner, déplacer, orienter, changer le niveau et supprimer ; ARM014 inchangée.

Observations : aucune. Demande explicite de clôture documentaire, commit et push sur master.

### Clôture ARM015.04 (01.01.2027)

**Décision : représentation, placement et manipulation acceptés.** Conserver la correction de la pose physique à 2° uniquement pour ARM015 (nudge déterministe existant), sans modification du poids d'inventaire, de la masse Chaos, des identités, des collisions ou de la portée de ramassage. La vue Main inapplicable reste conforme au contrat actuel ; aucun mesh permanent, socket, projectile ni mouvement d'attaque supplémentaire n'est créé. Les jalons ARM015.01–.03 restent acquis.

Le registre marque Contexts = Validated et conserve Geometry, PBR, Placement, Workshop, PIE et N1–N5 à Validated. Audio, Niagara, Motion, Documentation globale et Decision restent Pending. Cette validation individuelle n'est pas une décision artistique globale.

Après formatage ciblé clang-format 19.1.5, la compilation Development Editor et la suite complète ciblée RHI de clôture `TD04-20270101-152136` réussissent : 39 réussis + 4 avec avertissements intentionnels = 43/43, aucun échec ni test non exécuté, code 0. Isolation des sauvegardes confirmée. Les doubles des planches et leurs aperçus réduits, ainsi que la copie de catalogue dont le SHA-256 correspond au pointeur LFS de la base Git, ont été supprimés.

Le lot atomique contient le catalogue d'archétypes, les deux fichiers de tests C++, les trois planches natives, la présente fiche et le registre. Les quatre modifications locales du propriétaire (L_Dungeon et trois suppressions de pièges) sont exclues. Les tests locaux et la recette visualisée établissent les garanties décrites ci-dessus ; les statuts Windows du SHA publié restent la preuve séparée de la validation automatique. Les relevés avant/après/rechargé, les exports d'icônes, les scripts de relecture, empreintes et captures uniques demeurent sous Saved/DevTemp/ARM01504_Contexts.

**Prochain jalon : ARM015.05 — SFX.** Examiner les sons existants et leur routage réel, sans réintroduire de modification artistique ou mécanique déjà acceptée.

## ARM015.05 — SFX — contrôle natif et recette auditive (01.01.2027)

Base : master local et distant synchronisés à e747f669. Lecture native de DA_ItemSystem, DA_WeaponCatalogue et DA_ActionPresentationCatalogue avec UE 5.5.4. PRES_ARM015 a un seul utilisateur dans les bindings du registre : ARM015 / Attack_LongSword_01 ; aucun utilisateur de défense. Le profil résolu par le runtime et l'atelier est indépendant du niveau physique N1–N5.

### Relevé et correction minimale

| Canal | ARM014 (avant, conservé) | ARM015 avant | ARM015 après | Volume × | Pitch min–max |
|---|---:|---:|---:|---:|---|
| AttackAudio — Swing_Standard | 4 | 4 | 4 | 1,00 | 0,97–1,03 |
| ImpactMissAudio — Swing_Fast | 4 | 4 | 4 | 0,26 | 1,00–1,00 |
| ImpactHitAudio — Impact_Generic | 4* | 0 | 4 | 1,00 | 1,00–1,00 |
| ImpactFleshAudio — Impact_Flesh | 4 | 4 | 4 | 0,65 | 1,00–1,00 |
| ImpactMetalAudio — Impact_Metal | 4 | 4 | 4 | 0,52 | 0,95–1,05 |
| ImpactWoodAudio — Impact_Wood | 4 | 4 | 4 | 0,53 | 0,95–1,05 |
| CriticalAudio — Critical_Flesh | 4 | 4 | 4 | 0,65 | 1,00–1,00 |

* ARM014 a quatre entrées mais trois références distinctes dans ImpactHitAudio : 01, 02, 01, 04. Ne pas reproduire ce doublon ; ARM015 référence explicitement 01, 02, 03, 04. Anomalie ARM014 signalée, sans correction dans ce jalon.

L'absence d'ImpactHitAudio sur ARM015 rendait silencieux l'impact d'arme lors d'un toucher de surface inconnue (départ et réactions de cible indépendants). Correction native : uniquement PRES_ARM015.ImpactHitAudio.Sounds[], quatre SoundWaves existantes /Game/GrimrockPrototype/Audio/Weapons/Sword/Impact/SFX_Sword_Impact_Generic_01..04. Aucune modification de volume/pitch, de ressources sonores, de délai, de VFX, de mouvement, de défense, d'identité, de géométrie, de PBR, de collision ou de progression. Les variantes Standard/Fast et les contacts restent partagés avec ARM014. Une distinction de timbre supplémentaire serait un choix artistique après écoute, pas un changement imposé.

Les 28 SoundWaves ARM015 sont distinctes, 48 kHz stéréo, non bouclées, sans asset d'atténuation ni ensemble de concurrence spécifiques. Durées natives : Standard 0,97–1,31 s, Generic 1 s, Fast et Critical 2 s, Flesh/Metal/Wood 3 s (durée du fichier, pas durée perceptive du transitoire). Aucun export ni import supplémentaire, aucun générateur ni nouveau média.

### Contrat de lecture

- Départ : un Swing Standard. Raté : un Swing Fast de fin de mouvement, aucun contact. Toucher : exactement un impact, critique chair si le résultat est réellement critique et la surface chair établie ; sinon canal de surface connue ou Generic. Une absorption d'armure physique/magique ou un résultat mixte Santé/Armure devient Unknown, non un métal inventé. L'atelier simule explicitement ces résultats ; les différentes matières ne sont pas garanties présentes en combat réel.
- Runtime : FGridAttackPresentationReadModel résout la main et le binding physiques ; SelectImpactAudio et GridPlayerAttackPresentationComponent appliquent le résultat. Le runtime sélectionne variante et pitch selon ses graines, puis PlaySoundAtLocation (départ près du joueur, impact à la cible) ou SpawnSound2D pour frappes séquencées. Le stéréo natif et l'absence d'atténuation dédiée ne constituent pas une preuve d'image spatiale audible. Atelier : écoute de prévisualisation UI, pitch médian, choix explicite de variante. Comparer en séquence et en PIE.
- Parry, Block, MagicalBlock et Heavy vides/non applicables dans ce profil. La table de défense ne contient pas PRES_ARM015. Les deux canaux de projectile sont vides ; le lancer générique et les manipulations déjà validées ne sont pas étendus. L'audio physique/artistique ne progresse pas avec N : préserver l'identité et le retour N1.

### Validation technique et conservation

Sauvegarde native puis rechargement indépendant : 17 présentations relues, seul PRES_ARM015 diffère exactement par ImpactHitAudio.Sounds ; table de défense identique. 57 fichiers protégés vérifiés SHA-256 (sons d'épée, meshes, textures, matériaux, icônes, catalogues voisins et L_Dungeon). Les trois suppressions utilisateur de pièges restent intactes ; le niveau modifié est exclu du lot. Les preuves de relevé et d'authoring sont dans Saved/DevTemp/ARM01505_SFX.

Validation UE 5.5.4 Development Editor, rapport TD04-20270101-153521 : 48 succès et 1 succès avec avertissement (fixture projectile FX01 : NoValidDropCell), 0 échec, 0 non exécuté, code 0 et isolation des sauvegardes confirmée. Le nouveau test Grimrock.RPG.ARMEMENT.FX01.LongSwordSFX charge les 28 ressources à chaque niveau N1–N5, puis traverse les delegates de présentation avec 45 résultats synthétiques : raté, chair, critique chair, métal, critique bois, inconnu, contribution mixte santé/armure, absorption physique et magique ; vérifie la sélection effective du son, un seul départ et un seul impact, volume et pitch dans les limites. Il n'active pas la lecture native et ne prétend pas vérifier l'audibilité. Le test MeleeN1Execution exerce en plus le véritable combat N1. Aucune mécanique de production modifiée ; la nouvelle couverture est uniquement un test.

### Recette auditive propriétaire — validée (8/8)

Dans Fenêtre > Atelier d'objets, sélectionner ARM015, N1, mode Examen. Choisir les canaux de PRES_ARM015, déplier Audio — écoute isolée, conserver les paramètres Source, écouter les quatre variantes de chaque famille (Écouter / rejouer). Pour les essais séquencés, déplier Lecture et Frappe simple, activer Audio, désactiver Niagara/mouvement si nécessaire ; sélectionner résultat/surface et Simuler / rejouer la frappe. Ne pas appliquer de proposition à l'asset pendant l'écoute.

- [x] Attaque Standard : les quatre variantes correspondent à une épée longue à une main ; souffle crédible par rapport à ARM014.
- [x] Raté Fast : absence de contact et fin de geste cohérente, quatre variantes.
- [x] Toucher générique (Autre) : quatre variantes distinctes et contact neutre crédible.
- [x] Toucher chair : quatre variantes, niveau sonore équilibré.
- [x] Toucher métal et bois : quatre variantes de chaque, matières identifiables sans exagération.
- [x] Critique chair : quatre variantes, accent perceptible sans double impact ; critique non-chair conserve le canal adéquat.
- [x] Frappe simple, séquences et N1/N5 : départ/impact lisibles, pas de coupure, pas de saturation ou d'empilement gênant ; retour N1.
- [x] PIE : véritables frappes ARM015 (touché/raté, critique si obtenu naturellement), cohérence avec l'atelier et absence de régression ARM014 ; aucune mécanique changée.

Observations : aucune. Le propriétaire valide les huit points et demande la clôture documentaire, le commit et le push sur master.

### Clôture ARM015.05 (01.01.2027)

**Décision : recette auditive 8/8 acceptée.** Conserver les 28 références distinctes ARM015 et leurs volumes/pitches natifs, sans nouvelle ressource sonore ni variation liée au niveau. L'écoute en atelier et la cohérence sonore PIE sont confirmées par le propriétaire, y compris les frappes séquencées et la non-régression ARM014. Les 49 tests ciblés réussis du rapport TD04-20270101-153521 (48 sans avertissement, 1 avec avertissement connu NoValidDropCell) restent la preuve technique distincte. Les 57 empreintes SHA-256 protégées ont été revérifiées avant publication : aucune différence. Le doublon Generic 01 d'ARM014 reste documenté, hors périmètre, sans correction.

Le registre passe Audio à Validated ; Geometry, PBR, Placement, Contexts, Workshop, PIE et N1–N5 restent Validated. Niagara, Motion, Documentation globale et Decision restent Pending. Le lot atomique comporte uniquement DA_ActionPresentationCatalogue, le test C++ GridArmamentFXSwordsTests, cette fiche et le registre. Les quatre modifications locales du propriétaire (L_Dungeon et trois suppressions de pièges) sont exclues. Les preuves natives avant/après/rechargement, scripts reproductibles et empreintes restent sous Saved/DevTemp/ARM01505_SFX ; le journal du premier essai de script interrompu avant toute écriture est retiré. Les statuts Windows du SHA publié constituent la preuve séparée de validation du lot.

**Prochain jalon : ARM015.06 — VFX et mouvement.** Préserver les acquisitions géométriques, PBR, finitions N1–N5, contextes et SFX ; reprendre Niagara et la présentation du geste à partir du contrat ARM014, sans modifier les mécaniques de combat.

## ARM015.06 — Niagara et mouvement (01.01.2027)

### Relevé natif et décision de présentation

Référence locale et distante : 182bfce1 (ARM015.05 clos). PRES_ARM015 est résolu uniquement par ARM015 / Attack_LongSword_01 ; aucune entrée de défense ne l'utilise. Le catalogue de présentation contient 17 profils. Les valeurs natives suivantes ont été relues avant authoring :

| Canal / propriété | ARM015 avant | Candidat ARM015 |
|---|---|---|
| ImpactHitVFX.Systems | NS_Armament_Contact | NS_Impact_Generic_01 (référence ARM014 existante) |
| Référentiel | Native | Contact |
| LocationOffset (cm) | (0,0,60) | (5,0,0), +X = normale sortante |
| RotationOffset | Identité | Identité |
| Scale | (0,18 ; 0,18 ; 0,18) | (1,1,1) |
| AttachToHeldItem / SocketName | true / None | false / None |
| AttackVFX / ImpactMissVFX | vides | vides |
| MotionStyle / AnimateHeldItem | None / false | None / false |
| MotionDuration / ImpactDelay / RecoveryDelay (s) | 0,18 / 0,16 / 0,18 | Identiques |
| PeakLocation / PeakRotation | zéro / zéro | Identiques |
| FeedbackDuration (s) | 1,25 | Identique |

Seul **PRES_ARM015.ImpactHitVFX** est remplacé par le canal Contact déjà approuvé sur ARM014, via l'API d'édition native Unreal. Aucun autre profil, ressource Niagara, socket, canal audio, réglage de mouvement ou règle de combat n'est modifié. Le repère Contact de SPATIAL-REF01 désigne le point sur la surface posée de la cible, indépendant des axes locaux du mesh d'arme (X largeur, Y épaisseur, Z longueur) ; le décalage physique de 5 cm expose le burst à la caméra. Le système partagé conserve ses 8 sprites de 3–6 cm, durée 0,15–0,25 s, alpha 0,60 à 0, vitesse radiale 30–60 cm/s. Pas de sillage, ni d'épée flottante, ni de nouvel effet persistant. L'aura de prestige et les finitions préexistantes ne sont pas retouchées. Le mouvement de présentation reste volontairement désactivé ; ne pas transposer les valeurs Swing/0,40 s d'ARM014.

Le contrat distingue une frappe simple réelle (impact à la résolution) et la simulation à cadence authorée (départ, 0,16 s jusqu'au contact, 0,18 s de récupération, fin à 0,34 s). Le calcul des résultats, la périodicité globale, les dégâts, la portée et les règles de critique restent inchangés. En atelier, le contact est synthétique et ne prouve pas à lui seul le placement sur une cible réelle.

### Preuves techniques locales

- Sauvegarde native puis relecture dans un processus indépendant : 17 profils et table de défense conformes ; différence limitée exactement à PRES_ARM015.ImpactHitVFX. SHA-256 : 66 fichiers protégés inchangés (ressources des deux épées, SFX, VFX, catalogues voisins, L_Dungeon). Les trois suppressions de pièges du propriétaire restent exclues. Sept fichiers de sauvegarde joueur inchangés.
- UE 5.5.4 Development Editor, FX01 : 7 réussites + 1 avec avertissement connu de fixture projectile NoValidDropCell, 0 échec. Rapport TD04-20270101-173427. Les tests SwordPilot et LongSwordSFX couvrent les deux épées et les cinq niveaux d'ARM015, le burst exact, le repère non attaché, le raté sans émission, les offsets et la cadence native ; les assertions audio de la recette précédente sont conservées.
- UE 5.5.4 Development Editor, filtres FX01 + SpatialRef01 + Atelier Playback : 16 réussites + 1 avec le même avertissement, 0 échec. Rapport TD04-20270101-173731. Le test Playback.Sequence contrôle le plan ARM015 N1–N5, le contact et le raté, la cadence et l'absence de mouvement ; les tests ARM014 restent actifs. Les tests sans RHI ne prouvent pas à eux seuls la visibilité.
- Suite complète locale Grimrock (rapport TD04-20270101-173808) : 2065 succès, 49 succès avec avertissements, 4 échecs, 0 non exécuté. Le test StarterPaletteAndPlacement a recréé les trois anciens assets de pièges absents dans la copie de travail du propriétaire et réécrit la palette. Les quatre audits suivants ont donc vu 47 définitions au lieu de 44 et des identifiants de pièges doublés. Après fermeture du processus, la palette initialement propre a été restaurée à HEAD et les trois suppressions utilisateur rétablies exactement ; 66 empreintes protégées et sept sauvegardes joueur identiques. Les quatre audits (RealAcceptanceDefinitionManifest, AuthoredSourceEvidence, PostNative63ReferenceBaseline, CurrentSchemaAssetAudit) ont tous réussi isolément après restauration (rapport TD04-20270101-174018 : 4/4 sans avertissement, code 0). La suite intégrale n'est pas un passage vert unique ; le SHA publié devra être contrôlé par le worktree de validation Windows, sans relancer la génération de pièges sur la copie locale.
- PIE D3D12 sur L_Dungeon local, quatre sessions temporaires isolées : attaque via le véritable binding principal, torche équipée en seconde main, aucun asset enregistré. 7 attaques (4 touchers, dont 3 mortels et 1 normal ; 3 ratés). Un seul composant Niagara actif par toucher, détaché, aucun sur raté, aucun sillage ni acteur d'épée tenu. Les quatre points proviennent du Physics Asset et le burst se situe à 4,99–5,00 cm vers l'extérieur, plus près de la source. Aucun son n'est rejoué dans ce test isolé (-NoSound), mais les références et tests audio sont conservés.

| Orientation | Arme | Cible | Résultat(s) |
|---|---|---|---|
| Est | N1 | RatGiant | Raté, mortel |
| Ouest | N5 | RatGiant | Mortel |
| Nord | N1 | GoblinThrower | Normal |
| Sud | N5 | GoblinThrower | 2 ratés, mortel |

Preuves : Saved/DevTemp/ARM01506_VFX/ (author_after.json, reload_ok.json, protected_before.json, recette.jsonl, pie_summary.json, PIE2.log, rapports Automation et quatre captures dans PIE-user2/Saved/Screenshots/WindowsEditor). Le premier lancement Python autonome se fermait avant PIE ; le second lancement par console Unreal est celui qui sert de preuve. La carte locale a conservé son empreinte après fermeture de l'éditeur.

### Recette visuelle propriétaire — validée (8/8 le 01.01.2027)

Dans Fenêtre > Atelier d'objets, sélectionner ARM015 N1, Examen, Studio, conserver les réglages Source. Choisir le canal ImpactHit de PRES_ARM015, déplier Niagara, vérifier le système et le référentiel Contact, puis rejouer la variante isolée. Dans Lecture et Frappe simple activer Audio, Niagara et Mouvement (le profil ne doit animer aucune épée), sélectionner le résultat, la surface et la cadence authorée ; Simuler / rejouer la frappe. Le contact dans l'atelier est un repère synthétique réglable, non une position de combat. Ne pas appliquer de proposition à l'asset.

- [x] ImpactHit : unique NS_Impact_Generic_01, taille et durée discrètes, sans gerbe envahissante.
- [x] Repère Contact : effet devant la surface, sans effet décalé au pivot, dans le décor ou enfoui dans la cible.
- [x] Toucher normal et fatal : un seul burst lisible au contact, fin du geste cohérente.
- [x] Raté : souffle Fast conservé, aucun burst ni contact visuel.
- [x] Départ, contact et retour : aucun sillage ni épée flottante ; torche secondaire stable.
- [x] Cadence authorée, frappe simple, critique si obtenu et frappes successives : pas de double impact, son et effet cohérents.
- [x] N1/N5 et retour N1 : même effet de contact et même cadence ; finitions et PBR acquises conservées.
- [x] PIE rat/gobelin et, si possible, quatre orientations : placement crédible, absence de régression ARM014 et des acquis ARM015.01 à ARM015.05.

Observations : aucune. Le propriétaire valide les huit points, confirme la cohérence audiovisuelle de la cadence, des critiques et des frappes successives, le retour N1, le combat PIE rat/gobelin et l'absence de régression ARM014 ; il demande la clôture documentaire, le commit et le push sur master.

### Clôture ARM015.06 (01.01.2027)

**Décision : recette visuelle Niagara et mouvement 8/8 acceptée.** Conserver le canal Contact de PRES_ARM015, le système partagé NS_Impact_Generic_01 à échelle unitaire, le décalage sortant de 5 cm, sans attachement, sans traînée ni animation d'arme. Les timings, sons et mécaniques restent inchangés. L'acceptation confirme la lisibilité des touchers normaux/mortels, l'absence de burst au raté, la stabilité de la torche secondaire et la parité N1/N5. Elle complète les preuves techniques distinctes : 17 tests ciblés réussis (16 sans avertissement, 1 avec l'avertissement connu NoValidDropCell), 7 frappes PIE contrôlées, 4 audits relancés avec succès après restauration de l'état utilisateur. La suite locale intégrale avait 2 114 réussites sur 2 118, les quatre échecs interférant avec la régénération des pièges ; la validation intégrale du SHA publié dans le worktree Windows constitue une porte distincte.

Le registre passe Niagara et Motion à Validated ; tous les acquis ARM015.01 à ARM015.05 sont préservés. Documentation et Decision restent Pending jusqu'à la clôture globale. Le commit atomique contient uniquement DA_ActionPresentationCatalogue, GridArmamentFXSwordsTests, GridEditorItemWorkshopTests, cette fiche et le registre. La carte L_Dungeon et les trois suppressions de pièges du propriétaire sont exclues ; les 66 empreintes protégées et sept sauvegardes ont été revérifiées sans différence avant publication. Les preuves et scripts reproductibles ARM015.06 restent sous Saved/DevTemp/ARM01506_VFX, hors Git ; les statuts Windows du SHA publié attestent séparément la validation technique.

**Prochain jalon : ARM015.07 — Recette intégrée atelier et PIE.** Contrôler l'ensemble des acquisitions géométriques, PBR, N1–N5, représentation, SFX, effets et cadence dans les contextes pertinents, sans rouvrir les décisions déjà acceptées sauf anomalie démontrée, ni modifier les mécaniques de combat.

## ARM015.07 — Recette intégrée atelier et PIE (01.01.2027)

### Périmètre

Base locale et distante : 1bd752ea5247191af94471fcc51ff965c7cf469f (ARM015.06 clos, UE5.5.4/SilentTask et UE5.5.4/LocalAuto SUCCESS ; 2 118/2 118 tests Automation, dont 49 avec avertissements). Ce jalon vérifie la cohérence globale de l'arme, et non la redéfinition de ses composants. Toutes les valeurs et recettes ARM015.01 à ARM015.06 sont acquises : géométrie 25 × 3,28 × 118,09 cm, prise 16 cm, PBR N1, progression des quatre zones N1–N5, placement, manipulation, 28 SFX, contact Niagara et cadence. Aucune ressource ni aucun code de production n'est modifié. Les contrôles existants et le véritable parcours PIE sont réexécutés sur le SHA publié, dans la copie locale et des UserDir isolés, sans relancer la suite intégrale qui régénérait les pièges supprimés par le propriétaire. Les décisions artistiques ne sont rouvertes qu'en cas d'anomalie démontrée.

### Contrôles techniques intégrés

| UE 5.5.4 | Rapport | Résultat |
|---|---|---|
| Development Editor + Inspection runtime/atelier, ArmamentPreview, FX01, SpatialRef01 | TD04-20270101-204704 | 42 succès + 1 avec avertissement connu NoValidDropCell |
| Game.UI.Items.Inspection.WorkshopGPU | TD04-20270101-204728 | 1/1 ; 14 objets/niveaux dont ARM014 et ARM015 N1–N5, pixels visibles et paramètres natifs contrôlés |
| Game.UI.Items.Inspection.LongSwordContextsGPU | TD04-20270101-204753 | 1/1 ; 20 captures des quatre contextes Examen, Sol, Décor, Vol × N1–N5 |
| Game.UI.Items.Inspection.PIEEvidence | TD04-20270101-204820 | 1/1 avec avertissements intentionnels des chemins de refus d'Examiner |

Total : 46/46 tests, 44 sans avertissement et 2 avec avertissements, 0 échec, 0 non exécuté. Les trois tests RHI ont été exécutés dans trois processus distincts. Le harness a vérifié l'isolation des sauvegardes à chaque passage. Les contrôles confirment les dimensions et axes, matériau N1 exact, paramètres N2–N5, résolveur et références canoniques, icône native carrée, comparateur/lecture de l'atelier, prévisualisation et manipulation de l'éditeur, absence de Main persistante et Vol générique existant. Les captures techniques à cadrage fixe sont des preuves de rendu, non une inspection rapprochée de la finition ; celle-ci reste comprise dans la recette propriétaire.

Le parcours réel PIE ouvre Examiner depuis l'inventaire, revient à la caméra et à l'inventaire initiaux, équipe/déséquipe MainHand, dépose et ramasse chaque exemplaire au même GUID et au même niveau. Deux niveaux, N1 et N5, conservent l'échelle, la collision physique, les matériaux et la masse Chaos 0,577 kg. Le poids joueur 1,7 kg reste inchangé. La pose basculée et la vitesse linéaire inférieure à 10 cm/s sont contrôlées, sans exiger l'immobilité absolue de Chaos.

| Niveau | Dimensions projetées au repos pratique (cm) | Vitesse (cm/s) |
|---|---|---:|
| N1 | 119,870 × 61,797 × 4,312 | 3,566 |
| N5 | 119,095 × 29,654 × 11,436 | 9,546 |

L'un des objets a roulé au-delà de la portée : la fixture temporaire s'est rapprochée avant le véritable ramassage, conformément au comportement déjà documenté en ARM015.04. Aucune modification de la portée ni de la physique. Huit captures de scène PIE et six captures UI sont produites (Inventaire, Examiner, Équipée et Sol, N1/N5, UI hors Sol). Les tests ARM014 et les effets de prestige de référence restent opérationnels.

### Combat réel PIE D3D12

Réexécution de la recette native ARM015.06 (même fixture transitoire, sans changement des mécaniques ni assets), arme MainHand et torche secondaire, dans quatre sessions PIE isolées sur L_Dungeon. Six frappes : quatre touchers mortels (dont un critique) et deux ratés. Le toucher non mortel déjà observé et accepté en ARM015.06 reste une preuve distincte ; il n'a pas été obtenu dans ce nouvel échantillon.

| Orientation | Niveau | Cible | Résultat | Offset Contact (cm, arrondi) |
|---|---|---|---|---:|
| Est | N1 | RatGiant | Raté, mortel | 5,001 |
| Ouest | N5 | RatGiant | Mortel | 4,989 |
| Nord | N1 | GoblinThrower | Raté, mortel critique | 4,997 |
| Sud | N5 | GoblinThrower | Mortel | 5,004 |

Un seul NS_Impact_Generic_01 détaché et actif à chaque toucher, Physics Asset dans les quatre cas, vers la source ; aucun Niagara au raté ni au départ, aucun sillage ni acteur d'épée tenu. Les douze événements de présentation (six départs, six résolutions) sélectionnent un Swing Standard, puis Swing Fast au raté ou Impact Flesh/Critical Flesh au toucher, sans double impact. Les essais automatisés utilisent -NoSound : ils attestent le routage, pas l'écoute ni l'équilibre perceptif. Les recettes auditive ARM015.05 et audiovisuelle ARM015.06 sont acquises ; leur cohérence en conditions réelles est confirmée par la recette propriétaire ARM015.07 ci-dessous.

### Conservation et preuves

70 empreintes SHA-256 protégées revérifiées après l'ensemble des essais, dont les 66 ressources/cartes protégées en ARM015.06, DA_ActionPresentationCatalogue, les deux tests et le registre. Aucune différence. Les sept sauvegardes joueur et les quatre modifications locales (L_Dungeon et trois suppressions de pièges) sont strictement conservées. La copie PIE de combat est fermée sans sauvegarde d'asset ; seules les deux sauvegardes de fixture créées dans son UserDir isolé ont été retirées. Les essais et les captures restent dans Saved/DevTemp/ARM01507_Integrated (targeted, WorkshopGPU, ContextsGPU, PIEEvidence, Combat) ; les sorties des tests natifs conservent le sous-répertoire historique DevTemp/ARM01504_Contexts dans chaque UserDir. Les preuves ne sont pas versionnées.

### Recette intégrée propriétaire — validée (8/8 le 01.01.2027)

Dans Fenêtre > Atelier d'objets, sélectionner ARM015. Conserver Source et ne pas appliquer de proposition. Vérifier les acquisitions de façon intégrée, puis jouer une partie PIE de recette distincte. Ne pas modifier la carte ni écraser une sauvegarde personnelle.

- [x] Atelier : géométrie, proportions, silhouette à une main, PBR N1 ; rotations et comparaison ARM014.
- [x] Progression N1–N5 : lame, garde/bagues, cuir, pommeau ; Studio/Torche/Donjon, A/B et retour exact N1.
- [x] Contextes : Examen, Sol, Décor, Vol générique, échelle/pose cohérentes ; Main persistante non applicable, manipulation dans l'éditeur de donjon sans altérer le profil.
- [x] Lecture de frappe en atelier : départ/raté/impacts/critique, écoute équilibrée des variantes, un burst Contact sur toucher, pas de burst sur raté, pas de sillage ni d'épée flottante, cadence cohérente.
- [x] PIE inventaire/Examiner : icône lisible, N1 et N5, rendu fidèle, navigation/rotation, fermeture et retour à l'inventaire et à la caméra.
- [x] PIE équipement à une main, torche secondaire, déséquipement, dépôt et ramassage N1/N5 : objet unique, niveau et rendu conservés, physique et portée habituelles.
- [x] PIE combat rat/gobelin : frappes normales, ratés, mortels et critique si obtenu ; impact sur la surface, cohérence audio-visuelle et cadence, aucune arme flottante ni régression de la torche.
- [x] Synthèse : comparer ARM014, retour N1 et réouverture Examiner ; identité et qualité artistique globale ARM015 cohérentes avec toutes les acquisitions.

Observations : aucune. Le propriétaire valide les huit points : géométrie et PBR, progression intégrale et comparaison A/B, quatre contextes et manipulation dans l'éditeur, lecture SFX/Niagara, parcours inventaire/Examiner, équipement et torche secondaire, dépôt/ramassage avec conservation de l'identité et du niveau, combat PIE rat/gobelin et cohérence artistique sans régression ARM014. Il demande la clôture documentaire, le commit et le push sur master.

### Clôture ARM015.07 (01.01.2027)

**Décision : recette intégrée atelier et PIE 8/8 acceptée, sans observation.** Conserver intégralement les acquisitions ARM015.01 à ARM015.06 ; aucune correction C++, ressource native ou mécanique de combat requise. Les 46 tests ciblés réussis (44 sans avertissement, 2 avec avertissements expliqués), les captures des quatre contextes × cinq niveaux, le parcours Examiner/équipement/dépôt/ramassage N1/N5 et les six frappes PIE contrôlées complètent la recette propriétaire. Le nouveau parcours de combat n'a pas produit de toucher non mortel ; celui d'ARM015.06 reste une preuve distincte. Le contrôle perceptif des sons relève du propriétaire, les essais isolés de combat étant exécutés sans son.

Les champs Workshop et PIE du registre restent Validated et leur validation intégrée est désormais explicitement documentée. Documentation et Decision restent Pending jusqu'à ARM015.08. Le commit atomique ne porte que sur cette fiche et le registre, sans modification du code ni des assets. Avant cette écriture documentaire, les 70 empreintes protégées étaient identiques à celles du début d'ARM015.07 ; six des sept sauvegardes joueur étaient identiques et la version actuelle de GrimrockParty_AutoCombat.sav, modifiée depuis les essais techniques, est préservée. L_Dungeon et les trois suppressions locales de pièges sont exclues du commit. Les rapports, captures et preuves techniques utiles restent conservés hors Git sous Saved/DevTemp/ARM01507_Integrated ; deux sauvegardes de fixture isolées avaient été retirées après les essais. La validation intégrale du SHA publié est attestée séparément par les statuts Windows, dans le worktree isolé.

**Prochain jalon : ARM015.08 — Clôture artistique globale.** Conclure le cycle ARM015.01 à ARM015.07, vérifier la cohérence de la documentation et du registre, prononcer la décision artistique globale et préserver tous les acquis.

## ARM015.08 — Clôture artistique globale (01.01.2027)

**Décision explicite du propriétaire : ARM015 définitivement accepté sur le plan artistique.** Le propriétaire confirme cette décision après les sept recettes individuelles sans observation et demande de vérifier les justificatifs de licence avant toute diffusion commerciale si nécessaire. La décision ne constitue ni une attestation de droits commerciaux ni une modification de l'arme.

### Synthèse des recettes et références publiées

| Jalon | Périmètre accepté | Recette | Commit master |
|---|---|---:|---|
| ARM015.01 | Géométrie, proportions à une main, collision et conservation du mesh | 8/8 | 5b6746d3 |
| ARM015.02 | Base PBR N1, textures et matériaux | 8/8 | f8d7573e |
| ARM015.03 | Progression intégrale N1–N5, quatre zones et trois éclairages | 8/8 | 3c4c7b85 |
| ARM015.04 | Contextes, icône, équipement, placement et manipulation | 8/8 | e747f669 |
| ARM015.05 | Souffles, ratés, impacts et critiques | 8/8 | 182bfce1 |
| ARM015.06 | Niagara Contact, mouvement et cadence | 8/8 | 1bd752ea |
| ARM015.07 | Recette intégrée atelier et PIE, non-régression ARM014 | 8/8 | 6e8fb3d3 |
| **Total** | **Sept recettes acceptées, critères cumulés** | **56/56** | |

Les deux statuts UE5.5.4/SilentTask et UE5.5.4/LocalAuto sont SUCCESS sur chacun de ces sept SHA (revérifiés lors de la clôture). La base artistique finale est 6e8fb3d306c2d559b22d5ddad03494d2a7cebbd9 : Development Editor et Shipping réussis ; 2 118/2 118 tests Grimrock, dont 2 069 sans avertissement et 49 avec avertissements, zéro échec et zéro non exécuté. Le rapport intégré ARM015.07 comporte également 46/46 tests ciblés (2 avec avertissements), preuves GPU et parcours en PIE. Les dix planches illustrant ARM015.01 à ARM015.04 référencées dans la fiche sont versionnées et présentes. La validation Windows du commit documentaire ARM015.08 sera attestée séparément sur son propre SHA.

### Référence artistique à conserver

| Domaine | Référence définitive |
|---|---|
| Identité | ARM015 / Weapon_LongSword_01 / VIS_LongSword_01 / Attack_LongSword_01 / PRES_ARM015 ; MeleeOneHand, MainHand ; poids joueur 1,7 kg |
| Mesh | SM_Weapon_LongSword_01 ; X 25,00 cm, Y 3,28 cm, Z 118,09 cm ; prise 16,00 cm ; pointe à l'origine, pommeau +Z, quatre convexes simples, UV0 et slot Material_001 |
| PBR N1 | MI_LongSword ; BC et normale 4096², ORM 2048² avec AO neutre ; conservation du master commun et des trois textures |
| Finitions | MI_LongSword_Progression, masques propres à ARM015 ; delta roughness lame N5 −0,22, garde/cuir/pommeau 1,00 ; gravure ×1 et dorure 0 ; interpolation commune, N1 neutre |
| Représentation | Examen, Sol, Décor et Vol générique N1–N5 ; pas de Main persistante ; icône lisible à 48 × 48 ; équipement/dépôt/ramassage N1 et N5 acceptés, tilt Chaos 2°, masse Chaos 0,577 kg, portée de ramassage 200 cm conservée |
| Audio | 28 SoundWaves distinctes : sept familles × quatre variantes ; départ Standard, raté Fast, impact unique Generic/Flesh/Metal/Wood ou Critical Flesh selon le résultat |
| Niagara | NS_Impact_Generic_01 partagé ; Contact +5 cm vers l'extérieur, échelle 1, non attaché ; aucun impact au raté, aucun sillage |
| Mouvement | MotionStyle=None, bAnimateHeldItem=false ; 0,16 s avant contact puis 0,18 s de retour ; torche secondaire stable ; pas d'épée flottante |
| Prestige et enchantement | Aucune aura ajoutée à ARM015 ; progression physique acceptée sans empiéter sur de futurs enchantements ou pierres. Ne pas étendre sans décision explicite l'aura pilote ARM014. |

Les quatre catalogues natifs et DA_ItemSystem restent l'autorité ; ce tableau est un relevé documentaire des décisions, pas une table de configuration runtime. Les statistiques, dés, coûts, mains et règles de combat ne sont pas modifiés. La recette confirme les transferts au même GUID et au même niveau ; les relectures natives et les tests généraux Save/Continue relèvent de leurs preuves respectives, pas d'une nouvelle campagne de rechargement de chaque exemplaire ARM015 ni d'un nouveau packaging. Les essais PIE automatisés de combat, sans son, attestent le routage et non l'écoute ; la confirmation perceptive est celle du propriétaire. Aucun nouveau test de rendu n'est ajouté à ARM015.08.

### Traçabilité des sources et contrôle avant diffusion

| Ressource | Source/provenance établie | Contrôle documentaire restant |
|---|---|---|
| Mesh et PBR ARM015 | Export local Meshy du 12.12.2026, dossier Meshes/Swords/Meshy_AI_SM_Longsword_AI_Ready_20261212_texture_fbx : FBX, BC, normale, metallic, roughness ; ORM repackée et variante Blender ARM01501_Poignee16cm conservées | Conserver les justificatifs de création et de licence du compte utilisé, et confirmer les droits de diffusion selon les conditions applicables à la génération. |
| Masques et progression | Relief et UV de l'arme conservés ; masques produits localement dans ARM015.03, gravure neutre | Aucun média tiers supplémentaire introduit par ce jalon. |
| Icône | Ressource native T_Weapon_LongSword_01 ; icône existante conservée et expertisée en ARM015.04 | Compléter la provenance de l'image source si elle n'est pas déjà archivée par le propriétaire. |
| SFX | [Manifeste ElevenLabs SFX01](../ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.md) et son CSV des exports ; 28 ressources natives existantes, dont quatre impacts Generic partagés (provenance précise à compléter si non retrouvée dans les sources de production) | Vérifier les justificatifs de création et les conditions/licences applicables aux sons effectivement utilisés avant diffusion commerciale. |
| VFX et matériaux partagés | Système Niagara et master existants du projet, sans création ni import supplémentaire lors de la clôture | Vérifier les éventuels droits tiers dans le contrôle transversal de diffusion du projet. |

Les sources Meshy et textures sont présentes sur le poste local ; les fichiers d'import source hors Git restent protégés et ne sont pas dupliqués. La fiche distingue le rendu artistique définitif, accepté, de l'autorisation de redistribution : aucun justificatif d'abonnement ou de licence commerciale n'a été vérifié lors de cette clôture. Conformément à la confirmation expresse du propriétaire, la vérification des droits avant une éventuelle diffusion commerciale est un contrôle distinct et ne bloque pas l'acceptation artistique du prototype. Ne pas présenter la licence comme acquise sans preuve.

### Registre et conservation

Documentation = Validated pour le dossier artistique consolidé ; Decision = Accepted, les neuf autres domaines et les cinq niveaux restent Validated. Le manifeste de production comporte 22 actifs et correspond exactement aux 22 identités du registre ; ARM014 et ARM015 forment désormais les deux acceptations artistiques globales (2/22). Les 20 autres décisions ne changent pas. L'écart historique des chemins de définition du manifeste reste signalé en §01 et ne justifie pas de migration dans ce jalon.

Avant clôture, 69 empreintes des ressources, du code de test et de la carte protégés lors d'ARM015.07 concordent encore ; le 70e fichier (registre) ne change que pour cette décision documentaire. Les sept sauvegardes présentes au début de la clôture sont préservées ; les trois suppressions locales de pièges et L_Dungeon restent hors commit. Aucun code ni package Unreal modifié, aucune réimportation, aucun nouveau worktree ou projet temporaire ; les preuves uniques et scripts reproductibles des recettes précédentes demeurent hors Git sous Saved/DevTemp/ARM015*, les planches de référence sont conservées dans le dépôt. Aucune suppression de source utilisateur.

**ARM015.01 à ARM015.08 : cycle artistique achevé.** ARM015 peut servir, avec ARM014, de référence pour le traitement des autres armes. Chaque nouvelle arme conserve sa géométrie propre, ses profils et sa recette individuelle ; aucune duplication automatique des proportions, masques ou choix de prestige.
