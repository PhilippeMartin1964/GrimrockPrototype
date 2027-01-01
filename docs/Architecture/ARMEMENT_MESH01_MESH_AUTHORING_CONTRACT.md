# ARMEMENT-MESH01 — Convention des origines, axes, orientations et sockets

**Version 1.0 — 12.12.2026 — convention de production approuvée par le propriétaire.**  
Projet GrimrockPrototype, Unreal Engine 5.5.4. Base consultée : `7a8d293179a4eef8faefb29b18d4f4bb7944ed9f`. Complément de [SPATIAL-REF01](SPATIAL_REF01_COORDINATE_SYSTEMS.md), limité au référentiel local MESH des armements. Application aux nouveaux meshes et aux révisions individuelles approuvées ; aucun réexport global. ARM015 constitue le premier cas d'application. Ce document ne prouve pas la conformité des 22 meshes existants.

## 1. Repère local du StaticMesh importé

| Axe | Signification dans la pose de référence | Couleur |
|---|---|---|
| X | Largeur : lame, garde, tête de marteau, fer, face du bouclier | Rouge |
| Y | Épaisseur / profondeur | Vert |
| Z | Hauteur / longueur verticale | Bleu |

La face principale d'une lame ou d'un bouclier se situe dans le plan XZ ; sa normale est suivant ±Y. Les axes concernent la géométrie **après import dans Unreal**, et non les axes du monde, de la caméra, du projectile ou du référentiel CONTACT. Pas d'inversion X/Y. La largeur X vaut aussi pour la tête des marteaux, pics et haches. Z+ monte depuis la base de référence. Les proportions et dimensions sont exprimées en cm, sans fixer une taille universelle.

Pour une lame axiale : origine (0,0,0) à la pointe, lame dirigée vers -Z depuis la poignée, pommeau vers +Z. La largeur de la garde suit X, son épaisseur Y. Pour une arme à tête : origine au talon du manche, tête vers +Z. L'origine se trouve sur l'axe fonctionnel de l'arme (axe du manche ou de la lame) au niveau inférieur de la géométrie. Pour un objet sans axe de manche, utiliser le milieu du support inférieur de sa silhouette. Le minimum Z du mesh de référence est 0 à la précision utile de fabrication ; ne pas inclure les collisions, sockets ou ornements séparés dans cette mesure. Une pointe ou un talon asymétrique exige un contrôle de la base réelle, et une exception justifiée dans la fiche si ces contraintes ne peuvent coïncider.

Le choix du côté de présentation des motifs asymétriques (+Y ou -Y) et du signe X de la tête d'un pic, marteau ou hache n'est pas imposé à ce stade : conserver le côté fonctionnel déjà authoré, le relever dans la fiche et ne pas introduire une rotation de 180° arbitraire. Une convention plus fine ne sera fixée que sur un besoin d'attachement, de pose ou d'animation démontré.

## 2. Pose de fabrication par famille

| Famille | ARM actifs concernés | Orientation / origine de référence |
|---|---|---|
| Épées, dagues, stylets, main-gauche | ARM001/002/003/013/014/015 | Pointe en bas, pointe à Z=0 |
| Lance courte | ARM038 | Fer pointé vers -Z, pointe à Z=0 |
| Couteau de jet, javelot, fléchette | ARM054/057/058 | Pointe en bas, pointe à Z=0 |
| Masse, pic de guerre, grande hache | ARM020/025/031 | Tête en haut, talon du manche à Z=0 ; largeur de la tête X |
| Marteaux de guerre (famille future) | Hors des 22 actifs | Même convention que masse/pic ; largeur X, profondeur Y |
| Arcs | ARM045/048 | Plan principal XZ ; branche inférieure à Z=0, origine centrée sur la base, aucune direction de tir déduite du mesh |
| Baguettes, bâton, sceptre | ARM061/062/067/069 | Extrémité active vers +Z, base du manche à Z=0 |
| Orbe | ARM070 | Base/centre inférieur à Z=0, axe vertical conventionnel |
| Boucliers | ARM075/081 | Face dans XZ, centre du bord inférieur à Z=0 ; bombement en Y |

La liste est une affectation de règles par famille au manifeste actuel, non une nouvelle autorité de membership. Une arme future suit la famille adaptée à sa géométrie réelle. Une arme à une main reste à une main, même si son nom ou sa silhouette évoque une autre catégorie. Les règles de main, poids, portée et dégâts restent celles du catalogue canonique.

## 3. Origine, prise, masse et points fonctionnels

L'origine MESH est un repère de fabrication. Ce n'est ni l'origine ITEM de l'acteur physique, ni le point d'attache HAND, ni le centre de masse Chaos, ni le point d'impact CONTACT. Aucune déduction automatique de ces repères depuis la base Z=0. Une pose debout est une pose d'authoring, pas l'obligation de déposer les objets debout dans le donjon.

