# ARMEMENT-AURA01 — Aura de prestige des armements

**ARMEMENT-AURA01.0 — Étude et proposition (30.12.2026).** À approuver avant authoring natif ou implémentation. Point de départ : ARM014.09.3, `0f35f3e564ae3dcc248f4f73d12cae7326118266`, recette ARM014.09.4 acceptée par le propriétaire. L'aura est une couche cosmétique supplémentaire, et non un moyen de compenser une finition physique insuffisante.

## 1. Intention artistique

Évoquer la maîtrise d'un artisan et le prestige de son ouvrage dans le donjon : une présence légère autour de l'arme, et non un enchantement. On doit toujours voir l'acier, le cuir et les gravures tels qu'ils ont été validés. Aucune couleur de rareté, aucun élément magique (flamme, rune flottante, arcs électriques, brume élémentaire), aucune lumière de gameplay.

Trois pistes à comparer sur ARM014, à exposition constante :

| Piste | Description | Appréciation |
|---|---|---|
| A — Reflet | Quelques éclats très fins au voisinage des arêtes, s'estompant rapidement | Le plus crédible, mais proche des reflets PBR et du scintillement de butin |
| B — Halo d'atelier | Quelques particules claires, courtes, rares, au voisinage de la silhouette ; dérive lente et disparition douce | **Candidate privilégiée** : perceptible autour de l'objet sans en masquer le matériau |
| C — Voile continu | Fin voile translucide autour de l'arme, sans contours opaques | À écarter si l'objet paraît enchanté, flotte, perd ses détails ou réclame trop de transparence |

Le premier essai recommande B, avec A comme repli artistique. Pas de contour intégral type sélection, pas de silhouette colorée, pas de rectangle billboard autour de l'objet. Palette stable : blanc cassé/argent légèrement chaud, pas un code couleur par niveau. Valeurs proposées, non validées :

| Niveau physique | Alpha de qualité | Présence candidate |
|---|---:|---|
| N1 Brut | 0 | Aucune aura, aucun composant d'aura actif |
| N2 Soigné | 0,25 | Quelques micro-éclats, discrets et courts |
| N3 Gravé | 0,50 | Éclats un peu plus présents et répartis, halo très léger |
| N4 Magistral | 0,75 | Présence plus lisible sans épaississement excessif |
| N5 Mythique | 1,00 | Finition de prestige immédiatement identifiable de près, toujours sobre |

Limiter le déplacement à la proximité de la silhouette (première hypothèse : quelques centimètres maximum sur ARM014), sans traînée, orbitation large ni pas d'animation spectaculaire. La taille et le placement effectifs seront choisis en essais natifs avec le vrai mesh. Durée, fréquence et densité restent à régler dans Niagara ; ne pas figer de nombres de particules avant comparaison et mesure. L'alpha est calculé une seule fois comme pour les finitions physiques, sans nouvelle courbe de qualité C++.

## 2. Séparation des couches

| Couche | Autorité / entrée | Expression |
|---|---|---|
| Qualité physique | Niveau N1–N5 du lecteur canonique | Finitions PBR localisées existantes + aura de prestige optionnelle |
| Rareté | Rareté indépendante | Codes/présentation de rareté, à décider séparément, sans moduler cette aura |
| Pierres et incrustations | Données de pierres à définir ultérieurement | Géométrie et détails localisés, non implémentés ici |
| Enchantements | Pouvoirs réellement portés, à définir | Effets spécifiques éventuels, non implémentés ici |

Le niveau N5 ne confère ni rareté ni un pouvoir. L'aura ne doit pas prendre la place des futurs effets d'enchantement ou du scintillement interactif de butin. Pas d'aura obligatoire sur toutes les armes : opt-in visuel, neutralité par défaut, puis extension lors des recettes ARM individuelles. Le prestige n'est pas lié à un état de combat, à un interrupteur de torche ou à la présence d'un effet d'impact.

## 3. Relevé ciblé de l'existant

