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