| Nom | Sémantique et condition |
|---|---|
| `Motion_Grip` | Socket existant reconnu par `GridAttackPresentationMotion::GripSocketName()`. Position au centre de la prise principale réelle, repérée dans le mesh. Utilisé comme pivot du mouvement lorsqu'il est résolu. Ne pas le présenter comme une attache universelle de main déjà implémentée. |
| `FX_BladeTip` | Nom existant du socket de pointe ARM014. Position à l'extrémité réelle de la lame ; à réutiliser si un effet attaché le demande. Pour une lame axiale conforme, coïncide normalement avec l'origine. |
| Prise secondaire / point de frappe / émission magique | À spécifier si un usage réel l'exige. Aucun nouveau nom de socket imposé ni faux raccordement pour les armes non concernées. |

Les deux noms existants sont conservés exactement (casse comprise). Un socket requis par un consommateur doit exister, être positionné sur le bon mesh effectivement résolu et posséder une transformation locale adaptée à ce consommateur ; échelle unitaire par défaut. Pour une simple position, rotation identité si appropriée ; ne pas changer l'orientation d'une émission existante sans vérifier sa convention. Après réimport, contrôler les sockets natifs, qui ne suivent pas nécessairement le déplacement des sommets. Pas de socket artificiel obligatoire pour chaque arme ; relever N/A si aucune fonctionnalité ne le consomme. Aucun ajout de main virtuelle, animation ou effet de sillage. Les impacts CONTACT restent indépendants de la pointe de l'arme : normale extérieure +X du repère de contact, pas +X largeur du mesh.

## 4. Pipeline Blender → Unreal

1. Conserver une copie source Blender/FBX et relever l'asset, les slots, matériaux, dimensions, transforms, collisions, sockets et usages existants avant modification. Ne pas écraser une source utile.
2. Corriger les proportions en préservant la silhouette, UV, matériaux et noms de slots autant que possible. Pour un changement de proportions, vérifier étirement des textures et densité UV ; les masques spécifiques doivent rester cohérents. Ne jamais recopier un masque UV d'une autre arme.
3. Orienter la géométrie suivant le plan XZ, largeur X et épaisseur Y, en tenant compte de la conversion d'axes FBX du pipeline existant. Placer le point inférieur de référence à l'origine de l'objet. Dans Blender : régler l'origine au curseur 3D placé au point voulu (Object > Set Origin > Origin to 3D Cursor) ; repositionner ensuite l'objet à (0,0,0) pour l'export si nécessaire. Éviter de confondre déplacement de l'origine et déplacement de la géométrie.
4. Appliquer Rotation & Scale (Ctrl+A) et vérifier le résultat : rotation nulle, échelle unitaire, dimensions physiques cohérentes, pas d'échelle négative ni de déformation. Les transformations des objets multiples/parents doivent être prises en compte ; exporter l'ensemble voulu dans un repère cohérent. Ne pas appliquer Location aveuglément, ce qui peut déplacer le pivot de référence.
5. Exporter en FBX avec les réglages de production qui fonctionnent pour l'asset (unités, conversion d'axes, normales/tangentes et smoothing). Aucun preset chiffré universel nouveau : ne pas imposer une conversion Blender globale ni un Import Uniform Scale arbitraire. Le critère est le résultat mesuré dans UE5.5.4, en cm.
6. Réimporter dans le StaticMesh **existant**, à chemin et identité constants, avec les mêmes slots et réglages de matériau si possible. Contrôler la collision simple/complexe et la génération de collision, les LOD, UV, normales, sockets, transformations et les éventuelles références partagées. Ne pas sauvegarder un résultat incorrect.

Contrôler le mesh natif en vue orthographique (plan XZ et YZ), origine affichée, bounds locaux et dimensions ; ne pas se fier exclusivement à une AABB de composant après rotation. Les labels de vues « Face » et « Profil » de l'atelier peuvent correspondre à des directions caméra différentes : la convention XZ est définie par les axes, pas par le nom du bouton. Aucune exigence de changement de code d'atelier dans ce lot.

## 5. Compensation des poses et vol

Une modification d'origine ou de rotation change le repère de tous les points locaux, notamment sockets, collisions et ornements. Si la seule modification est un changement rigide de coordonnées (même géométrie), soit R l'ancien-vers-nouveau repère des sommets, tel que p_new = R(p_old) ; alors la pose visuelle doit satisfaire T_new(p_new) = T_old(p_old), donc T_new = T_old composé avec R inverse. C'est une relation fonctionnelle, pas un ordre de multiplication FTransform à recopier sans tenir compte de la convention Unreal. Pour une modification de proportions, cette compensation rigide ne suffit pas : refaire la recette. Pas de double compensation via le mesh et un transform supplémentaire.