- `FGridWeaponVisual` dans `GridItemCatalogues.h`, `DA_WeaponVisualCatalogue` : référence de mesh, finitions, ornements, `LightEmitter`, `VisualEffects` et `VisualEffectsMinimumItemLevel`, scintillement du monde. La résolution de `FGridResolvedItem` passe par `UGridItemSubsystem`, qui projette `VisualEffects` à partir du seuil existant. Le seuil commun ne sait pas exprimer une intensité par effet.
- `FGridItemNiagaraEffectConfig` / `FGridItemVisualEffectsConfig` dans `GridItemVisualEffectsTypes.h` : liste des effets, identifiant, système Niagara, transform relatif et mode d'activation. Le type vérifie notamment l'unicité des identifiants non vides. Aucun scalaire de prestige interpolé n'existe aujourd'hui.
- `UGridItemVisualEffectsComponent` : composant de scène sans tick propre, attachant des Niagara transitoires ; gère création, activation, désactivation, remplacement et retrait. Utilisé par `AGridItemActor` et `AGridItemPreviewActor`. Le second sert à l'atelier et à Examiner. Aucun composant ou catalogue parallèle n'est nécessaire pour la proposition.
- `GrimrockPartyPawnHeldItem.cpp` instancie un `AGridItemActor` de présentation et conserve ses Niagara attachés lorsque le mesh équipé remplace le mesh du monde. Vérifier les transformations dans ce contexte, y compris la visibilité lors de la manipulation, sans toucher au vrai objet d'inventaire.
- Attention : `AGridItemActor::ApplyResolvedWorldVisual` rafraîchit actuellement mesh, finition, transform et scintillement, mais pas les Niagara de qualité. La création passe par `InitializeFromItemInstance`, qui applique `ResolvedWorldPresentation.VisualEffects`. Ce chemin de réapplication mérite un test dédié avant toute correction minimale ; une aura ne doit jamais survivre à un niveau neutre ou à une réinitialisation.
- `NS_Armament_MythicGlint` existe déjà pour les catalyseurs à N5, tel que décrit dans [FX01](../ARMEMENT_FX01_AUDIO_VFX_PROGRESSION_N1_N20.md) et [LEVEL05](ARMEMENT_LEVEL05_SPECIFICATION.md). Son rendu et ses paramètres doivent être contrôlés nativement avant réutilisation ; ne pas modifier cette ressource ou les cinq catalyseurs dans ce jalon.
- `M_Item_WorldSparkle` et `WorldSparkle*` répondent au butin/interactions ; `LightEmitter` peut produire une vraie lumière ; les événements d'attaque et de vol passent par leurs propres présentations. Ne réutiliser aucun de ces canaux comme autorité de prestige.

## 4. Architecture candidate minimale

