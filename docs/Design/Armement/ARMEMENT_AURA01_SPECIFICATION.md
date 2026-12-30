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
