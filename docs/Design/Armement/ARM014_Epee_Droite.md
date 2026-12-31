# ARM014 — Épée droite

> Depuis LEVEL05.4, la progression de l’épée droite utilise les finitions N1–N5. Les trois réglages en service sont `BladeRoughnessDeltaN5`, `EngravingHighlightN5` et `EngravingGoldAmountN5`. Les recettes datées ci-dessous décrivent les réglages historiques. [Contrat courant](ARMEMENT_LEVEL05_SPECIFICATION.md#17-bascule-level054)

## INSPECTION02.3B — Premier choix artistique (27.11.2026)

Base technique et recette utilisateur : `34e4afdf25b6178bbc43a90606502456092f3212`. Atelier et comparateur acceptés. Cette fiche est ouverte conformément à [DESIGN01](ARMEMENT_DESIGN01_FICHE_MAITRESSE.md) ; aucun changement d'asset ni de mécanique.

### Identité et ressources vérifiées dans le dépôt

- ItemId `Weapon_StraightSword_01`, ArchetypeId ARM014, fiche `DA_Weapon_StraightSword_01`. MainHand, attaque MeleeOneHand, selon la matrice FX01.
- Ressources présentes : `/Game/GrimrockPrototype/Meshes/Weapons/SM_Weapon_StraightSword_01`, `/Game/GrimrockPrototype/Art/Materials/Instances/Weapons/MI_StraightSword`, textures `Art/Textures/Final/Weapons/StraightSword/T_StraightSword_01_{BC,N,ORM}` et icône `UI/Icons/Weapons/T_Weapon_StraightSword_01`. La présence des fichiers ne prouve pas leur liaison effective, ni les valeurs natives des paramètres.
- Les tests de production `Grimrock.RPG.ARMEMENT.FX01.LevelFinishes` et `Grimrock.Items.Inspection.PresentationParity` vérifient deux épées droites de niveaux 5 et 17 sur le même mesh, des MID indépendants au slot 0, un tint distinct et le retour au matériau de base N1. Le code commun exige RoughnessMultiplier, RoughnessOverride, NormalStrength et BaseColorTint avant application d'une finition. Les noms et nombre de slots, leurs valeurs natives, le parent de MI, les références partagées et la couverture de chaque texture sont encore à confirmer dans l'éditeur natif.

### Premier essai proposé : rugosité uniquement

Conserver N1 tel quel. Isoler un seul canal : amélioration de l'état de surface par réduction progressive de la rugosité, sans modifier couleur, relief, metallic, mesh, gameplay ou effets. Premier essai N2 : multiplicateur de finition 0,85 par rapport à N1 (proposition, pas une valeur approuvée ni une roughness absolue). Observer N1/N2 en A/B synchronisé sous Studio puis Torche et Donjon. Si l'écart est insuffisant, essayer 0,70 comme borne de discussion, sans écrire dans le catalogue partagé. Contrôler si le paramètre affecte également cuir/bois : si le rendu exige une progression de la lame seule, vérifier les slots ou un masque existant avant d'étendre le matériau. Ne pas appliquer globalement un polissage inadapté à la poignée.

La démonstration doit être temporaire et isolée ; ne modifier ni les cinq finitions communes ni les 21 autres armes. L'authoring définitif de la progression fine et des paliers N4/5, N8/9, N12/13, N16/17 dépend du choix artistique et de cette preuve visuelle. Pas de 20 meshes, ni de nouveau catalogue, ni de gravures ou Niagara inventés à ce stade.

**Décision du propriétaire (27.11.2026) :** canal rugosité approuvé pour le premier essai ; valeurs 0,85 et 0,70 non approuvées définitivement. Les valeurs natives précises et le résultat GPU ne sont pas accessibles à distance par GitHub. Les relever à travers l'atelier ou les outils natifs existants avant modification définitive.

Sources : `docs/Design/ARMEMENT_FX01_ACTIVE22_CUE_MATRIX.csv`, `docs/Design/ARMEMENT_FX01_AUDIO_VFX_PROGRESSION_N1_N20.md`, `Source/GrimrockPrototype/Private/Runtime/Inspection/GridItemMeshPresentation.cpp`, tests cités ci-dessus. La fiche reste ouverte ; toutes les autres rubriques DESIGN01 seront renseignées au fur et à mesure des décisions et recettes, pas au moyen de valeurs inventées.


### Historique 02.3B — essai de rugosité (retiré)

**Recette du propriétaire : refus artistique.** Différence insuffisamment visible. Validations Windows du SHA `3064ce94f5dc6526de0c2d45761dd55657a8c94a` SUCCESS. Les commandes et le test spécifiques de rugosité sont remplacés ; le mécanisme commun de finition est conservé.

L'atelier propose uniquement pour ARM014 deux essais temporaires (× 0,85 et × 0,70), avec A=N1 canonique et B=N2 résolu, puis copie de la finition N1 et multiplication de sa rugosité dans la projection B. L'essai réutilise le présentateur commun et ses MID indépendants, sans écriture d'asset, sans modifier les règles de résolution ou le catalogue. Les autres propriétés visuelles du premier niveau restent la référence ; les données mécaniques N2 ne sont pas modifiées. Les deux paramètres de rugosité existants sont multipliés suivant le contrat commun, pas remplacés par une roughness absolue. Le retour au rendu canonique, changement de niveau ou objet, actualisation des assets et fermeture de B annulent l'essai. Contextes Examen, Sol et Décor ; les trois éclairages restent disponibles. Les autres contextes annulent l'essai.

Le panneau affiche les valeurs natives/effectives des slots, leur source et parent, et le nombre de slots dynamiques en essai. Le pilote ne garantit aucune séparation lame/poignée : inspecter le matériau natif, les textures et les références partagées avant toute écriture définitive. Une variation sur la poignée ou une différence imperceptible bloque l'authoring permanent. Aucun masquage ni retouche de texture n'est ajouté arbitrairement.

Test `Grimrock.Editor.Items.Inspection.ARM014RoughnessTrial` : vrai mesh ARM014, comparaison des valeurs MID, indépendance, données mécaniques ciblées, retour au matériau canonique et garde sur l'identité/niveau. Validation Windows du commit requis ; aucune preuve de rendu GPU à ce stade.

**Recette historique (refusée) :** sélectionner ARM014, cliquer Essai × 0,85 ; observer lame et poignée en A/B synchronisé, Studio/Torche/Donjon puis Sol/Décor. Essayer × 0,70 seulement si nécessaire, relever le slot et ses paramètres (et la présence d'un masque éventuel via le matériau natif). Cliquer Rendu canonique et vérifier la restauration. Ne pas authorer N3–20 avant cette recette.


### 02.3B — deuxième essai : contraste de couleur

Deux contrastes francs, temporaires et non approuvés en production : acier clair froid (multiplicateur RGB linéaire 1,25 / 1,45 / 1,65) et bronze chaud (1,25 / 0,72 / 0,32). Alpha 1. Seul BaseColorTint change via les MID existants. Essais globaux de lisibilité, pas une décision que N2 sera bronze. N1, catalogues, autres armes, assets et runtime inchangés. Test `Grimrock.Editor.Items.Inspection.ARM014ColorTrial` ; validation Windows requise.

**Direction proposée, non approuvée :** évolution localisée de matière et d'ornementation ; motif visible évoluant à chaque niveau, accent aux frontières Brut/Soigné/Gravé/Magistral/Mythique. Exemple : nettoyage/contraste et détail de garde N1–4 ; filets métalliques N5–8 ; gravures non émissives N9–12 ; incrustations N13–16 ; composition élaborée N17–20. Une texture masque UV à seuils authorés pourrait éviter vingt jeux de textures si les UV et matériaux le permettent. Vérifier découpage lame/garde/poignée avant authoring ; ne pas modifier le master partagé sans preuve du besoin. Aucun choix définitif de couleur ou motif. Le bronze global n'est qu'une borne de contraste.


### 02.3B.3A — socle de prévisualisation d'un ornement solide

Le fil artistique séparé définit les cibles avant production. Le lot technique réutilise OrnamentMesh et OrnamentTransform du catalogue visuel, et ajoute OrnamentMinimumItemLevel (0 = désactivé par défaut ; 1–20 = seuil explicite). Le résolveur expose l'ornement effectif sans toucher aux données physiques. Le preview affiche un enfant statique non collisionnant, avec son matériau natif et son transform local au mesh monde ; cadrage et support de décor incluent les bounds combinés. La projection Main/Vol n'active pas un ornement monde non authoré pour ces rôles. Aucun asset n'est édité, et aucun ornement de production n'est créé. Le test `Grimrock.Items.Inspection.OrnamentPreview` utilise un mesh existant comme fixture technique, pas comme choix artistique. Le raccordement au pickup/runtime et le support de plusieurs ornements sont différés jusqu'à preuve native et besoins des images cibles. Ne pas activer le seuil dans un asset de production avant la parité runtime. Les essais de couleur restent disponibles, en attente de recette artistique. Validation Windows requise.

### CLEAN01.6 — retrait du pilote couleur temporaire

Les deux essais non approuvés sont retirés de l'atelier : boutons, projection N2 expérimentale, état de teinte, réinitialisations, sélection initiale forcée ARM014 et test spécifique. Les valeurs historiques ci-dessus restent documentées comme propositions, pas comme choix artistiques. La comparaison canonique A/B, les niveaux, les contextes, la lecture des matériaux effectifs et le présentateur de finition commun restent disponibles. Aucun changement de matériau, mesh, catalogue ou ressource native. Le socle d'ornementation générique est conservé sans activation supplémentaire : les champs OrnamentMesh et OrnamentTransform précèdent le pilote, le contrat d'inspection prévoit les ornements, et le seuil nouvellement introduit est désactivé par défaut. Pas de retrait de schéma sans preuve native d'inutilité ; pas d'extension avant choix artistique et parité des rôles physiques. La suite artistique demeure à décider après clôture du nettoyage.

### Reprise après EXAMINATION-UI01 (01.12.2026)

Le propriétaire clôt la recette PIE 13/13 sur `d182cc6661f87914999bac8f9ceb2a0be87fc1be`, quatre statuts Windows success, et demande la reprise d'ARMEMENT-INSPECTION02.3B. Le canal Roughness reste le premier canal historiquement approuvé à explorer ; les deux coefficients globaux précédents ont été refusés artistiquement. Aucun coefficient définitif n'est approuvé. Avant une nouvelle proposition, exploiter la lecture des slots et paramètres effectifs déjà disponible dans l'atelier, vérifier sur le matériau natif l'entrée ORM et la séparation éventuelle lame/poignée. Ne pas réintroduire le pilote temporaire supprimé ni modifier les finitions communes sans preuve. L'objectif est un contraste réellement perceptible, localisé si nécessaire, avec invariance N1 et des autres armes ; la production N2–N20 reste conditionnée à la recette artistique.

### 02.3B — relevé natif et choix de la voie d'authoring (03.12.2026)

Base `28c77f2827b33995ec13863c8dbdd648b0324a25` : SilentTask et LocalAuto SUCCESS observés. ITEM-EXAMINATION-UI01 clos pour son périmètre visuel, traduction générale reportée. Trois captures du propriétaire (Static Mesh Editor, Material Instance Editor, Texture Editor) apportent les preuves suivantes ; elles ne constituent pas une recette GPU de progression.

- `SM_Weapon_StraightSword_01` : LOD0, 30 493 triangles, 20 289 sommets, un canal UV, dimensions approximatives 22 × 7 × 90 cm, un seul slot `Material_001` et une seule section LOD0, matériau `MI_StraightSword`. Lame, garde, poignée et pommeau ne sont pas distinguables par les slots existants. La lame et la garde portent déjà des motifs décoratifs ; ne pas les effacer ni inventer une épée différente pour N1.
- `MI_StraightSword` : parent `M_GrimrockSurface_Master` ; les trois paramètres de texture sont renseignés avec BC, N et ORM de StraightSword. UseNormalTexture et UseORMTexture actifs, UseRoughnessOverride, UseMetallicOverride et UseEmissive inactifs ; NormalStrength, AO_Strength, RoughnessMultiplier, MetallicMultiplier à 1,0. UV tiling 1/1 et offset 0/0. Les valeurs d'override masquées et la topologie exacte du graphe ne sont pas attestées.
- `T_StraightSword_01_ORM` : 2048 × 2048, DXT1 affiché, sans alpha source, compression Masks (no sRGB), sRGB désactivé. Atlas très fragmenté. Les zones magenta et jaunes suggèrent des niveaux de métallicité différents dans B, selon la convention ORM du projet ; la correspondance avec chaque partie de l'épée doit être vérifiée sur le mesh. Ne pas confondre un masque de métallicité avec un masque de lame, ni utiliser le canal AO ou roughness comme identifiant arbitraire de zone.
- Avertissement visible : ORMTexture samples ... as Color. Vérifier le Sampler Type et les textures par défaut dans le graphe parent natif ; ne pas changer le master partagé ni activer de correction globale sans analyse des références et validation. L'avertissement seul n'établit pas la cause du refus artistique antérieur.

**Choix technique proposé pour le pilote :** conserver le mesh, UV0, les textures et le matériau de référence N1. Privilégier un masque de zones UV authoré à partir de la géométrie réelle, et non une sélection à main levée des îlots sur une capture. Premier canal : rugosité de la lame uniquement, en conservant la rugosité d'origine de la garde, de la poignée et du pommeau. Le canal B ORM est une aide éventuelle pour exclure les surfaces non métalliques, mais il ne sépare pas à lui seul deux zones métalliques. Comparer sous les trois éclairages existants. Si la rugosité isolée reste imperceptible, passer à un contraste local du tranchant ou des gravures existantes, sans rétablir les essais globaux retirés.

Le masque candidat peut utiliser RGB pour lame, garde/pommeau, poignée, sans présumer de l'absence de chevauchements UV. Conserver des marges de texture et contrôler les mips, les coutures et les deux faces. Les gravures/tranchant pourront recevoir un masque dédié uniquement si nécessaire. Une séparation physique en plusieurs slots exigerait de réauthorer les sections du mesh ; elle n'est pas retenue pour le premier essai. Une variante de matériau ciblée ou une fonction réutilisable avec activation neutre par défaut sera évaluée après preuve du masque. Ne pas modifier les autres armes ni les cinq finitions partagées. Aucun nouveau champ persistant ou code spécifique ARM014 avant démonstration d'un besoin.

**Porte native suivante :** disposer du mesh de référence exporté avec UV0 (FBX natif, ou OBJ avec coordonnées UV issu de la même géométrie) et des textures BC/N/ORM originales sans perte si disponibles. Les captures compressées du Texture Editor ne constituent pas des textures d'authoring. Contrôler l'orientation, les îlots et les correspondances sur les deux faces avant de fabriquer le masque ; ne pas réimporter ou sauvegarder les assets de production à cette étape. Une preuve A/B N1/N2 localisée devra précéder toute définition des 19 transitions. Les lots 02.4A et 02.4B restent distincts et seront abordés après le pilote.

### 02.3B — masque de zones calculé sur le FBX de référence (03.12.2026)

Base `0ca6ee0a6af84c3cbe0ecca70c9d57f2c5b77125` : SilentTask et LocalAuto SUCCESS observés. Le propriétaire a fourni le FBX et les trois textures BC/N/ORM. Le FBX binaire 7400 contient une géométrie triangulée (30 493 triangles, 15 254 points de contrôle géométriques, 20 289 entrées UV, un canal UV, ByPolygonVertex/IndexToDirect). Les dimensions locales (0,226 × 0,074 × 0,900 avant facteur d'échelle 100) et le nombre de triangles correspondent au relevé natif. Les textures reçues sont des WebP 2048² ; elles servent au contrôle visuel et non à la génération des coordonnées ou des valeurs du masque.

Le fichier externe livré au propriétaire `T_StraightSword_01_ProgressionMask.png` (2048² RGB 8 bits, sans perte) est calculé par rasterisation barycentrique de tous les triangles dans l'UV0, avec pondération spatiale des trois zones sur la géométrie réelle : R lame, G garde/pommeau/bagues, B poignée. Les limites sont volontairement conservatrices au talon de lame : sur l'axe local Z du FBX (pointe 0, sommet du pommeau 0,9), R=1 jusqu'à 0,642 puis smoothstep décroissant jusqu'à 0,657 ; B=smoothstep(0,718,0,725,Z) × (1−smoothstep(0,819,0,827,Z)) ; G=1−R−B. Marge par propagation du texel couvert le plus proche jusqu'à 12 pixels, noir ailleurs. Les frontières sont des choix techniques de départ, pas une segmentation de sous-mesh ni une approbation artistique.

Contrôles externes : 2 638 929 centres de texels couverts (62,917 %), aucun centre couvert par plusieurs triangles et aucun conflit de zone détecté à cette résolution, 1 189 062 texels de marge ; vérification par reprojection orthographique face/dos avec z-buffer sur les UV réels. La planche `ARM014_Controle_Masque.png` montre BC et masque sur les deux faces. L'absence de conflits mesurés n'exclut pas le bleeding aux mips, ni un problème de compression ou de frontières. Aucun rendu Unreal GPU n'est revendiqué.

Empreintes SHA-256 des fichiers externes :
- FBX source : `b56aeff184ae78a3640803660e1be2eacdc1be1dcf94adc997e97afd16435cf4`
- PNG masque : `d28e8d0e8c4ec8f6832c210c572bf3ab4245be33a6dbd4217247a425f6f4f817`

**Porte native suivante :** importer le PNG dans `/Game/GrimrockPrototype/Art/Textures/Final/Weapons/StraightSword/` en Masks (no sRGB), vérifier les trois canaux, puis contrôler sa projection sur le vrai mesh dans un matériau de travail non assigné au mesh de production. Pour le pilote, seul R pilote la rugosité : lerp(Roughness originale, clamp(Roughness originale + Blade_RoughnessDelta, 0, 1), Mask.R). Delta=0 est neutre ; une valeur négative est un essai de polissage à observer, pas une valeur N2 approuvée. Les autres entrées PBR doivent rester inchangées. Une instance enfant du master actuel ne suffit pas à ajouter un nouveau graphe ; décider de l'extension matérielle réutilisable après validation native, sans changer le master partagé à l'aveugle ni réintroduire de boutons pilotes C++. Le PNG n'est pas encore un asset UE ni versionné dans le dépôt. Aucune modification du mesh, des textures sources, du catalogue, des mécaniques ou des WBP. La recette A/B N1/N2 et la validation Windows du futur lot natif restent à faire.

### 02.3B.3 / 02.3B.4 — preuve native et raccordement optionnel (03.12.2026)

Recette propriétaire 9/9 : masque linéaire, compilation, delta 0 identique, -0,10 limité à la lame, -0,20 perceptible, -0,30 acceptable, garde/poignée intactes, deux faces sans démarcation, ressources originales préservées. Les trois assets natifs ont été publiés sur [ab24686b](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/ab24686b7ee9dcbcee90162aabe682c4091ec4bb) ; SilentTask et LocalAuto SUCCESS observés sur ce SHA. L_MainMenu reste une modification locale indépendante.

Le profil visuel accepte trois champs optionnels : ProgressionMaterial, ProgressionMaterialSlot et BladeRoughnessDeltaN20 (scalaire final, N1=0, limites [-0,5;+0,5]). La résolution centrale conserve FinishId des bandes mais neutralise leurs multiplicateurs globaux pour le seul profil opt-in. Le présentateur commun conserve le matériau du mesh pour un delta nul, sinon utilise un MID indépendant du matériau de progression sur le slot nommé ; un override externe n'est pas écrasé. Aucune donnée mécanique, sauvegarde, géométrie ou autre arme modifiée. L'inspecteur lit la valeur résolue et le paramètre réel. Les champs par défaut préservent toutes les armes actuelles. Les tests contrôlent le vrai matériau publié, les entrées invalides, la résolution 20 niveaux, les MID, les changements intra-bande et la restauration ; les anciens tests de production conservent leur chemin de teinte tant que le profil n'est pas activé. Le raccordement initial 6662217f a obtenu SilentTask, LocalAuto, InspectionGPU et InspectionPIE SUCCESS. Le tableau initial a ensuite été supprimé à la demande du propriétaire avant publication de l'authoring natif : une progression linéaire suffit, avec delta(N) = BladeRoughnessDeltaN20 × (N−1)/19. Aucun tableau, palier artificiel ni courbe à authorer. La simplification doit à son tour passer les validations Windows.

**Authoring natif suivant (après validation C++) :** dans DA_WeaponVisualCatalogue, profil VIS_StraightSword_01 uniquement : MI_StraightSword_Progression, slot Material_001, BladeRoughnessDeltaN20 = -0,300 (candidat, pas moyen constant -0,01578947). Ne pas modifier LevelFinishIds ni les cinq Finishes partagées. Aucun authoring n'est prétendu dans ce lot source. Vérifier ensuite A/B N1/N2, N4/N5, N1/N20 et les 19 transitions dans les éclairages de référence ; la recette 9/9 ne garantit pas que chaque petit incrément soit perceptible. Si nécessaire, enrichir le contraste local des motifs existants avant d'accepter N1–N20. Pas de nouvelle campagne de nettoyage ni de laboratoire audiovisuel avant cette preuve.

### 02.3B.5 — recette du canal rugosité et correction de précision (03.12.2026)

Recette propriétaire 11/11 déclarée : propriétés et progression disponibles, delta effectif affiché, N1 intact, N1/N2 perceptible en comparaison directe (réserve : différence fine), N4/N5 perceptible, N1/N10 et N1/N20 satisfaisants, garde/poignée inchangées, retour N20/N1 et autre arme conformes. L'acceptation concerne ce premier canal, pas la clôture artistique des 19 transitions sous tous les éclairages. Le formulaire de recette antérieur mentionnait encore un tableau : le contrat courant reste le scalaire N20 et la formule linéaire. La valeur exacte saisie localement et le package natif modifié ne sont pas encore vérifiés dans GitHub.

Le SHA 2ba0f8b3 a SilentTask SUCCESS et LocalAuto FAILURE, unique test Grimrock.Items.Inspection.LevelFinish selon le rapport public. Les assertions détaillées restent privées. Une reproduction externe IEEE-754 binary32 des deux expressions comparées et des différences consécutives montre des écarts maximaux de 2,98e-8 et 2,43e-8, dépassant une tolérance de 1e-8. Correction ciblée des deux assertions : tolérance explicite 1e-7, diagnostics par niveau, bornes N1/N20 et déterminisme toujours exacts. Aucun changement du calcul runtime ni des assets. La cause précise dans le journal UE et le succès du correctif restent à confirmer par la validation Windows.

Suite artistique proposée, non authorée : valoriser les gravures existantes (contraste local et éventuellement relief) puis garde/pommeau et poignée avec les canaux G/B du masque déjà accepté. Pas de teinte globale, de nouveau mesh ni de tableau par niveau. Chaque canal supplémentaire doit être validé visuellement avant raccordement ; privilégier un scalaire final et une interpolation commune, neutres par défaut. Le premier canal doit être publié dans le catalogue après validation du correctif, sans incorporer L_MainMenu par défaut.

### 02.3B.6 — gravures : preuve native et raccordement (03.12.2026)

Le catalogue de rugosité seul, publié sur 1d3f8e09, a obtenu SilentTask et LocalAuto SUCCESS. Le masque T_StraightSword_01_EngravingMask, calculé à partir du FBX et des textures de référence, sélectionne les filets clairs des motifs de lame (129 829 texels sélectionnés, contrôle des deux faces, marge UV 12 px ; pas une segmentation exhaustive des creux). Recette propriétaire 9/9 : import et compilation, neutralité à 1,0, accentuation à 1,25, satisfaction à 1,50, crédibilité à 1,75, zones hors gravures intactes, rugosité fonctionnelle, deux faces satisfaisantes. Le masque, le master de progression et son MI ont été publiés ensemble sur 789d0e5e.

Le matériau natif applique BaseColor_originale × lerp(1, EngravingHighlight, masque.R), sans modifier les autres entrées PBR. Le profil visuel ajoute seulement EngravingHighlightN20 (défaut 1, limites [1;2], 1,75 candidat ARM014). Le resolver commun calcule alpha=(N−1)/19, delta de rugosité existant et lerp(1, EngravingHighlightN20, alpha). Le présentateur crée un MID si au moins un canal est non neutre, vérifie l'existence des paramètres actifs et force les valeurs neutres des paramètres présents mais inactifs. N1 conserve le matériau original ; pas de tableau, pas de nouveau catalogue, pas de mutation d'asset ou de mécanique. L'inspecteur affiche les valeurs effectives. Les tests couvrent les deux canaux seuls et combinés, bornes, isolation, parité et restauration. La valeur 1,75 reste une décision de départ issue de la recette de matériau, pas une recette des 19 transitions. Authoring du scalaire dans VIS_StraightSword_01 après validation Windows du code, avec conservation du delta de rugosité déjà publié. Relief des gravures à expérimenter seulement si utile ; aucun paramètre de normales supplémentaire à ce stade.

### 06.12.2026 — recette combinée et dorure, suspension pour LEVEL05

Recette propriétaire de progression combinée 7/7 : N1 intact, N1/N2 perceptible, N1/N10 et N1/N20 satisfaisants, deux paramètres affichés, restauration N1 et autres armes conformes. Catalogue 6f3d6b0c : SilentTask et LocalAuto SUCCESS. Dorure des gravures : recette du matériau 10/10, y compris neutralité 0, nuances 0,25/0,50/0,75/1,0, crédibilité métallique, acier hors masque, deux faces et conservation des deux canaux. Valeur finale choisie 1,0. Les assets natifs de dorure ne sont pas publiés au SHA de base et le C++ n'est pas raccordé. Préserver les modifications locales du propriétaire. Décision : passer à cinq niveaux physiques indépendants de la rareté, uniques conservés. Suspendre les extensions artistiques ; reprendre sur N1–N5 conformément à [ARMEMENT-LEVEL05](ARMEMENT_LEVEL05_SPECIFICATION.md), sans perdre les preuves et ressources existantes.

### 06.12.2026 — INSPECTION02.3B.7 : raccordement de la dorure sur N1–N5

La bascule LEVEL05.4 `e21a5b49` est publiée, SilentTask, LocalAuto, InspectionGPU et InspectionPIE SUCCESS. Le parent `d2c23dd0` contient les deux matériaux ARM014 authorés par le propriétaire ; la carte L_MainMenu n'est pas modifiée par ce lot. Reprise du pilote : ajout de l'unique endpoint `EngravingGoldAmountN5` au profil visuel, borné [0;1] et neutre par défaut, résolution `EngravingGoldAmount = endpoint * GridItemLevel::Progress(N)` dans le catalogue et application par le présentateur commun. MID indépendant, N1 sans MID, neutralisation explicite des canaux inactifs et préservation des overrides externes. Le troisième canal participe à l'égalité du finish résolu. L'atelier expose son identifiant technique et la valeur effective, sans modification WBP ou texte joueur. Aucun changement mécanique, rareté, mesh, matériau partagé, SaveGame ou catalogue parallèle.

Les tests existants LevelFinish et Inspection couvrent l'existence et la neutralité du paramètre natif, ses bornes, les cinq valeurs, l'isolation MID, l'activation du canal seul et la parité preview/runtime. Après validation Windows du code, authoring natif restant : dans `DA_WeaponVisualCatalogue`, entrée `VIS_StraightSword_01`, saisir `EngravingGoldAmountN5 = 1.0`, conserver rugosité -0.3 et gravures 1.75, compiler/sauvegarder et publier uniquement l'asset et sa preuve de recette. À ce stade le champ reste 0 dans le catalogue existant. La recette visuelle manuelle des cinq grades combinés reste indispensable, dans Studio/Torche/Donjon et Examiner/runtime. Ne pas générer de nouvel outil ni migrer les parties du prototype.

### 06.12.2026 — recette des cinq finitions acceptée

Le propriétaire valide 9/9 : N1 intact, quatre transitions perceptibles/satisfaisantes, dorure limitée aux gravures sur les deux faces, Studio/Torche/Donjon satisfaisants, restauration N1 et parité Examiner. Il accepte le résultat pour le prototype et reporte les éventuels ajustements futurs. Le raccordement C++ `12e4f1c1` a quatre statuts Windows SUCCESS ; l'endpoint natif est publié sur `103f2684`, SilentTask et LocalAuto SUCCESS. La recette du pilote visuel est close pour le périmètre actuel. Ne pas ouvrir de nouveau canal de garde/pommeau/poignée à ce stade. Le test natif vérifie désormais aussi la valeur N5 gold=1.

## 06.12.2026 — ARM014.04.1 : recette des sons d'attaque dans l'atelier

Base `3bd43c08` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE SUCCESS. Le propriétaire accepte globalement l'atelier, sans recette individuelle exhaustive, et demande une reprise guidée des 22 ARM, une arme et une étape à la fois, en commençant par ARM014. Les finitions N1–N5 sont comprises et restent acquises ; la densité du panneau droit est signalée comme difficulté ergonomique. La phase Examiner 3D est différée pendant cette revue.

Action `Attack_StraightSword_01`, présentation `PRES_ARM014`, événement `Attack` : les quatre variantes Sword_Swing sont écoutées et retenues (4/4 « Conserver »). Réserve artistique du propriétaire : « C'est pas mal. Dans UE5, ces sons sont sous Sword_Swing... pas sûr qu'il ne faille pas encore améliorer. » Acceptation pour le prototype, pas clôture définitive de la qualité audio. Revoir en contexte avec mouvement et impacts ; aucune génération ni substitution de sons décidée.

Prochaine micro-étape : audition isolée des multiplicateurs de pitch sur une seule variante, volume inchangé, retour aux valeurs sources. Les essais locaux ne sont pas des modifications du catalogue. Aucun asset ni code modifié par cette recette documentaire.

### ARM014.04.2 — Pitch d'attaque

Le propriétaire retient 1,00 après comparaison de la variante 1 en écoute isolée (0,90 / 1,00 / 1,10), sans observation supplémentaire. Conserver la plage de pitch native et le volume source ; pas de modification du catalogue ni de fichier audio. Les quatre Sword_Swing restent acceptés pour le prototype, avec réévaluation artistique possible en séquence. Prochaine étape : écoute isolée du canal ImpactHit, sans modifier pitch ni volume, avant les impacts spécifiques par surface. La matrice FX01 constitue une intention artistique et non une preuve des médias actuellement raccordés.

### 07.12.2026 — ARM014.04.3 : reprise des impacts et ergonomie des variantes

Le propriétaire signale un canal ImpactHit non configuré dans sa recette et mentionne des sons ImpactMiss manquants ; le canal exact observé doit être distingué avant tout authoring. Le manifeste [SFX01](../ARMEMENT_SFX01_ELEVENLABS_IMPORT_MANIFEST.md) recense 72 WAV, dont 4 Standard, 4 Fast, 4 Flesh, 4 Metal et 4 Wood ; aucun lot spécifique intitulé ImpactMiss. La documentation [FX01](../ARMEMENT_FX01_AUDIO_VFX_PROGRESSION_N1_N20.md) et le test `Grimrock.RPG.ARMEMENT.FX01.SwordPilot` attestent le contrat courant : Standard au départ, quatre Fast en fin de raté, quatre variantes par surface chair/métal/bois, aucune collision sur raté, un burst Niagara sur réussite. ImpactHit générique peut rester silencieux si surface inconnue ; ne pas confondre ce canal avec les impacts spécialisés. Les sons Fast constituent une solution existante, pas une validation artistique d'un bruitage de raté dédié. Aucun nouveau média ni remplacement décidé.

À la demande du propriétaire, les indices numériques de variantes audio/Niagara sont remplacés par des menus de sélection dans l'atelier : nom réel et chemin dans les entrées, indices natifs préservés, options de séquence issues de la résolution du scénario à l'ouverture, pas de plage artificielle 1–100. Canal isolé : nom courant affiché ; séquences : index courant et noms à l'ouverture du menu. Le moteur de lecture et ses gardes restent inchangés, y compris refus d'un index devenu invalide après changement de scénario. Aucun changement de catalogue ou de runtime. Validation Windows puis contrôle visuel du propriétaire. Prochaine recette : confirmer séparément ImpactMiss et ImpactHit, écouter le raté existant avant décision de produire un souffle de fin de geste dédié.

### ARM014.04.3 — confirmation native des impacts (07.12.2026)

Le propriétaire confirme les quatre Sword_Swing_Fast dans ImpactMiss (présence, qualité finale non explicitement validée) et valide ImpactFlesh, ImpactMetal et ImpactWood. Le sélecteur affiche exactement `PRES_ARM014 / ImpactHit (A:0, V:1)` : zéro son, un Niagara. Les quatre validations Windows de `45526941` sont SUCCESS. La fonction `FGridPlayerAttackPresentationProfile::SelectImpactAudio` choisit d'abord le raté, puis le critique compatible configuré, puis le son de surface configuré, sinon ImpactHitAudio. Le runtime transmet Unknown lorsque le résultat ne correspond pas à un contact exclusivement PV avec définition corporelle connue. Le son générique absent laisse donc un contact réussi sans son d'impact d'arme dans ces cas ; le son de départ et les réactions de cible restent indépendants.

Proposition de production ElevenLabs, non générée ni approuvée : quatre variantes `SFX_Sword_Impact_Generic_01..04`, impact bref et neutre de lame d'acier moyenne sur cible résistante non identifiée, sans matière marquée, sans souffle préalable, voix ni réverbération. Comparer les quatre exports à l'écoute avant import/raccordement au champ ImpactHitAudio du profil PRES_ARM014 dans DA_ActionPresentationCatalogue ; ne pas modifier les canaux de surface ni ARM015 sans décision. Conserver les Fast existants jusqu'à une éventuelle recette en séquence. Aucun média ni catalogue modifié, aucun crédit consommé. Le canal Critical reste à recetter.

### ARM014 — périmètre artistique confirmé et WORKSHOP-UI01 (07.12.2026)

Le propriétaire a produit et raccordé les quatre sons Generic ; `09d40af6` contient les quatre SoundWaves et DA_ActionPresentationCatalogue (également deux packages de niveau indépendants, conservés). Les quatre validations Windows sont SUCCESS. Le propriétaire refuse l'extension des critiques par surface et des attaques lourdes : garder l'architecture actuelle. Critical Flesh uniquement pour ARM014, Metal/Heavy et HeavyAttack en réserve ; Parry/Block/MagicalBlock non applicables à ARM014. Conserver les Fast existants et vérifier en séquence. Terminer par audition Critical, Niagara Attack/ImpactHit/ImpactMiss selon besoin, mouvement, synchronisation et recette jeu. Aucun nouvel événement, champ de catalogue ou mécanique.

WORKSHOP-UI01 : identité toujours visible, détails et essais repliables, sections audio, Niagara, lecture, cible, frappe, mouvement, double frappe, défense et projectile, observations séparées, titres gras et accents par famille. Les mêmes contrôles et leurs valeurs restent en mémoire ; aucun filtrage métier ajouté. Le sélecteur signale les canaux vides et Heavy non raccordé, sans déduire de capacité d'une référence audio. Les sources natives restent visibles. Validation Windows et recette ergonomique propriétaire requises ; pas de modification runtime ni de package natif.

### ARM014.04.4 / 05.1 — Critical Flesh accepté, premier Niagara (07.12.2026)

Le propriétaire valide Critical Flesh. Conserver l'architecture de critique actuelle et les médias de surface déjà acceptés ; aucun nouveau canal ni extension Heavy/Defense. Les sons offensifs sont suffisants pour le prototype, sous réserve de recette en séquence (Fast, Generic, synchronisation et mix). WORKSHOP-UI01 `06ee944a` a les quatre statuts Windows SUCCESS ; la recette ergonomique visuelle reste à confirmer.

Prochain essai natif : `NS_Sword_Attack_01` dans Effects/Weapons, traînée de lame discrète à ruban CPU en espace monde, émetteur attaché à la pointe du mesh équipé via socket réel si disponible (sinon à créer dans l'éditeur natif), émission unique et courte, particules sans vitesse propre ni gravité, disparition progressive. Candidats initiaux, non validés : durée émission 0,18 s, vie particule 0,08 s, 120 particules/s, largeur 2 cm, blanc acier peu opaque. Ajuster d'après le mouvement réel et le rendu ; un ruban immobile peut être invisible en écoute isolée. Raccorder seulement AttackVFX de PRES_ARM014, conserver le contact existant NS_Armament_Contact. Vérifier le mesh équipé et les références du socket avant toute sauvegarde. Aucune création de Niagara ou modification native revendiquée par cette note ; la recette doit se faire dans Unreal et en séquence puis PIE.

### ARM014.05.1 — pivot de frappe et sillage Niagara (07.12.2026)

**Corrections.** Le profil `VIS_StraightSword_01` utilise `SM_Weapon_StraightSword_01` au monde et en main, avec une transformation locale de mesh identité. Le mesh s'étend de Z = 0 à Z = 90 cm. L'origine et `FX_BladeTip` coïncident à la pointe. Dans l'atelier, le Niagara était instancié sur `PreviewMesh`, mais sa position restait à l'origine pendant la rotation. Le socket `Motion_Grip` à (0, 0, 77) cm définit le pivot de frappe. L'évaluation commune compense la translation induite par la rotation autour de ce point et restaure la pose au terme du geste. La géométrie et les placements hors frappe sont conservés.

En jeu, l'attache Niagara recherchait le socket sur la racine de l'acteur, et la synchronisation de repos ne créait un visuel tenu que pour l'équipement lumineux. La présentation réutilise la création d'acteur tenu à partir de l'instance équipée et attache le système au socket du composant mesh. Le visuel temporaire garde les offsets latéral et vertical de la prise existante et place celle-ci au minimum à 1,5 fois la distance origine–prise en profondeur dans le repère d'attache, soit **115,5 cm** pour ARM014 dans le PIE testé. La projection de l'ancienne pose plaçait la pointe derrière le plan caméra. L'acteur temporaire est retiré à la fin du mouvement ou si l'instance cesse d'être équipée dans la main source du personnage sélectionné. La torche et l'éclairage suivent leur chemin de repos.

| Réglage natif | Valeur retenue |
| --- | --- |
| `PRES_ARM014` | `Swing`, `bAnimateHeldItem = true`, mouvement **0,40 s**, impact **0,16 s**, récupération **0,18 s**, translation **(0, 0, 0) cm**, rotation de crête **Pitch 0°, Yaw 0°, Roll 45°** |
| `AttackVFX` | `NS_Sword_Attack_01` attaché à `FX_BladeTip`, offsets nuls, échelle **(1, 1, 1)** |
| `NE_BladeTrail` | CPU, espace monde, une émission de **0,18 s**, **120 particules/s**, vie **0,08 s**, largeur **2 cm**, matériau `DefaultRibbonMaterial`, alpha initial **0,45** multiplié par une courbe de **1 à 0** selon l'âge normalisé |

**Périmètre et non-régression.** La comparaison des packages natifs avec le parent `e2cd0b19` confirme que, sur **17 présentations**, seule `PRES_ARM014` change. Le diff porte sur le style, l'activation, la durée, le Roll et `AttackVFX`. Les champs audio, les autres VFX et la table de défense sont identiques. Le relevé des assets ne trouve `Motion_Grip` que sur le mesh ARM014 et le catalogue ne nomme un socket d'attaque que pour `PRES_ARM014`. Sans prise, le pivot local vaut zéro et l'animation conserve ses transformations précédentes. Un visuel temporaire demande une animation active, un Niagara d'attaque attaché valide, les deux sockets et l'identité de l'instance réellement équipée. Sans ce profil Niagara, l'émission conserve son ordre d'origine par rapport au démarrage du mouvement. Les chemins de lancement des projectiles et les attaches d'attaque sans socket restent ceux du parent.

**Validation technique.** UE 5.5.4 **Development Editor** et **Shipping** compilés. La recette locale d'origine compte **34 tests réussis** dans Automation (**19** Inspection/atelier, **8** MON11 Presentation, **7** FX01). Le test réussi `FX01.ProjectilePresentation` journalise `NoValidDropCell` sur sa fixture de flèche. L'exécution Automation avec `-NullRHI`, la compilation Niagara, l'instanciation et le rendu D3D12 ont été contrôlés séparément. La clôture a recompilé les deux cibles et rejoué les 34 tests, avec les deux tests supplémentaires `CanonicalEquippedLightReaders` et `TorchRuntimeAndHeldVisual`. Bilan **36 succès**, avec le même avertissement de projectile et aucun échec.

**Preuves D3D12.** Dans `EditorPreview`, « Simuler / rejouer la frappe » déplace la pointe de **58,92 cm** et conserve la prise fixe. Le Sim Cache confirme des positions distinctes, jusqu'à **10 particules** vivantes, une largeur de **2 cm** et l'extinction vers **0,27 s**. `NS_Armament_Contact` est simulé dans le même monde. Il utilise le même matériau de ruban et produit son trajet via un émetteur leader. Dans le PIE isolé de `L_Dungeon`, une vraie attaque de mêlée N1 depuis MainHand donne **58,88 cm** de déplacement de la pointe. Le ruban est visible dans le viewport. À pose et caméra identiques, masquer le seul composant Niagara supprime l'arc, avec **6 800 pixels** de la zone du sillage présentant une différence de luminosité RGB moyenne supérieure à **25** sur 255. Après reprise du PIE, l'acteur temporaire et son composant ont disparu et l'épée est toujours équipée.

Les preuves locales sont sous `Saved/DevTemp/ARM014_05_1/`, hors du dépôt. L'arrêt sur image de l'atelier fige le Niagara, puis l'épée termine son retour au repos. Le contrôle PIE fige le monde à la pose de frappe.

| Capture | SHA-256 |
| --- | --- |
| `atelier-ruban.jpg` | `eee9c157b6627c0152efa1e9d85e0f9ea2238c4530c97ac40517516472f839e2` |
| `pie-ruban.png` | `09883ad95e817d71c455fc3eae979495bc1b30605ee6b7acca95b89df4e08ab8` |
| `pie-controle.png` | `ba5f081d3df464a18f2b64142aaad9b9dec5170eccff5b22ef6994cf5301b4ef` |

### ARM014.05.3 — visibilité du Niagara d’impact (08.12.2026)

`NS_Armament_Contact` rend ses sprites et rubans dans l’éditeur Niagara natif. Les trois émetteurs CPU utilisent les matériaux Niagara par défaut. Le leader transmet ses positions au ruban par `LocationEvent`. Le Sim Cache de l’atelier à 0,133 s relève 100 sprites de burst, 10 particules du leader et 80 particules du ruban, avec des positions distinctes et des bounds dynamiques non vides. En PIE, le système termine vers 2,50 s.

Dans l’atelier, `SpawnSystemAtLocation` donnait au composant le `WorldSettings` du monde de prévisualisation comme propriétaire. Cet acteur est masqué dans l’éditeur. À position et échelle identiques (offset Z de 60 cm, échelle de 0,18), donner le composant à l’acteur visible de l’atelier rétablit le rendu. Le composant est détaché avant activation et conserve sa transformation monde, le contrôle de distance au point de lancement et la destruction automatique.

Le catalogue référence ce Niagara dans neuf profils d’impact, ainsi que pour des parades, des blocages et des collisions de projectiles. La correction porte sur le lancement des effets en position monde dans l’atelier. L’orientation locale ARM014 reste dans le catalogue, dont l’empreinte a été vérifiée. En PIE, `WorldSettings` est visible et le chemin d’impact de jeu rend déjà le burst.

Les comparatifs D3D12 se trouvent dans `Saved/DevTemp/ARM014_05_3/`. À 0,133 s, le masquage du seul composant d’impact retire les sprites et rubans en aperçu isolé (`atelier-isole-avec.png`, `atelier-isole-sans.png`), après le retour au repos de la frappe séquencée (`atelier-sequence-avec.png`, `atelier-sequence-sans.png`), et sur une attaque N1 de la main principale contre un rat géant dans `L_Dungeon` (`pie-impact-avec.png`, `pie-impact-sans.png`). En PIE, l’attaque inflige 6 dégâts et le sillage de la lame reste visible dans les deux captures.

Validation locale UE 5.5.4 Development Editor et 35 tests Automation d’atelier, de présentation et d’armement réussis, dont deux avec avertissements.

### ARM014.07 — recette fonctionnelle

Le propriétaire a accepté la recette fonctionnelle à **10/10**. Il a refusé le rendu de l’épée flottante et de la gerbe d’impact, puis approuvé une direction plus sobre inspirée de *Legend of Grimrock 2*.

### ARM014.08 — révision artistique

Dans `PRES_ARM014`, `bAnimateHeldItem` vaut `false` et `AttackVFX.Systems` est vide. `ImpactHitVFX` utilise uniquement `Effects/Weapons/NS_Impact_Generic_01`, à l’échelle `(1, 1, 1)`. Le placement validé `LocationOffset (0, 0, 60) cm` est conservé.

L’effet utilise un émetteur CPU, un burst de cinq sprites doux et une vitesse radiale de 30 à 60 cm/s. Les sprites font 1 à 3 cm et vivent de 0,08 à 0,15 s. Leur couleur est un gris neutre (RGB linéaire à 0,65) et leur alpha décroît linéairement de 0,25 à zéro. Le seul rendu Niagara utilise `DefaultSpriteMaterial`.

La comparaison native avec le catalogue local d’origine confirme la conservation des sons et des autres réglages de `PRES_ARM014`, ainsi que celle des autres entrées et de la table de défense. Le mesh, les sockets `Motion_Grip` et `FX_BladeTip`, `NS_Sword_Attack_01`, `NS_Armament_Contact` et les catalogues de mécanique et de finitions restent disponibles.

**Recette visuelle locale.** Le burst a été observé dans Niagara et dans l’atelier, en aperçu isolé puis en frappe séquencée. En PIE D3D12 dans `L_Dungeon`, l’épée N1 en main principale a raté un rat géant à 8 PV, puis lui a infligé un toucher à 8 → 1 PV et un toucher mortel à 1 → 0 PV. L’impact apparaît sur les deux touchers. Les comparatifs masquent uniquement le composant d’impact, à caméra et pose fixes. Le raté n’émet aucun impact. Les trois frappes se déroulent sans épée flottante ni sillage, avec une torche allumée en main secondaire. Les journaux confirment la sélection des sons de départ, de raté et de toucher chair.

| Recette | Preuves dans `Saved/DevTemp/ARM014_08/` |
| --- | --- |
| Niagara natif | `niagara-natif.jpg`, vue à 0,07 s |
| Atelier | `atelier-isole.jpg`, `atelier-sequence.jpg` |
| PIE | `pie-rate.png`, `pie-non-mortel.png`, `pie-mortel.png` et les deux comparatifs `*-sans-impact.png` |

**Validation technique locale.** UE 5.5.4 Development Editor et Shipping compilés. Les 42 tests Automation sélectionnés réussissent. Le test de projectile conserve son avertissement de fixture `NoValidDropCell`. La validation artistique du propriétaire et le contrôle des deux statuts Windows sur le SHA publié restent ouverts.

### ARM014.08.1 — lisibilité de l’impact physique

La recette propriétaire d’ARM014.08 obtient **3/5**. La disparition de l’épée flottante et du sillage ainsi que les sons sont acceptés. L’impact physique reste trop discret en jeu.

Le système existant `NS_Impact_Generic_01` émet **8 sprites de 3 à 6 cm**. Leur durée de vie varie de **0,15 à 0,25 s** et leur alpha décroît linéairement de **0,60 à 0**. L’émetteur CPU conserve sa vitesse radiale de 30 à 60 cm/s, sa couleur gris neutre (RGB linéaire 0,65) et `DefaultSpriteMaterial`. Le placement de `PRES_ARM014` reste à +60 cm en Z et à l’échelle unitaire.

- **Niagara natif.** Compilation et aperçu en lecture. Le Sim Cache relève huit sprites à l’émission, puis leur dispersion et leur extinction.
- **Atelier.** ARM014 N1, cadence authorée. Le burst est visible à vitesse réelle sur le toucher normal et sur le scénario « Premier coup fatal », sans deuxième frappe. L’attaque manquée ne déclenche aucun impact Niagara.
- **PIE D3D12.** Épée N1 en main principale et torche en main secondaire, dans une session isolée sur la copie de travail de `L_Dungeon`. Le raté laisse le rat géant à 8 PV, le toucher normal le fait passer de 8 à 1 PV et le toucher mortel de 1 à 0 PV. Le Sim Cache confirme huit sprites sur les deux touchers. L’enregistrement continu montre un flash bref sur le toucher mortel. Sur le toucher normal, l’effet reste difficile à distinguer lorsque la silhouette du rat recouvre le point d’impact. Les trois attaques se déroulent sans épée flottante ni sillage. Le fichier local de la carte a conservé son empreinte et est exclu du lot.

**Validation technique locale.** UE 5.5.4 Development Editor et Shipping à jour après exécution de `ValidateUE.ps1`. Les 42 tests Automation sélectionnés réussissent, dont le test de projectile avec l’avertissement de fixture `NoValidDropCell`. Les enregistrements à vitesse réelle et les mesures du Sim Cache se trouvent dans `Saved/DevTemp/ARM014_08_1/`, hors Git. Recette artistique du propriétaire en attente avant commit et publication.

**Décision du propriétaire.** ARM014.08.1 est refusé artistiquement à cause du masquage dans le corps du monstre. Les réglages du burst sont conservés pour la correction de placement.

### ARM014.08.2 — impact au contact de la cible

Le canal `PRES_ARM014/ImpactHitVFX` place `NS_Impact_Generic_01` à **5 cm devant le contact**, dans l’axe de la normale extérieure. La rotation locale est l’identité et l’échelle est unitaire. Le décalage de +25 cm en Z présent dans l’état publié avant SPATIAL-REF01 est remplacé par cette marge locale. [Contrat des référentiels](../../Architecture/SPATIAL_REF01_COORDINATE_SYSTEMS.md#implémentation-spatial-ref012-à-4)

**Recette D3D12 à vitesse réelle.** Des sessions PIE isolées utilisent la carte publiée, les meshes et les Physics Assets de production. Le gobelin lanceur est instancié dans les sessions nord et sud. La torche allumée reste en main secondaire sur les quatre axes. Les enregistrements montrent le flash devant le rat et le gobelin, y compris pendant la réaction mortelle. Les ratés n’émettent pas d’impact et les frappes se déroulent sans épée flottante ni sillage. Les cinq touchers ci-dessous utilisent tous une surface du Physics Asset.

| Orientation du groupe | Cible | Résultat contrôlé |
| --- | --- | --- |
| Est | Rat géant | Raté à 8 PV, toucher 8 → 1 PV, toucher mortel 1 → 0 PV |
| Ouest | Rat géant | Raté à 8 PV, toucher 8 → 1 PV |
| Nord | Gobelin lanceur | Ratés à 10 PV, toucher 10 → 2 PV |
| Sud | Gobelin lanceur | Ratés à 10 PV, toucher mortel 10 → 0 PV |

En PIE, une flèche de l’arc recourbé se fiche sur l’os `hand_r` du rat après un toucher mortel. Dans l’atelier, une normale virtuelle tournée de 65° projette la marge locale (5, 0, 0) cm en environ (+2,11, +4,53, 0) cm dans le monde de prévisualisation. La cotation affiche l’origine de la cible, le contact synthétique, les axes, le décalage local et l’origine monde du Niagara.

**Validation locale.** Development Editor et Shipping compilés sous UE 5.5.4. Les 37 tests ciblés et les 2 108 tests de la suite Grimrock réussissent, dont 1 et 48 avec avertissements respectivement. `WorkshopGPU` et `PIEEvidence` réussissent, ce dernier avec avertissement. Le pipeline `UI.csv → ST_UI → Game/fr/en` et le smoke FR/EN réussissent. Le montage à vitesse réelle `recette-d3d12.mp4`, l’aperçu de l’atelier et les rapports sont conservés sous `Saved/DevTemp/SPATIAL_REF01/` pour la recette propriétaire. La carte et le Niagara ont conservé leurs empreintes de début d’intervention.

**Recette artistique propriétaire en attente.** Le lot complet reste local jusqu’à cette décision.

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

## ARM014.09 — Progression artistique intégrale N1–N5

**30.12.2026 · Recette artistique rouverte.** La validation du 6 décembre couvre la lame, ses gravures et sa dorure. Celle du 12 décembre reste acquise pour les impacts. La garde, le cuir, le pommeau et les éventuelles bagues restent à traiter. La réouverture porte sur les matériaux, les cinq niveaux et leur contrôle dans l’atelier et en PIE. N1 reste la référence à reproduire exactement. Le suivi des contextes reste ouvert.

### État vérifié sur `b7af6fd1`

- UE 5.5.4 a chargé `SM_Weapon_StraightSword_01` (30 493 triangles au LOD0, une section, slot unique `Material_001`, matériau `MI_StraightSword`). Conserver le mesh, son UV0, ses axes, ses sockets et ses textures BC, N et ORM.
- Sur les 22 profils de `DA_WeaponVisualCatalogue`, seul `VIS_StraightSword_01` référence un matériau de progression. Son instance `MI_StraightSword_Progression` est la seule référence directe au parent `M_GrimrockSurface_WeaponProgression_Master` relevée dans le registre natif. Le master de surface commun reste hors périmètre.
- Les deux masques sont en 2 048 × 2 048, compression Masks, sRGB désactivé. Le graphe lit le rouge de `ProgressionMaskTexture` pour la rugosité de lame et le rouge de `EngravingMaskTexture` pour les deux opérations de couleur des gravures. Le masque de gravure ne dessine aucun décor sur le pommeau dans les zones sondées.
- Les empreintes du FBX et du PNG de progression concordent avec le relevé du 3 décembre. Échantillonnage du PNG source au centre UV de chaque triangle, loin des transitions, selon le Z du FBX d’origine, en cm depuis la pointe.

| Zone sondée | Intervalle en cm | Triangles | Canal plein exclusif |
|---|---:|---:|---|
| Lame | 0 à 64,2 | 5 695 | R |
| Garde et ferrures proches | 65,7 à 71,8 | 10 047 | G |
| Poignée | 72,5 à 81,9 | 3 388 | B |
| Extrémité côté pommeau | 82,7 à 90 | 9 437 | G |

Ces mesures excluent les bandes de transition. Elles ne prouvent ni les contours précis des bagues ni la qualité des mips après compression. Les coordonnées servent à l’analyse de ce FBX uniquement.

### Proposition de mise en œuvre

1. **Relevé et suivi.** Préserver les preuves antérieures dans `Config/Armement/WeaponArtisticProgress.csv` et sur cette fiche. La réouverture n’active aucun changement de rendu.
2. **Essai du matériau.** Utiliser B pour le cuir. Diviser G entre garde et pommeau par une transition en position locale, paramétrée dans la MI au milieu du cuir où G est nul. Les deux poids doivent totaliser G. Vérifier le sens sur le mesh importé et la stabilité après rotation. Ne figer aucune cote ARM014 en C++ ou dans le master commun. Rattacher chaque bague à la ferrure voisine si son contour le permet. Conserver les branches R et les deux masques intacts pour ce premier essai. Si le relief existant ne suffit pas à dessiner le décor du pommeau, tester un masque UV de détail dédié dans un canal alpha disponible, après contrôle du coût et de la fidélité des rouges compressés. Rejeter tout essai qui altère la lame.
3. **C++ et atelier.** Proposer trois intensités de finition N5 facultatives, neutres à zéro et bornées à [0,1], une par zone. Dans `FGridWeaponVisual` et `FGridWeaponFinish`, étendre la validation et l’égalité des valeurs résolues. Appliquer une seule fois `GridItemLevel::Progress(N) = (N − 1) / 4` dans `ResolveEffectiveFinish`. Garder les réponses PBR dans le matériau. Étendre la détection de neutralité et l’application des paramètres du MID dans `FGridItemMeshPresentation`. Préserver le slot d’origine à N1, les surcharges externes et l’indépendance des exemplaires. Dans l’atelier, étendre les essais, la remise à zéro, l’inspection, le rapport et le transfert explicite depuis N5 uniquement. Couvrir par tests les valeurs invalides, les canaux seuls et combinés, les profils non configurés et la parité atelier, examen et monde.
4. **Activation et recette.** Régler uniquement `VIS_StraightSword_01` après validation technique. Conserver à N5 le delta de lame −0,30, les gravures ×1,75 et la dorure 1,00. Aucune modification des cinq finitions partagées. La qualité physique reste indépendante de la rareté, des pierres et des enchantements. L’aura relève d’ARMEMENT-AURA01. Aucun changement de combat, sauvegarde, son ou impact.

### Cibles artistiques à essayer

| Niveau | Garde et bagues | Cuir | Pommeau |
|---|---|---|---|
| N1 Brut | Original | Original | Original |
| N2 Soigné | Arêtes légèrement reprises | Brun un peu plus nourri | Reliefs légèrement polis |
| N3 Gravé | Satinage plus régulier | Grain mieux lisible | Motif existant plus lisible |
| N4 Magistral | Arêtes franches, creux patinés | Brun profond, lustre discret | Contraste accru entre reliefs et creux |
| N5 Mythique | Acier finement bruni et poli | Cuir fini à la cire, grain conservé | Ornement métallique sélectif, sans émission |

Ces cibles décrivent un rendu recherché. Les valeurs N5 restent à choisir en comparaison visuelle. Éviter une teinte globale, un cuir métallique ou un pommeau entièrement doré.

### Contrôles et preuves

- Sur le point de départ, compilation Development Editor via `ValidateUE.ps1` réussie. 34 tests réussis sans avertissement, aucun échec ni test ignoré. Filtre `Grimrock.Items.Inspection+Grimrock.Editor.Items.Inspection+Grimrock.UI.Items.Inspection+Grimrock.RPG.ARMEMENT.FX01.LevelFinishes`. Les deux statuts Windows du SHA initial sont au vert.
- [ ] Comparer N1/N2, N2/N3, N3/N4, N4/N5 et N1/N5 en Studio, Torche et Donjon, à lumière et cadrage identiques.
- [ ] Tourner sur 360°, isoler chaque composant, vérifier les deux faces, coutures, mips, bagues et absence de débordement sur la lame.
- [ ] Contrôler deux exemplaires simultanés, le retour N5 → N1 sans MID de progression puis le rechargement. Comparer au N1 original.
- [ ] Vérifier l’atelier, Examiner, le monde en PIE et les autres profils. Consigner le résultat réel et le SHA de chaque recette avant acceptation par le propriétaire.

Aucun nouveau rendu ni contrôle visuel ARM014.09 n’est validé à cette étape.

### ARM014.09.1 — Matériau et isolation des trois composants (30.12.2026)

Lot natif réalisé sur `4848f1f3`, dans les deux ressources de progression déjà utilisées par ARM014. Le matériau N1, les cinq textures/masques, le Static Mesh, le catalogue, les sons et impacts restent inchangés. Les trois nouvelles intensités ont des valeurs par défaut nulles et ne sont pas encore raccordées à la résolution C++. Le comportement de production reste identique.

| Paramètre du matériau | Défaut | Intervention |
|---|---:|---|
| `GuardFinish` | 0 | Contraste de l’acier et réduction relative de sa rugosité |
| `GripFinish` | 0 | Cuir brun plus nourri, grain et métallicité d’origine conservés, lustre |
| `PommelFinish` | 0 | Contraste et ton chaud sélectif des reliefs métalliques, polissage |
| `FinishPommelAxis` | (0,0,1) | Axe local unitaire dirigé vers le pommeau |
| `FinishPommelSplit` | 0 | Surcharge 77 cm dans la MI StraightSword |
| `FinishPommelHalfWidth` | 1 cm | Demi-largeur des transitions spatiales |
| `FinishFittingsStart` | 0 | Surcharge 65,7 cm dans la MI, au talon de la lame |

Les intensités sont bornées à [0,1]. Le graphe utilise la position absolue sans déplacement de vertex transformée en espace local, projetée sur l’axe réglable. La garde et le pommeau partagent le vert du masque existant avec une partition complémentaire autour de la poignée. Le bleu isole le cuir. Les premiers rendus ont révélé un léger débordement lié aux masques échantillonnés ; la protection combine l’exclusion via le rouge et le seuil spatial du talon réglé dans la MI. Sous la zone de transition, les contributions des nouvelles finitions sont strictement nulles. Les branches de lame et gravures sont conservées en entrée des nouvelles opérations. Le Base Color original est modulé localement selon les intensités et, pour l’acier, le contraste de ses motifs existants. La rugosité originale est multipliée par un facteur local de polissage ; normales, métallique, AO, émission, UV et autres sorties ne changent pas. Aucun masque, échantillon de texture, slot ou mesh supplémentaire. Pas de teinte dorée uniforme ni d’émission.

Les deux packages ont été enregistrés uniquement via l’API native d’Unreal. Après rechargement dans une session Editor D3D12, les positions 77/65,7 et les trois valeurs neutres ont été relues. Statistiques du matériau de progression pour la configuration mesurée : instructions pixel 222 → 285, vertex 151 → 151, cinq échantillons de texture pixel et six samplers conservés. Ce relevé ne tient pas lieu de benchmark en jeu.

**Preuve GPU locale.** Captures orthographiques Base Color à 400 × 960 sur le mesh réel, dans une scène de contrôle isolée non enregistrée, avec MID temporaires. La planche est un recadrage sans retouche des captures.

![Isolation de la garde, du cuir et du pommeau sur ARM014](ARM01409_1_Isolation.png)

Comparaison RGB des pixels visibles au même cadrage, par bandes à distance des principales frontières. Les pourcentages ci-dessous comptent les pixels dont au moins un canal diffère de plus de 2 sur 255 par rapport au N5 historique.

| Essai (garde, cuir, pommeau) | Garde | Cuir | Pommeau | Lame sondée |
|---|---:|---:|---:|---:|
| (1,0,0) | 75,51 % | 0 % | 0 % | 0 % |
| (0,1,0) | 0,15 % | 99,36 % | 0,14 % | 0 % |
| (0,0,1) | 0 % | 0 % | 99,52 % | 0 % |
| (1,1,1) | 75,61 % | 99,36 % | 99,55 % | 0 % |

Les très petites variations hors cuir (12 pixels garde et 5 pommeau) proviennent des transitions du masque. Elles restent à observer en recette artistique. Aux angles 0°, 90°, 180°, 270°, y compris avec déplacement conjoint de la caméra et de l’objet, le RGB de la bande de lame sondée est strictement identique (27 000, 12 862, 27 000 et 12 862 pixels respectivement, maximum d’écart 0). N1 avant/après et N5 historique avant/après à trois intensités nulles : écart RGB nul dans les quatre bandes, sur 42 844 pixels à chaque comparaison. Les captures éclairées de la scène de contrôle montrent également la variation de reflets ; elles ne représentent pas les éclairages officiels de l’atelier et ne constituent pas une recette PIE.

**Validation locale** : compilation Development Editor UE 5.5.4 via `ValidateUE.ps1`, filtre `Grimrock.Items.Inspection+Grimrock.Editor.Items.Inspection+Grimrock.UI.Items.Inspection+Grimrock.RPG.ARMEMENT.FX01.LevelFinishes`, 34/34 réussis sans avertissement. L’acceptation artistique et les endpoints N5 définitifs restent ouverts. Prochaine étape ARM014.09.2 : raccordement des trois intensités au catalogue, au résolveur et à l’atelier, avant activation native et comparaison des cinq niveaux. Aucun changement de rareté, pierre, enchantement ou aura.

### ARM014.09.2 — Raccordement C++, catalogue, MID et atelier (30.12.2026)

Le matériau réalisé en ARM014.09.1 reste inchangé. Trois bornes N5 facultatives sont ajoutées au profil visuel; les intensités effectives correspondantes sont transitoires, calculées par le lecteur canonique.

| Propriété authorée dans le catalogue | Valeur résolue / paramètre scalaire du MID | N1 par construction |
|---|---|---:|
| `GuardFinishN5` | `GuardFinish` | 0 |
| `GripFinishN5` | `GripFinish` | 0 |
| `PommelFinishN5` | `PommelFinish` | 0 |

Chaque borne est finie, appartient à [0,1] et vaut 0 par défaut. Aucune nouvelle valeur n'est enregistrée dans `DA_WeaponVisualCatalogue` lors de ce lot : ARM014 garde donc la progression de lame/gravures/dorure validée. Aucune modification de mesh, texture, matériau, sauvegarde, combat, son ou impact. L'activation définitive de la monture est réservée à ARM014.09.3.

Le résolveur `ResolveEffectiveFinish` multiplie chaque borne par `GridItemLevel::Progress(N)`, une fois seulement (0 %, 25 %, 50 %, 75 %, 100 %). Les trois valeurs entrent dans l'égalité de `FGridWeaponFinish`, notamment pour la détection d'une proposition périmée. Le même `FGridItemMeshPresentation` applique les six paramètres scalaires à tous les lecteurs de présentation. Le MID n'est créé que si une finition localisée est active et tous les paramètres actifs existent; les valeurs neutres des paramètres pris en charge sont explicitement posées. Le retour au N1 supprime uniquement les MID détenus par la présentation et restitue le matériau original du slot; une surcharge externe reste prioritaire. Chaque exemplaire possède ses propres MID. Un profil sans progression localisée conserve son chemin de finition habituel.

Dans l'atelier, les trois curseurs indépendants (0–1) rejoignent les essais locaux existants. Ils sont disponibles uniquement si le matériau de progression et le slot déclarés exposent le paramètre concerné. La source canonique, la proposition et le diagnostic du MID restent distincts; B reste la référence canonique en comparaison A/B. Les essais peuvent être restaurés par champ ou globalement; ils n'écrivent aucun asset. Le transfert existant prévisualise les différences, exige une confirmation, contrôle l'absence de changement de la source et modifie le profil natif seulement depuis N5. Il ne sauvegarde pas automatiquement le package. Les autres bornes restent inchangées si elles ne sont pas retouchées.

**Contrôles automatiques** : `Grimrock.Items.Inspection.FittingsProgression` utilise une copie transitoire du catalogue natif, exerce chaque zone seule, puis les trois combinées N1–N5, les valeurs hors bornes/non finies, le retour au matériau de base, l'absence de paramètre actif, les overrides et la parité lecteur/aperçu/acteur monde. Les 21 autres ARM sont comparées au catalogue de production. Le test existant `Grimrock.Editor.Items.Inspection.Trial.LocalFinish` vérifie aussi les nouveaux essais, le MID A/B, la restauration individuelle et le transfert N5 (différences, protection de la lame et de la source, rejet des essais périmés, neutres ou N1–N4). Les assets de production restent intacts pendant ces tests.

**Validation locale** : compilation Development Editor UE 5.5.4 via `ValidateUE.ps1`; filtre `Grimrock.Items.Inspection+Grimrock.Editor.Items.Inspection+Grimrock.UI.Items.Inspection+Grimrock.RPG.ARMEMENT.FX01.LevelFinishes`, 35/35 réussis, 0 avertissement, 0 échec, 0 non exécuté, code de sortie 0 (rapport local TD04-20261230-112221). Isolation des sauvegardes confirmée. Les statuts de publication Windows sont à contrôler sur le SHA du lot. Le test artistique du propriétaire n'est pas remplacé par ces tests NullRHI.

**Recette manuelle à réaliser** (préparation de ARM014.09.3) :

- Sélectionner ARM014 dans l'atelier; choisir N5 et activer la comparaison A/B. Dans « Essais de finition — vue A, contexte Examen », utiliser « B = référence au même niveau » et tester garde, poignée et pommeau séparément puis ensemble; garder les anciennes valeurs de lame, gravures et dorure.
- Rétablir chaque champ séparément puis toutes les finitions; vérifier que B et les autres paramètres n'ont pas changé. Sélectionner N1 pour confirmer la référence initiale.
- À N5, examiner le récapitulatif du transfert, puis l'annuler tant que les valeurs cibles n'ont pas été choisies. Vérifier que le transfert de finition n'est pas proposé aux niveaux intermédiaires.
- Les nouveaux libellés relèvent du Slate éditeur (LOCTEXT en français), non de l'UMG runtime. Aucune régénération des traductions de l'atelier dans ce lot.

La recette artistique de production, les éclairages Studio/Torche/Donjon, les comparaisons adjacentes, la rotation complète et le contrôle du rendu des nouvelles intensités en PIE restent à effectuer après activation (ARM014.09.3–4); aucune nouvelle validation artistique propriétaire n'est enregistrée.


### ARM014.09.3 — Réglage artistique N1–N5 (30.12.2026)

**Décision de réglage.** Le profil natif `VIS_StraightSword_01` de `DA_WeaponVisualCatalogue` porte désormais les trois bornes N5 à 1,00. Les essais à 0,65 sur les trois composants, à (1,00 ; 1,00 ; 0,85) et à (1,00 ; 1,00 ; 1,00) ont été comparés au N5 historique (0 ; 0 ; 0) dans les trois éclairages officiels de l'atelier. La dernière variante est retenue : le relief chaud du pommeau reste localisé, les reflets de la garde sont mieux définis et le cuir conserve son grain. Les valeurs intermédiaires sont obtenues par l'interpolation C++ existante, sans nouvelle courbe ni écriture par niveau.

| Niveau | Garde | Poignée | Pommeau |
|---|---:|---:|---:|
| N1 Brut | 0,00 | 0,00 | 0,00 |
| N2 Soigné | 0,25 | 0,25 | 0,25 |
| N3 Gravé | 0,50 | 0,50 | 0,50 |
| N4 Magistral | 0,75 | 0,75 | 0,75 |
| N5 Mythique | 1,00 | 1,00 | 1,00 |

Le delta de rugosité de lame N5 reste à −0,30, les gravures à ×1,75 et la dorure à 1,00. Seuls les trois champs du profil natif ARM014 ont été écrits par l'API Unreal. Avant écriture puis après rechargement indépendant du package, les 22 profils, les associations d'archétypes, les cinq finitions partagées et les icônes d'action ont été comparés : les 21 autres profils et tous les autres champs sont inchangés. Aucun changement C++ de production, de mesh, de matériau, de texture, de combat, de sauvegarde, de son ou d'impact. La qualité physique demeure indépendante des autres couches artistiques.

**Preuve GPU de production.** Après le rechargement du catalogue, 35 captures à 1000 × 1002 ont été produites par le véritable viewport Slate de l'atelier, avec le lecteur canonique et le MID de production, en RHI réel : cinq niveaux, deux faces, trois éclairages, plus cinq vues d'ensemble Studio. La planche ci-dessous regroupe les vues d'ensemble et les revers, à cadrage identique (recadrage et réduction uniquement). Les 31 captures des essais et les 35 captures de production non recadrées sont conservées localement dans `Saved/DevTemp/ARM014093_Evidence/Trial` et `Production`.

![Progression physique N1–N5 dans les éclairages officiels de l'atelier](ARM01409_3_Progression.png)

Comparaisons adjacentes et des extrêmes : pourcentage de pixels dont au moins un canal RGB varie de plus de 2/255, sur trois petits rectangles fixes du revers (garde, cuir, pommeau). Il s'agit d'un relevé de variation de rendu, non d'une mesure perceptuelle ni d'une preuve d'isolation des contours. Ordre des valeurs : garde / cuir / pommeau.

| Comparaison | Studio | Torche | Donjon |
|---|---:|---:|---:|
| N1 → N2 | 81,9 / 38,8 / 78,6 % | 78,0 / 7,8 / 54,9 % | 40,0 / 4,9 / 44,4 % |
| N2 → N3 | 78,3 / 45,1 / 78,4 % | 73,0 / 7,1 / 57,0 % | 41,6 / 4,3 / 42,8 % |
| N3 → N4 | 70,0 / 48,9 / 80,0 % | 67,4 / 7,7 / 54,5 % | 40,6 / 4,1 / 42,0 % |
| N4 → N5 | 72,1 / 54,6 / 78,6 % | 60,1 / 12,7 / 52,6 % | 36,7 / 3,7 / 39,3 % |
| N1 → N5 | 94,8 / 93,8 / 96,6 % | 96,8 / 53,1 / 80,7 % | 77,3 / 36,1 / 67,7 % |

Rectangles (coordonnées pixels, bornes supérieures exclues) : garde x260–390/y705–755 ; cuir x455–545/y335–615 ; pommeau x435–565/y120–240. Les différences sont bien présentes à chaque transition, mais la progression du cuir reste visuellement discrète sous la Torche et particulièrement dans le Donjon. La garde varie principalement par ses reflets ; le pommeau par le contraste et la chaleur sélective de son métal. Il ne faut pas confondre les variations mesurées avec une garantie de lisibilité en jeu à petite échelle. Aucun éclairage n'a été éclairci pour la preuve. Le choix de l'intensité maximale dans le matériau existant est un réglage proposé à la validation artistique du propriétaire, non une validation de la perceptibilité.

**Contrôles automatiques locaux UE 5.5.4 (`ValidateUE.ps1`) :**

- Compilation Development Editor : réussie.
- Filtre `Grimrock.Items.Inspection+Grimrock.Editor.Items.Inspection+Grimrock.UI.Items.Inspection+Grimrock.RPG.ARMEMENT.FX01.LevelFinishes` : 35/35 réussis sans avertissement, aucun échec ni test non exécuté (TD04-20261230-114906). Les nouveaux contrôles figent les trois intensités de production à chaque niveau et les MID d'acteurs physiques N2/N5.
- `Game.UI.Items.Inspection.WorkshopGPU`, RHI réel : 1/1 réussi sans avertissement (TD04-20261230-114921). Les cinq niveaux ARM014 sont ajoutés aux cinq objets déjà exercés ; comparaison des valeurs du MID et, à N1, identité du matériau de slot avec celui du Static Mesh.
- `Game.UI.Items.Inspection.PIEEvidence`, RHI réel : 1/1 réussi avec avertissements, aucun échec (TD04-20261230-114945). Le test ouvre ARM014 N5 puis N1 dans la salle d'examen native en PIE, contrôle le MID et le slot original, puis la restitution de la caméra. Les cinq avertissements concernent les refus intentionnels déjà exercés (classe d'examen absente, salle absente, objet sans mesh), pas ARM014. L'ouverture de l'épée depuis le clic droit de l'inventaire n'est pas une nouvelle couverture de ce test ; ce parcours est exercé par les objets du scénario existant.
- Isolation des sauvegardes confirmée pour ces trois exécutions.
- N1 restitue exactement le matériau de slot d'origine, prouvé par identité d'objet Unreal à l'atelier et en PIE ; le mesh et ses matériaux sources sont inchangés. Les captures avant/après provenant de sessions GPU séparées ne sont pas déclarées pixel pour pixel identiques. La preuve contrôlée de neutralité de l'ARM014.09.1 reste applicable.

**Suite ARM014.09.4, recette propriétaire ouverte.** Examiner les cinq niveaux côte à côte, en particulier la lisibilité du cuir en lumière faible et les reflets sur la garde. Vérifier la rotation interactive intégrale à 360°, les bagues et les jonctions, la restauration N1, deux exemplaires, Examiner depuis l'inventaire, au sol, et les autres ARM en PIE. Les états du registre restent Pending lorsqu'ils étaient Pending. La réception manuelle et les choix de modification éventuelle ne sont pas anticipés. Aucune aura, pierre ni enchantement n'a été implémenté.

### ARM014.09.4 — Clôture de la recette artistique (30.12.2026)

Le propriétaire confirme explicitement « Validé. » après présentation de la recette intégrale proposée (N1–N5, trois éclairages, rotation, composants, restauration N1, atelier, Examiner et PIE). La progression physique intégrale d'ARM014 est acceptée ; cette confirmation est une décision globale, sans relevé manuel détaillé de chaque manipulation. Les preuves automatisées et photographiques restent celles d'ARM014.09.3 ; la lisibilité discrète du cuir dans les éclairages faibles est documentée et acceptée dans ce périmètre. Aucun nouveau changement de rendu.

Le SHA de production `0f35f3e564ae3dcc248f4f73d12cae7326118266` a obtenu les quatre statuts Windows SUCCESS (SilentTask, LocalAuto, InspectionGPU, InspectionPIE). Validation isolée : Development Editor et Shipping, suite Grimrock 2 064 réussis sans avertissement et 49 réussis avec avertissements, 0 échec, 0 non exécuté ; GPU atelier 1/1 ; PIE 1/1 avec avertissements intentionnels. Le registre récupère les validations rouvertes (PBR, atelier, PIE, documentation, N1–N5) et la décision Accepted. Le domaine Contexts, déjà Pending avant ARM014.09, n'est pas généralisé à l'ensemble des contextes non documentés. Les autres ARM restent inchangés.

ARM014.09 est clos. Le prochain jalon, [ARMEMENT-AURA01](ARMEMENT_AURA01_SPECIFICATION.md), étudie une aura de prestige facultative, indépendante de la rareté, des pierres et des enchantements. Ce nouveau chantier ne remet pas en cause les finitions physiques acquises.

### ARMEMENT-AURA01.2 — Réception de l'aura de prestige (31.12.2026)

Le propriétaire valide les huit critères de recette artistique de l'aura dans l'atelier, dont les quatre transitions adjacentes, les trois éclairages, la rotation complète et la disparition à N1. Voir la [recette détaillée ARMEMENT-AURA01.2](ARMEMENT_AURA01_SPECIFICATION.md#réception-manuelle-du-propriétaire-31122026). Le raccordement technique est validé sur `8c6fbdd2`. La recette ARM014.09 reste acquise ; l'aura demeure neutre dans le catalogue de production jusqu'au jalon ARMEMENT-AURA01.3.


### ARMEMENT-AURA01.3 — Activation de l'aura de prestige (31.12.2026)

ARM014 est le premier pilote de production. Le profil `VIS_StraightSword_01` utilise la borne de prestige N5 = 1,00 ; N1 est neutre et N2–N5 reçoivent la progression 0,25 / 0,50 / 0,75 / 1,00. Le matériel, le mesh et les finitions ARM014.09 demeurent inchangés. Validation UE 5.5.4 locale : tests de projection/atelier, RHI et Examiner depuis l'inventaire, dépôt N1/N5 dans le donjon, banc comparatif à 16 armes N5. Voir les [résultats, captures et limites du banc GPU](ARMEMENT_AURA01_SPECIFICATION.md#8-armement-aura013--activation-définitive-sur-arm014-31122026). La recette artistique de l'atelier 8/8 est acquise ; la réception manuelle spécifique en jeu reste à consigner sans réouvrir les acquis ARM014.09. Aucun autre ARM n'est activé.

## ARMEMENT-EDITOR01 — Présentation dans le donjon en édition

Le lecteur de placement de l’éditeur utilise désormais les finitions et l’aura canoniques ARM014 N1–N5, via les mêmes composants C++ que le pickup en jeu. La case **Show item effects** masque uniquement les effets Niagara pendant l’édition. Voir la [recette ARMEMENT-EDITOR01](ARMEMENT_EDITOR01_SPECIFICATION.md) ; réception manuelle en édition et PIE validée par le propriétaire le 31.12.2026 (8/8), sans rouvrir les recettes ARM014.09 et ARMEMENT-AURA01.2. ARMEMENT-EDITOR01 est clos.