1. Un seul Niagara générique de prestige, système proposé `NS_Armament_PhysicalPrestige`, si les essais natifs montrent que l'effet existant ne convient pas sans toucher aux catalyseurs. Une seule ressource pour les 22 ARM actives puis les autres uniquement si leur recette le justifie. Pas de duplications par niveau, pas de mesh supplémentaire, pas de technique de post-process globale.
2. L'opt-in et l'intensité N5 résident dans le profil visuel existant (référence/placement et borne facultative, défaut neutre). Ne pas créer cinq assets ni un autre registre. La forme exacte des champs dépend du premier essai ; éviter les structures génériques anticipant tous les futurs enchantements.
3. Une résolution transitoire de la qualité physique applique `GridItemLevel::Progress(N)` à la borne. Si le profil est activé et l'intensité positive, enrichir la liste résolue avec un effet d'identifiant réservé de prestige, indépendant de `VisualEffectsMinimumItemLevel` et des effets existants. Vérifier les collisions d'identifiant et les valeurs finies bornées. À N1 ou si non configuré, aucune entrée de prestige. Ne jamais retirer un effet légitime existant.
4. Étendre seulement si nécessaire la configuration résolue et le composant Niagara partagé pour transmettre **un** scalaire de force au système (candidat : `User.PrestigeStrength`), avec valeur neutre pour les autres effets et écrasement explicite lors d'une réapplication. Tester l'existence effective du paramètre, la réutilisation du composant sur deux objets, le retrait/suppression et le changement de niveau, y compris N5→N1. Employer les conventions spatiales SPATIAL-REF01 et ARMEMENT-MESH01, échantillonnage/placement à définir localement sur le mesh, pas de distances ARM014 codées dans un master.
5. Atelier et Examiner lisent la même résolution. Pour l'atelier uniquement, essayer de réutiliser le modèle existant de vue A locale/B canonique et de remise à zéro : un essai de force et, si indispensable, position/échelle ; pas de sauvegarde automatique. L'atelier peut isoler/masquer le prestige pour comparer les finitions validées. Les paramètres du système restent authorés en Niagara. Aucun changement WBP/localisation à ce stade.
6. Respecter la visibilité de la présentation (pas d'effet pour un objet invisible, inventaire 2D inchangé, pas d'effet fantôme lors de la dépose et fermeture de l'examen), la pause et les limites de rendu Niagara (culling, bounds, scalabilité). Aucun tick C++ par arme, lumière dynamique, collision, son, impact, effet sur l'IA, changement de sauvegarde ou de statistique. Aucun changement du matériau de progression ARM014.

Le choix B, la palette et les bornes sont une proposition. On ne prend pas d'engagement sur l'émission, le rendu final ou la charge GPU avant essai. Pas d'implémentation de rareté, pierres ou enchantements.

## 5. Découpage et recette

| Lot | Travail | Porte |
|---|---|---|
| AURA01.0 | Étude et choix de direction artistique ; présent document | Accord du propriétaire sur l'intention |
| AURA01.1 | Essais Niagara natifs sur ARM014 uniquement, juxtaposition A/B et cinq intensités, référentiel spatial ; si le rendu ne convainc pas, abandon ou ajustement, pas d'intégration globale | Choix visuel sur le véritable mesh UE 5.5.4 |
| AURA01.2 | Opt-in dans catalogue, résolution canonique, réutilisation du composant Niagara, atelier et examen ; tests avec configuration transitoire et production neutre | Compilation, non-régression, GPU/PIE ; aucun autre ARM activé |
| AURA01.3 | Authoring natif ARM014, contrôle de la charge et recette manuelle avant réutilisation | Acceptation ARM014 et publication |
| Suite distincte | Adoption progressive par famille lors des recettes de chaque ARM | Aucune activation automatique des autres profils |

Recette pilote : N1 inchangé (matériau original et aucune aura), N1/N2, N2/N3, N3/N4, N4/N5 et N1/N5 en Studio, Torche, Donjon ; écarter toute aura plus visible que l'arme ; rotation 360°, zoom, vues A/B aura seule ; deux exemplaires, N5→N1, fermeture/réouverture, réinitialisation, objet au sol, Examiner, équipé/manipulation en PIE si le mesh est effectivement visible. Vérifier les cinq catalyseurs et le scintillement des objets non ARM, attaques et lumière de jeu inchangées, aucune aura aux 21 autres profils non activés. Mesurer le nombre de systèmes/particules et coût en présence de plusieurs armes visibles ; comparer sur le même scénario avant/après. Pas de seuil de performance inventé. Pour tout lot technique : `ValidateUE.ps1`, SHA exact et statuts Windows.

**État** : étude uniquement, aucun Niagara, matériau, texture, code, catalogue ni logique de jeu modifié. L'approbation artistique ARM014.09 reste acquise ; l'aura fera l'objet d'une recette séparée.

## 6. ARMEMENT-AURA01.1 — Prototype Niagara natif (30.12.2026)

**Décision proposée : retenir B, micro-éclats de prestige au voisinage de la silhouette.** Candidat artistique créé et testé dans Unreal Engine 5.5.4 ; non raccordé au catalogue et en attente de réception visuelle du propriétaire. Aucun changement de la recette ARM014.09 acquise.

### Ressources et contrat d'essai

Deux nouveaux packages natifs, dans `/Game/GrimrockPrototype/Effects/Weapons/` :

- `NS_Armament_PhysicalPrestige` : un émetteur GPU en espace local (`PrestigeMotes`), un renderer sprite, échantillonnage de la surface par `Static Mesh Location` et data interface en mode **Attach Parent**. Le composant Niagara doit être attaché directement au composant de mesh statique de présentation ; pas à un point arbitraire du monde. La simulation GPU évite d'activer l'accès CPU du mesh ARM014. Aucune géométrie, texture ou dimension ARM014 dupliquée.
- `M_Armament_PhysicalPrestige` : matériau particules non éclairé, additif, disque à atténuation radiale calculée en UV et modulée par la couleur/alpha de particule. Aucun asset texture, aucune vraie lumière.
- Paramètre Niagara `User.PrestigeStrength` (float), clamp [0,1] dans le module d'émission. La densité varie, pas la couleur ni la taille. À zéro le taux est nul ; la future résolution C++ devra, en plus, **omettre entièrement** le composant à N1. L'essai à zéro sur un composant existant comporte une réinitialisation ; il ne constitue pas encore une preuve de la suppression en production.
- Émission nominale 16 × force particules/s ; durée de vie aléatoire 0,80–1,35 s ; sprites 1,05–1,80 cm ; décalage d'échantillonnage local ±1,25 cm en X, ±1,65 cm en Y, ±0,65 cm en Z. Dérive très légère : X/Y ±0,35 cm/s, Z 0,35–1,40 cm/s. Curve d'apparition/disparition 0 → 1 → 0,8 → 0. Couleur RGB linéaire 1,05 / 0,94 / 0,78 ; alpha maximal 0,82. Ces valeurs sont **réglages expérimentaux**, non des seuils de qualité ou de rareté.
- Bornes fixes génériques de départ ±250 cm, à vérifier pour le culling et la scalabilité à l'étape suivante. Aucun coût GPU ni budget de particules mesuré à cette étape.

| Qualité physique | Force d'essai | Émission nominale / s |
|---|---:|---:|
| N1 | 0,00 | 0 (aucun composant dans la vue normale) |
| N2 | 0,25 | 4 |
| N3 | 0,50 | 8 |
| N4 | 0,75 | 12 |
| N5 | 1,00 | 16 |

Le nombre de particules visibles à un instant n'est pas égal au taux d'émission : durée de vie, occlusion et aléa interviennent. Observer plusieurs secondes pour apprécier les écarts adjacents.

### Essais natifs et preuves

Banc temporaire non sauvegardé, via l'éditeur et simulation SIE/PIE (DX12). Cinq exemplaires du vrai `SM_Weapon_StraightSword_01`, et bornes de finitions lues de `DA_WeaponVisualCatalogue` ; aucune instance, valeur de catalogue ou carte de production enregistrée. N1 restitue le matériau de slot original. Capture orthographique à exposition constante, trois éclairages **de banc** inspirés de Studio/Torche/Donjon (pas les vues officielles de l'atelier). Deux instants par vue ont été capturés localement. Les images suivantes sont les captures natives brutes, sans retouche. Colonnes de gauche à droite sauf comparaison spéciale.