- Monde/éditeur : le seul catalogue visuel canonique porte WorldTransform, exposé en WorldVisualTransform. Contrôler pose Sol, Décor, ramassage/dépose, collisions, et ornements éventuels. Ne pas modifier la position logique de cellule pour corriger un repère de mesh. Préserver les placements existants valides.
- Équipé : relever le mesh résolu (EquippedMesh ou WorldMesh selon la résolution canonique), son attache et les sockets réellement consommés. Pas d'hypothèse que WorldVisualTransform soit appliqué de manière identique en main.
- Projectile directionnel : la pointe d'un mesh conforme de jet est -Z. Dans `FGridProjectileAppearance.MeshForwardAxis`, choisir `EGridProjectileForwardAxis::NegativeZ` pour ce mesh si ce mode l'exige. Le système existant aligne la pointe sur +X du référentiel de vol pour Stable. Si un ProjectileMesh distinct est utilisé, relever **son** axe réel. Pour Spin/Tumble, contrôler RelativeRotation et axes d'animation déjà authorés : ne pas imposer Stable ni modifier les règles balistiques, collision ou récupération. Les munitions N0 et projectiles de sorts/monstres restent hors migration automatique. Voir [PROJECTILE-FRAME01](../Design/PROJECTILE_FRAME01_GEOMETRY_COLLISION_CONTRACT.md) et [norme canonique](ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md) pour les autorités courantes.
- CONTACT : aucun changement de convention ; ne pas convertir un offset CONTACT en coordonnées de mesh.

## 6. Recette de chaque arme et publication

Une arme à la fois, sans refonte globale. Avant modification, établir les usages natifs et capturer les poses de référence. Après réimport :

- [ ] Dimensions XYZ locales relevées en cm ; X largeur, Y épaisseur, Z hauteur, origine de référence correcte, proportions cohérentes avec la main autorisée.
- [ ] Deux faces, normals/tangentes, UV, textures/slots, collisions et LOD acceptés ; aucune ressource partagée altérée involontairement.
- [ ] Sockets nécessaires, transforms, mesh monde/équipé et ornements corrects ; aucune prise ou émission déplacée.
- [ ] Examen et Sol/Décor : cadrage, support, placement et ramassage/dépose corrects ; Main si applicable.
- [ ] Vol si applicable : orientation réelle, impact/arrêt, récupération et absence de régression dans les quatre directions ; sinon N/A.
- [ ] Présentation en jeu : absence de clipping, effet attaché et CONTACT corrects si applicables ; aucun changement de comportement mécanique.

Documenter valeurs avant/après, preuves et exceptions dans la fiche ARMXXX suivant [DESIGN01](../Design/Armement/ARMEMENT_DESIGN01_FICHE_MAITRESSE.md), puis renseigner Geometry/Placement/Contexts et autres domaines réellement recettés dans WeaponArtisticProgress.csv. Une recette partielle ne valide pas globalement un domaine non vérifié. L'acceptation globale reste une décision explicite du propriétaire. Les tests existants et la recette visuelle locale couvrent les conséquences d'une modification native ; pas de nouveau test, commandlet ou outil sans besoin constaté. Publier uniquement les fichiers concernés après validation (un lot cohérent, un commit, master). Ne pas inclure les modifications locales de L_Dungeon.umap. Aucune modification de sauvegarde.

## 7. Application immédiate : ARM015

Recette ARM015.01 du 12.12.2026 : **4/6**, silhouette distincte, deux faces, base PBR N1 et placement actuel Sol/Décor satisfaisants ; proportions et conservation du mesh refusées (ressemble à une épée à deux mains). Le propriétaire corrige le mesh. Dimensions et poids non relevés. Après réimport, relever X/Y/Z et origine, vérifier la prise à une main, refaire la recette de géométrie et de placement, puis reprendre ARM015.02. Ne pas reprendre d'office la longueur de 90 cm d'ARM014 ni son socket à Z=77 cm : ce sont des valeurs historiques propres à ce mesh.

ARM014 reste accepté ; sa pointe Z=0 et son orientation verticale sont documentées. La conformité exacte de ses axes X/Y et du côté des motifs ne sera pas déclarée sans mesure. Aucune réouverture ou réimportation d'ARM014 en raison du présent document. Les 21 autres armes sont normalisées progressivement si une correction est nécessaire, pas par un lot de migration systématique.

**Périmètre de livraison :** documentation normative, liens vers SPATIAL-REF01 et DESIGN01, recette et observation ARM015 dans sa fiche et son suivi. Aucun code C++, asset natif, changement de manifeste, configuration runtime, nouvel outil ou recours à Codex.

**Suite du 01.01.2027 :** ARM015.01 est accepté 8/8 par le propriétaire après révision native : 25,00 × 3,28 × 118,09 cm, prise 16 cm, quatre convexes simples, UV et références de matériau conservés. La recette de placement Sol/Décor et de dépôt/ramassage en PIE est acquise dans ce périmètre. Voir la [clôture ARM015.01](../Design/Armement/ARM015_Epee_Longue.md#01012027--arm01501--clôture-de-la-recette-géométrique). Le prochain jalon est ARM015.02 (PBR) ; aucune nouvelle norme dimensionnelle ni reproduction systématique de cette épée.