| Vue | Preuve | Observation |
|---|---|---|
| N1–N5, finitions + prestige | [Studio](AURA01_1_Progression_Studio.png), [Torche](AURA01_1_Progression_Torche.png), [Donjon](AURA01_1_Progression_Donjon.png) | N1 sans aura, 4 systèmes actifs à forces distinctes. Le métal et le cuir restent visibles en Studio ; l'aura est plus lisible dans l'obscurité. |
| Finitions N5 constantes, variation de la seule aura | [Studio](AURA01_1_Isolation_Studio.png), [Donjon](AURA01_1_Isolation_Donjon.png), [face opposée à 180°](AURA01_1_Isolation_Revers.png) | Les micro-éclats suivent la surface ; aucune auréole opaque, aucune couleur de rareté. Contrôle de deux faces uniquement, rotation interactive 360° restant à faire. |
| Finitions N5 constantes, force 0 partout après réinitialisation | [Zéro](AURA01_1_Zero.png) | Aucune particule de prestige visible. |
| Finitions N5 constantes ; à gauche ancien glint, trois témoins sans aura au centre, à droite candidat B à pleine force | [Comparaison](AURA01_1_Comparaison.png) | `NS_Armament_MythicGlint` reste natif, attaché au pivot d'ARM014 pour comparaison uniquement, sans reproduire les transforms des catalyseurs. Éclats rosés localisés au pivot ; la solution B, ivoire et distribuée sur le mesh, est plus adaptée au prestige physique. Ce n'est pas un prototype A original d'arêtes : le reflet PBR existant reste le témoin non magique. La piste C n'est pas créée. |

![Niveaux physiques N1 à N5, de gauche à droite, simulation native](AURA01_1_Progression_Studio.png)

Le premier authoring natif a enregistré et compilé les deux packages ; l'hôte Python a rencontré un arrêt anormal **après** sauvegarde, ainsi qu'un avertissement transitoire de reconstruction de la LUT de courbe. Des sessions indépendantes RHI ont rechargé les packages, activé les quatre instances en SIE, produit les captures et quitté normalement. Le premier banc sans simulation ne faisait pas progresser Niagara et n'a pas été retenu. Les essais n'établissent ni la robustesse de tous les contextes de rendu (dont le monde de preview de l'atelier, distinct de SIE), ni le budget GPU. En lumière très faible, le matériau additif peut paraître proportionnellement plus visible que la lame : le propriétaire devra juger ce point. Une image fixe ne prouve pas que chaque écart adjacent est artistiquement suffisant.

### Validation et suite

- UE 5.5.4 Development Editor : succès (`ValidateUE.ps1`).
- Automation `Grimrock.RPG.ARMEMENT` : 217 réussis sans avertissement + 12 avec avertissements, 0 échec, 0 non exécuté ; isolation des sauvegardes confirmée. Rapport local `Saved/Automation/TD04/TD04-20261230-155107`. Ce test couvre la non-régression armement préexistante, pas la future intégration de l'aura.
- Aucun changement C++, mesh, texture, carte, catalogue, mécanique, son ou impact ; aucun autre ARM activé. Les essais sur les catalyseurs se limitent au système existant attaché temporairement à ARM014 ; aucune ressource des cinq catalyseurs modifiée.
- Réception manuelle : ouvrir une scène d'essai **non sauvegardée**, placer le mesh ARM014 avec son matériau de progression, attacher un Niagara Actor utilisant le nouveau système au composant StaticMesh (transform relatif identité), régler `User.PrestigeStrength` dans les paramètres utilisateur de son composant, lancer Simulate et comparer les forces. À N1 retirer le système. Observer à différents angles, en mouvement et avec différents éclairages. La prévisualisation isolée du Niagara Editor sans mesh source attaché ne suffit pas à valider l'échantillonnage.
- **Porte ARMEMENT-AURA01.2** : approbation de la direction B et, si nécessaire, retouche du taux/alpha avant raccordement. Raccorder ensuite l'opt-in et un unique scalaire au chemin canonique partagé, en neutralité de production. Vérifier le monde de preview Atelier/Examiner, les transforms, le culling, le passage N5→N1, la charge et la compatibilité des autres mesh dans les lots suivants. Ni rareté, ni pierres, ni enchantements ne sont introduits ici.

**État ARMEMENT-AURA01.1 : candidat natif fonctionnel en SIE, validation artistique propriétaire ouverte.** Ne pas activer en production avant ARMEMENT-AURA01.2–3. La recette ARM014.09 demeure acceptée.

## 7. ARMEMENT-AURA01.2 — Raccordement et recette dans l'atelier (30.12.2026)

**Décision propriétaire :** pas de montage manuel d'acteurs Niagara dans l'Outliner. L'atelier existant devient le banc interactif de la recette artistique, avant activation en production.

### Contrat de présentation

- `FGridWeaponVisual.PhysicalPrestige` porte la référence Niagara et `StrengthN5` (0–1). Une référence avec borne 0 est un candidat neutre. Le catalogue natif `DA_WeaponVisualCatalogue` comporte cette référence **uniquement** pour `VIS_StraightSword_01` et conserve une borne 0 ; les 21 autres profils restent non configurés.
- Le lecteur `UGridItemSubsystem` résout la couche en utilisant `GridItemLevel::Progress(Level)`, indépendamment du seuil des autres VFX, du matériau, du scintillement de butin et de la rareté. L'effet dérivé utilise l'identifiant réservé `PhysicalPrestige`. N1 et une force nulle omettent complètement l'entrée ; aucune modification des instances sérialisées ou des sauvegardes. Validation des valeurs finies, des bornes, de la présence du système/mesh et de l'absence de collision avec les effets authorés.
- `UGridItemVisualEffectsComponent` reste l'unique exécuteur partagé. Il détecte le paramètre float `User.PrestigeStrength`, l'injecte sur l'instance de Niagara et attache **le seul effet de prestige directement au composant de mesh**, afin que l'échantillonneur Attach Parent trouve sa source. Les autres Niagara conservent leur parent historique. Le composant est retiré à zéro ou N1 ; deux armes ne partagent pas leurs paramètres. Le rafraîchissement de l'objet monde actualise uniquement cette couche, sans modifier la politique historique des autres effets.
- `AGridItemPreviewActor` sert à l'atelier et à Examiner ; il consomme la même liste d'effets résolue. L'effet canonique est désactivé tant que la borne de production est 0. Examiner n'utilise pas les essais de l'atelier ; le raccordement positif est contrôlé en PIE par une projection transitoire de la fiche physique, sans modifier l'asset ou une sauvegarde.

### Utilisation directement dans l'atelier

1. Redémarrer l'éditeur UE après compilation. Fenêtre > Atelier d'objets ; rechercher **ARM014**, sélectionner l'épée droite.
2. Au-dessus des vues 3D, la ligne **Aura : essai local N5 (0–1)** apparaît uniquement si le profil possède un système de prestige. Elle démarre à 1 si le catalogue est neutre. Modifier l'intensité, valider la saisie ou relâcher le curseur. Le niveau de chaque vue multiplie cette borne par 0 / 0,25 / 0,50 / 0,75 / 1.
3. Sous chaque titre de vue, une case **Aura de prestige : x %** permet d'afficher/masquer l'effet de cette vue indépendamment, sans changer le matériau. Pour comparer uniquement l'aura, mettre A et B au même niveau puis décocher B ; pour comparer la progression, laisser les deux cases cochées et choisir deux niveaux.
4. Les commandes Studio / Torche / Donjon, rotation, zoom, pan et synchronisation A/B demeurent disponibles. Les essais de finition et de prestige coexistent. Le réglage N5 est commun aux deux vues afin de comparer la progression de manière cohérente ; chaque vue peut masquer l'aura seule.
5. **Référence catalogue** rétablit la borne canonique et les cases ; actuellement zéro. **Essai 100 %** restaure la proposition maximale et réactive les cases. Changer d'objet réinitialise l'essai pour ce profil. Le passage en PIE restaure la référence ; aucune écriture implicite et aucun transfert automatique vers le catalogue. Les textes de l'atelier sont des LOCTEXT locaux Slate, comme les contrôles de finitions existants ; aucun WBP, ST_UI ou texte runtime modifié.

Ne pas chercher l'aura expérimentale dans l'inventaire, Examiner ou au sol en production : leur lecteur est volontairement neutre. La recette artistique se fait dans l'atelier, sans Outliner. Garder Unreal au premier plan : le mode économie de CPU de l'éditeur suspend normalement l'animation des vues en arrière-plan. Les instructions historiques de montage SIE de la section 6 sont remplacées par cette recette. Une fois le réglage accepté, ARMEMENT-AURA01.3 authorera explicitement la borne ARM014, puis vérifiera les contextes effectifs et la charge GPU.

### Validation

Tests spécifiques : `Grimrock.RPG.ARMEMENT.Aura01.ProjectionAndLifecycle` (catalogue réel neutre, configuration isolée positive, indépendance, attachement, passage N5/N2/N4/N1 et visibilité), `Grimrock.Editor.Items.Inspection.PrestigeTrial` (projection A/B, neutralité, catalyseurs, valeur invalide), `Game.UI.Items.Inspection.PrestigeGPU` (vrai viewport de l'atelier, état actif Niagara, paramètre et captures), `Game.UI.Items.Inspection.PIEEvidence` (Examen canonique neutre, projection positive transitoire dans la vraie salle d'examen et fermeture).

Le test RHI (DX12) vérifie aussi le nombre total de particules émises après activation, et conserve trois instants de la simulation, avec une vraie lecture du viewport de l'atelier. Le banc unattended suspendait initialement le temps de preview (override « Background Process » de l'éditeur) : une instance active pouvait alors produire zéro particule. Il demande désormais explicitement les frames de temps réel et appelle le client de viewport existant, sans changer les préférences de l'utilisateur. Le viewport utilise le temps de sa simulation, comme l'éditeur Niagara natif ; le prestige utilise une simulation solo dans le monde EditorPreview seulement, pas dans le jeu. L'émission mesurée à pleine force était de 33, 43 puis 53 particules cumulées à 2,13 / 2,74 / 3,33 s, cohérente avec le taux de 16/s.

Captures natives non retouchées (mêmes finitions N5 et cadrage Studio dans le vrai viewport, un instant par cas) :

| N5 sans aura | N5 avec aura (force 1) |
|---|---|
| ![N5 témoin](AURA01_2_Atelier_N5_Sans.png) | ![N5 avec micro-éclats](AURA01_2_Atelier_N5_Avec.png) |

L'effet est volontairement ténu en Studio ; les éclats ponctuels sont visibles, notamment au voisinage du pommeau et de la poignée. La suffisance des écarts adjacents, leur lecture sous Torche et Donjon, la rotation et la direction artistique sont à valider interactivement.

Le premier enregistrement Python de la référence native n'avait pas persisté la structure dans le tableau du DataAsset ; la structure a été réassignée explicitement au tableau, enregistrée, puis rechargée avec succès dans une session indépendante. Le test vérifie le vrai catalogue et non un faux asset.

**Validation locale :** Development Editor UE 5.5.4 OK ; `Prestige` (+RHI) 2 réussis, 0 échec, rapport `TD04-20261230-163701`. `Grimrock.RPG.ARMEMENT.Aura01` : 1 réussi, 0 échec, rapport `TD04-20261230-163748`. `Game.UI.Items.Inspection.PIEEvidence` (+RHI) : 1 réussi avec avertissements, 0 échec, rapport `TD04-20261230-163802`. Isolation des sauvegardes confirmée à chaque exécution. Les contrôles PIE portent sur la salle d'examen et le raccordement positif transitoire ; la recette visuelle en jeu sur le catalogue activé sera effectuée en .3.

### Réception manuelle du propriétaire (31.12.2026)

**ARMEMENT-AURA01.2 : validé — 8/8 critères acceptés.** Le propriétaire a transmis la recette détaillée suivante, réalisée dans l'atelier sur ARM014 :

- [x] Comparer N5 avec aura / N5 sans aura.
- [x] Comparer N1 / N2.
- [x] Comparer N2 / N3.
- [x] Comparer N3 / N4.
- [x] Comparer N4 / N5.
- [x] Vérifier les éclairages Studio, Torche et Donjon.
- [x] Effectuer une rotation à 360°.
- [x] Vérifier la disparition complète de l'aura à N1.

Le SHA de référence `8c6fbdd2140e219f9de0e18505e0e586850d87c2` a obtenu SUCCESS pour `UE5.5.4/SilentTask`, `UE5.5.4/LocalAuto`, `UE5.5.4/InspectionGPU` et `UE5.5.4/InspectionPIE` : Development Editor et Shipping réussis, suite Grimrock 2 066 réussis sans avertissement et 49 avec avertissements, zéro échec et zéro non exécuté ; contrôles RHI atelier et Examiner en PIE réussis.

La direction artistique et la progression N1–N5 du candidat sont acceptées dans l'atelier ; la recette manuelle ne constitue pas encore une validation du catalogue activé en production. Aucune valeur nouvelle de force N5 n'a été explicitement communiquée. Le catalogue reste neutre (StrengthN5 = 0) à ce stade. ARMEMENT-AURA01.3 doit formaliser la borne retenue, activer uniquement ARM014, vérifier le rendu canonique dans les contextes prévus et mesurer le coût GPU avec plusieurs armes visibles.

Aucune activation des autres profils, aucune pierre, rareté, aura magique ni modification de combat, sauvegarde, sons, impacts, spatial ou finitions PBR dans ce lot de réception documentaire.


## 8. ARMEMENT-AURA01.3 — Activation définitive sur ARM014 (31.12.2026)

**Décision :** borne N5 = 1,00, correspondant à la pleine force du candidat B accepté lors de la recette 8/8. Le seul changement de données de production est `VIS_StraightSword_01.PhysicalPrestige.StrengthN5` (0 → 1) dans le DataAsset natif `DA_WeaponVisualCatalogue`. L'écriture a été effectuée par l'API Unreal, puis la résolution a été vérifiée dans des processus indépendants sur le vrai catalogue. Les 22 profils sont toujours présents ; seule ARM014 référence et active ce système de prestige. Les autres systèmes Niagara, les finitions PBR et les références existantes ne sont pas modifiés.

| Niveau | Force canonique | Composant de prestige |
|---|---:|---|
| N1 | 0,00 | Absent (matériau source exact) |
| N2 | 0,25 | Présent |
| N3 | 0,50 | Présent |
| N4 | 0,75 | Présent |
| N5 | 1,00 | Présent, taux nominal de 16 particules/s |

Le lecteur C++ et le chemin déjà raccordé en .2 restent l'autorité ; aucune nouvelle courbe, aucun code de production supplémentaire, ni duplication de mesh/texture/Niagara. L'atelier conserve les essais A/B sans modification du catalogue. Examiner et les objets du monde utilisent automatiquement la valeur persistée. Il n'y a ni aura de rareté, pierre, enchantement, lumière de gameplay, ni effet sur le combat, les sauvegardes, les sons, les impacts ou les conventions spatiales. Le N1 conserve le matériau d'origine et n'instancie aucune aura.

### Validation technique locale UE 5.5.4

- `TD04-20261231-081147` : Development Editor OK, `Grimrock.RPG.ARMEMENT.Aura01+Grimrock.Editor.Items.Inspection.PrestigeTrial` 2/2 réussis, zéro avertissement. Tous les niveaux armement du registre sont contrôlés, y compris l'absence de prestige sur les autres ARM. Les tests isolés de transition, restauration, indépendance des instances et A/B restent actifs.
- `TD04-20261231-081420` : Development Editor OK, `Game.UI.Items.Inspection.PrestigeGPU+Game.UI.Items.Inspection.PIEEvidence`, RHI DX12 réel, 2/2 réussis dont un avec avertissements. Le viewport de l'atelier utilise directement le catalogue N5 actif, N1 absent, et uniquement le témoin N5 sans aura est projeté localement. Émission cumulée vérifiée (32, 41 et 51 particules à 2,02 / 2,62 / 3,22 secondes).
- `TD04-20261231-081552` : Development Editor OK, `Game.UI.Items.Inspection.PIEEvidence`, RHI réel, 1/1 réussi avec cinq avertissements intentionnels de refus d'ouverture (classe, salle ou mesh manquant), zéro échec et aucun test non exécuté. Vérification de la force et du MID à chaque N1–N5 dans la salle native ; deux exemplaires N5/N1 introduits automatiquement dans l'inventaire isolé, examen et fermeture par les vraies actions d'inventaire, puis dépôt des deux objets dans le donjon et vérification de leur identité physique. Le Niagara de jeu reste groupé, non solo ; au N5, 19 particules cumulées en 1,31 s dans Examiner et 25 en 1,72 s après dépôt. N1 : absence du composant et identité du matériau d'origine. La caméra est restaurée à la fermeture ; la preview est détruite. Le banc de test, les objets ajoutés et la sauvegarde de recette sont transitoires. L'isolation des sauvegardes est confirmée par le harnais.
- Le contrôle Windows InspectionGPU inclut dorénavant aussi `PrestigeGPU` dans un processus séparé ; InspectionPIE couvre la recette canonique, le dépôt et le banc comparatif.

Captures natives de la scène d'examen en PIE par l'action d'inventaire (recadrage/réduction, aucun changement de couleurs ou de rendu) :

| N1 — sans aura | N5 — aura de prestige active |
|---|---|
| ![Examiner N1](AURA01_3_Examiner_N1.png) | ![Examiner N5](AURA01_3_Examiner_N5.png) |

Les micro-éclats N5 sont visibles notamment autour du pommeau et de la poignée. La salle utilise son exposition et son éclairage dynamiques normaux ; la réflexion PBR du N1 peut être très lumineuse. Ces captures ne constituent pas une comparaison photométrique des finitions, ni une preuve de disparition de tout reflet au N1 : c'est l'absence du composant Niagara et l'identité de matériau qui établissent la neutralité. Le rendu scène est capturé avant l'interface Slate. La capture de dépôt dans le donjon, naturellement brumeux, ne permet pas à elle seule d'isoler visuellement les micro-éclats ; la simulation et les identités des deux objets déposés sont contrôlées automatiquement. Les captures originales se trouvent dans `Saved/DevTemp/AURA013` (hors Git).

### Coût GPU indicatif avec 16 armes simultanées

Radeon RX 9070 XT, DX12, viewport PIE 3345 × 1405. Dans le monde PIE de L_Dungeon, le test crée un banc transitoire hors de la géométrie du donjon : 16 acteurs `AGridItemActor` N5 canoniques (8 × 2) visibles, caméra et lumière identiques, exposition fixée à EV100 3, supervision de la visibilité à chaque passe. Seule l'activation du composant de prestige change ; les matériaux N5 restent identiques. Mesure de la durée GPU de la frame par `RHIGetGPUFrameCycles(0)`, séquence ABBA, 120 frames de stabilisation puis 120 mesures par passe, sans readback pendant les mesures.

| Passe | Aura | Médiane (ms) | P95 (ms) |
|---:|---|---:|---:|
| 1 | Désactivée | 4,6013 | 4,6999 |
| 2 | Active | 4,6930 | 4,7801 |
| 3 | Active | 4,6882 | 4,7490 |
| 4 | Désactivée | 4,4014 | 4,4619 |

Moyenne des deux médianes : 4,501 ms sans aura, 4,691 ms avec aura, soit un écart indicatif de +0,189 ms (+4,2 %) pour 16 armes. La dérive entre les deux témoins (0,200 ms) est du même ordre que l'écart : ne pas déduire un coût exact par arme ni extrapoler à une autre machine. C'est la durée GPU de la frame entière, pas le coût isolé du Niagara ni un benchmark complet du donjon. Aucun signe de surcoût majeur dans cette expérience ; aucun seuil de performance général n'est imposé. La simulation est activée sur les 16 exemplaires et les meshes sont vérifiés à l'écran.

![Banc GPU de 16 épées N5 dans PIE](AURA01_3_Benchmark_16.png)

### Recette propriétaire et périmètre

La recette artistique de l'atelier 8/8 du 31.12.2026 reste acquise. L'activation technique est livrée ; le contrôle manuel de l'apparence en jeu (si souhaité) reste à consigner, sans en inventer le résultat. Aucun assemblage manuel dans l'Outliner n'est requis : le test PIE effectue automatiquement les manipulations d'inventaire, d'examen et de dépôt. Pour reproduire le test sur le projet compilé, éditeur fermé :

```powershell
.\Scripts\ValidateUE.ps1 -EngineRoot D:\UE_5.5 -SkipBuild -AutomationFilter 'Game.UI.Items.Inspection.PIEEvidence' -UseRHI
```

Les cinq modifications locales préexistantes du propriétaire (trois textures LongSword, son Static Mesh et L_Dungeon) ont été exclues du lot et leurs empreintes SHA-256 vérifiées. La recette artistique ARM014.09 demeure acceptée ; aucune activation généralisée des autres ARM. La rareté, les pierres et les enchantements restent des chantiers distincts.

### Consolidation des tests de non-régression Windows (31.12.2026)

Le premier SHA publié `5df51267cf2bfcb5eff6886ed4795e8030fa1bc6` a obtenu SilentTask SUCCESS, mais LocalAuto FAILURE : 2 064 tests réussis sans avertissement, 49 avec avertissements, 2 échecs, 0 non exécuté. La première erreur (`Grimrock.Items.Inspection.FittingsProgression`) était un ensure Unreal `MyOwnerWorld` : des fixtures créaient un acteur avec `NewObject` sans vrai monde, ce qui n'est plus valable quand il instancie effectivement un composant Niagara. Les trois occurrences de fixtures ARM014 concernées utilisent désormais des acteurs spawnés dans un monde de jeu isolé ; les assertions de matériaux restent intactes. La seconde (`Grimrock.RPG.ARM.CLEAN06_4X37.NativeArmWorldProfileStaging`) comparait N5 à la liste authored brute sans la projection de la couche prestige. La comparaison vérifie désormais l'ensemble des effets dérivés de la même source visuelle, sans masquer les autres effets ni relâcher la neutralité N1.

Aucun asset ni code runtime n'a été changé par ce correctif ; la borne de prestige et les preuves RHI ci-dessus restent les mêmes. Revalidation locale : Development Editor UE 5.5.4 OK, rapport `TD04-20261231-082050`, filtres Inspection, LevelFinishes, Aura01, NativeArmWorldProfileStaging et PrestigeTrial : 11/11 réussis sans avertissement, 0 échec, sauvegardes isolées. Nouvelle validation Windows via un commit correctif sur master, sans réécrire le SHA déjà publié. Les statuts de ce nouveau SHA font autorité pour clôturer la livraison technique.
