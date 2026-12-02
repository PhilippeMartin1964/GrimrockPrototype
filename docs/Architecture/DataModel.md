# Modèle de données global — GrimrockPrototype

## DATA-MODEL-GLOBAL01 — référence entité-relation

[**DataModel.svg — modèle global entité-relation**](DataModel.svg) constitue la référence graphique transversale de l’application. Il couvre neuf domaines et contient 123 entités ou types logiques et 162 relations annotées. Le diagramme est vectoriel, en thème sombre, avec texte sélectionnable, XML indenté et métadonnées JSON de disposition. Référence des sources : [`8de316131e64`](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/8de316131e6420d5f474f30b895ba8c0febdb5ab), 02.12.2026.

Il décrit les structures existantes, et non un schéma SQL à implémenter. Les attributs sont sélectionnés : les agrégats, champs de présentation secondaires et variantes complexes ne sont pas tous développés. Les identités logiques `PK` et jointures `FK` n’impliquent pas de nouvelles propriétés ni une contrainte SQL ; les identifiants de map ou d’index sont signalés comme tels. `REF` désigne une référence d’asset. Les cardinalités portent sur les relations valides ; les valeurs C++ embarquées existent parfois même quand elles ne contiennent aucun objet logique valide (slots, curseur, état de placement de monstre).

### Domaines et sources vérifiées

| Panneau | Domaine | Entités / types | Relations | Sources C++ principales (sous `Source/GrimrockPrototype/Public/`) |
| --- | --- | ---: | ---: | --- |
| A | Donjon, niveaux et géométrie | 13 | 25 | `Core/GridDungeonAsset.h`, `Core/GridLevelAsset.h`, `Core/GridTypes.h`, `Core/GridBoundary.h`, `Core/GridLevelPlacementTypes.h`, `Runtime/GridDoorSystemComponent.h`, `Runtime/GridActivationComponent.h`, `Runtime/Map/GridMapReadModel.h` ; module `GrimrockPrototypeEditor` |
| B | Objets du décor, énigmes et scripts | 14 | 14 | `Core/GridWorldObjectDefinitionAsset.h`, `Core/GridObjectBehavior.h`, `Core/GridLevelPlacementTypes.h`, `Core/GridDungeonTrapTypes.h`, `Core/GridObjectPaletteAsset.h`, `Core/GridLogicTypes.h`, `Core/GridLevelVariableTypes.h`, `Core/GridTypes.h` |
| C | Personnages, classes et progression RPG | 12 | 14 | `Runtime/GridInventoryTypes.h`, `RPG/RPGCharacterTypes.h`, `RPG/RPGRaceAsset.h`, `RPG/RPGClassAsset.h`, `RPG/RPGSkillAsset.h`, `RPG/RPGSkillTypes.h`, `RPG/RPGStoryCompanionAsset.h` |
| D | Registre des objets, armement et actions | 18 | 26 | `Runtime/Items/GridItemDefinitionAsset.h`, `Runtime/Items/GridItemCatalogues.h`, `Runtime/Items/GridItemSubsystem.h` |
| E | Groupe, inventaire et possession physique | 9 | 13 | `Runtime/GridInventoryTypes.h`, `Runtime/GridPartyInventoryComponent.h`, `Runtime/GridReadableContentAsset.h` |
| F | Monstres, initiative et combat | 13 | 14 | `Runtime/Monsters/GridMonsterDefinitionAsset.h`, `Runtime/Monsters/GridMonsterCategoryAsset.h`, `Runtime/Monsters/GridMonsterTypes.h`, `Runtime/Combat/GridCombatTypes.h`, `Runtime/Combat/GridTurnManagerComponent.h` |
| G | Magie, statuts et alchimie | 11 | 13 | `Magic/GridSpellDefinitionAsset.h`, `Magic/GridSpellTypes.h`, `Magic/GridSpellbookTypes.h`, `Magic/GridPartySpellbookComponent.h`, `RPG/RPGRecipeCatalogAsset.h`, `RPG/StatusEffects/GridStatusEffectDefinitionAsset.h`, `RPG/StatusEffects/GridStatusEffectTypes.h` |
| H | Session, sauvegarde et états durables du donjon | 18 | 28 | `Runtime/GrimrockGameInstance.h`, `Save/GrimrockPartySaveGame.h`, `Runtime/GridDungeonRuntimeState.h`, `Runtime/Combat/GridCombatTypes.h` |
| I | Quêtes, cartographie et projections de lecture | 15 | 15 | `Quests/GridQuestDefinitionAsset.h`, `Quests/GridQuestTypes.h`, `Quests/GridQuestSubsystem.h`, `Runtime/Map/GridMapExplorationState.h`, `Runtime/Map/GridMapReadModel.h`, `Runtime/GridEventFeedTypes.h`, `Runtime/GridEventFeedSubsystem.h`, `Runtime/Items/GridItemSubsystem.h`, `Runtime/Inspection/GridItemInspectionTypes.h` |

### Lecture du diagramme

Les couleurs distinguent les données statiques, états/snapshots, projections, services/runtime et types associés. Les 162 relations sont tracées directement entre les 123 fiches, y compris les relations inter-domaines : traits orthogonaux, cardinalités aux extrémités et rôle sur le trait. Les losanges verts indiquent la composition, les flèches grises les références, les pointillés ambre les projections et les triangles bleus l’héritage (sans cardinalité). Les croisements ne constituent pas des jonctions. Le routage élargit les couloirs entre blocs ; aucun tableau de relations sous les panneaux. Les rôles complets sont également conservés dans les titres SVG et les métadonnées. L’héritage détaillé des objets et les méthodes restent dans [InventoryItemsUML.svg](InventoryItemsUML.svg).

Les autorités statiques ne sont pas des copies durables : `DA_ItemSystem` et les catalogues, les définitions RPG, niveaux, monstres, sorts et quêtes fournissent leurs données ; les états de possession et de niveau portent les mutations. Le combat en cours (ordre, points d’action, actions en file) n’est pas un agrégat SaveGame v27. Le grimoire projette `FGridCharacterInventoryState::KnownSpellIds`, sans stockage parallèle. Les états du monde, la carte explorée, les objets et les monstres sont représentés par leurs snapshots réels. Le champ durable de quête et les APIs de snapshot existent, mais le raccordement au Pawn et l’enregistrement à l’échelle du donjon restent suspendus : voir [feuille de route](../Design/PROJECT_COMPLETION_ROADMAP.md#fonctionnalités-partielles-et-travaux-déjà-définis). Le journal HUD n’est pas présenté comme une sauvegarde de journal de quêtes. Le catalogue de recettes constaté ne prouve pas une mécanique de fabrication complète.

La planche ne prétend pas inventorier tous les champs de chaque classe, toutes les structures de rendu ni chaque fonction de service. Les données purement graphiques d’UMG, Niagara, audio, géométrie de rendu et animation restent référencées par les types métier. L’architecture de modules, les services d’exécution et leurs responsabilités sont détaillés dans la [carte du projet](Maps/GRIMROCK_PROJECT_MAP.md).

### Clés spatiales et dépendances techniques

Le contrôle des 119 fiches initiales a identifié exactement deux blocs isolés : `FGridEdgeKey` et `FGridBoundaryKey`. Les deux types sont utilisés ; aucun retrait de code n’est justifié. Quatre consommateurs et douze dépendances vérifiées sont ajoutés au panneau A (123 fiches, 162 relations au total). Les dépendances techniques n’ont pas de cardinalité de possession ; le trait pointillé indique une utilisation ou une dérivation et non une propriété persistante.

- `FGridEdgeKey` : clé orientée (X, Y, Edge), utilisée par les trois index de `UGridDoorSystemComponent`, par `UGridActivationComponent::InteractableObjectIdByEdge` et par l’index local `DoorByEdge` de `FGridMapReadModelBuilder::BuildTileView`. Les coordonnées des placements alimentent ces index.
- `FGridBoundaryKey` : clé canonique de frontière physique, utilisée par `AGridLevelEditorActor::ValidateCurrentLevel` et `RemoveObjectsConflictingWithPlacementInternal` (module éditeur). Les deux orientations d’une frontière sont normalisées par `MakeCanonical`. Le type n’est pas un état de sauvegarde.
- Le constructeur de carte produit `FGridMapTileView` et `FGridMapFloorView` et peut recevoir le système de portes actif. Le système de portes et l’activation indexent les placements `FGridWorldObjectInstance` sans devenir propriétaires des données.

Sources de contrôle supplémentaires au commit `20f708490bbd` : `Private/Runtime/GridDoorSystemComponent.cpp`, `Private/Runtime/GridActivationComponent.cpp`, `Private/Runtime/Map/GridMapReadModel.cpp` sous `Source/GrimrockPrototype/` ; `GridLevelEditorActor_Validation.inl` et `EditingObjectsLinks/GridLevelEditorActor_EditingObjectsLinks_01.inl` sous `Source/GrimrockPrototypeEditor/Private/EditorTools/GridLevelEditorActorParts/`. Voir aussi [ALIGN_B5_PLACEMENT_FINAL.md](ALIGN_B5_PLACEMENT_FINAL.md) pour l’unification topologique envisagée, non réalisée.

Contrôle de connectivité : aucun bloc isolé après correction. Ce contrôle ne constitue pas un audit exhaustif de code mort ni de toutes les dépendances possibles.

### Maintenance

À chaque évolution de schéma significative, mettre à jour le panneau concerné, ses jointures et le SHA de référence. Les métadonnées `editable-global-er` contiennent les fiches, champs, relations, coordonnées et tracés orthogonaux ; elles documentent la disposition, sans devenir une autorité runtime. Ne pas réintroduire les deux anciens SVG centrés sur les objets. Le présent DataModel.svg est une nouvelle planche globale, distincte de l’ancien fichier homonyme archivé dans Git. Le modèle détaillé des objets ci-dessous conserve son périmètre et sa propre référence de déclarations C++.

---

## Modèle relationnel détaillé des objets — architecture active

Référence des déclarations C++ au commit `26308853f77a817512d06ae391512c562021baee`. L’audit natif CLEANUP06 a confirmé 48 définitions, 82 archétypes et 1 640 profils, dont 260 passifs. La [consolidation](../Technical/Consolidation.md) conserve les preuves historiques de Shipping et de persistance. Consulter le [diagramme UML de référence](InventoryItemsUML.svg), diagramme spécialisé de référence des objets inventoriables. La présente description textuelle complète l’UML avec les cardinalités, la persistance, les placements et les extensions envisagées.

## Lecture du modèle

L’architecture actuelle intègre ITEM-ARCHITECTURE-OPT01, clôturé au [commit 53292308](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/53292308d5f0b100d6399ce0bb7ee8f887eee4a2). Les 53 assets du registre sont organisés sous `Items/`. Les 53 anciens chemins restent couverts en Shipping par des Core Asset Redirects exacts (les `UObjectRedirector` ne sont pas embarqués comme packages IoStore) et 50 Primary Asset IDs historiques sont protégés par alias. Les identités métier restent inchangées.

Les définitions et catalogues constituent l’autorité statique ; les instances portent exclusivement l’état physique et mutable ; les projections de lecture sont transitoires. Les deux formes mécaniques d’action coexistent par décision explicite, mais la présentation authorée est unique. Les extensions futures de la section F restent conceptuelles.

Les termes `PK` et `FK` désignent des identités logiques, pas une base SQL. Les compositions de valeurs et les associations d’assets sont distinctes ; les sous-structures embarquées n’ont pas de clé autonome inventée. Pour les classes, relations et champs sélectionnés, consulter [InventoryItemsUML.svg](InventoryItemsUML.svg), vectoriel, en thème sombre, avec XML indenté et métadonnées de disposition. Les anciens schémas et leurs sources Graphviz sont consultables uniquement dans les références historiques en fin de document.

## A — Identités, définitions et registre

`UGridItemSystemAsset`, matérialisé par `DA_ItemSystem`, référence les définitions et quatre catalogues globaux. `UGridItemSubsystem` charge cette racine depuis `ConfiguredItemSystem`, la valide une fois par GameInstance et construit `ItemIndex`. Les vues `FGridResolvedItem` et `FGridResolvedBoundAction` sont transitoires. Une identité ou un niveau inconnu échoue explicitement ; aucune ancienne définition ne doit compléter un objet enregistré.

La base abstraite `UGridItemDefinitionAsset` contient exactement les cinq champs communs `ItemId`, `DisplayName`, `Description`, `WeightKg`, `Tags`. Une définition d'armement ajoute seulement `ArchetypeId`. La racine référence aujourd'hui **48 définitions**, dont **22 armements** ; ce n'est pas le nombre d'archétypes du catalogue.

| Classe concrète actuelle | Assets | Champs propres / rôle |
| --- | ---: | --- |
| `UGridArmamentDefinitionAsset` | 22 | `ArchetypeId`, jointure vers le catalogue ARM |
| `UGridNonArmamentDefinitionAsset` directement | 22 | `MaxStack`, `ActionBindings`, visuels, lecture, lumière et physique non ARM |
| `UGridAmmoDefinitionAsset` | 1 | `AmmoKindId` |
| `UGridOtherEquipmentDefinitionAsset` | 3 | `EquipmentSlots`, `Bonuses`, `HandPolicy`, `Resistances`, `EquippedMesh` |
| **Total** | **48** | Identité de base commune |

Les munitions et autres équipements héritent de `UGridNonArmamentDefinitionAsset`, qui porte `MaxStack` (défaut 1) et `ActionBindings` pour tous les objets non ARM. Les anciennes sous-classes GenericStackable et Consumable sont retirées ; les redirections nécessaires protègent les références historiques. La classification ne confère pas une autorisation d’action. L’ancienne entité `GENERIC_ITEM_VISUAL` correspond aux champs visuels de cette classe.

Sous `Content/GrimrockPrototype/Core/DataAssets/Items/`, `DA_ItemSystem` référence quatre catalogues dans `Catalogues/` et 48 définitions dans `Definitions/`. La compatibilité couvre 53 anciens chemins d’objet, 50 alias Primary Asset IDs et deux redirections de type Primary Asset. Cinq redirections de classe couvrent les trois renommages historiques et les deux classes d’objets regroupées par OPT01. Les deux Readables restent protégés par le contrat de persistance. Les types Asset Manager `GridCanonicalWeaponCatalogueAsset` et `GridCanonicalWeaponVisualCatalogueAsset` conservent leurs noms de compatibilité.

## B — Armement, progression et classes

`DA_WeaponCatalogue` contient **82 archétypes** et **6 préférences de classe**. Les 22 définitions ARM actuelles n'en matérialisent qu'une partie ; la présence d'une ligne numérique ne prouve pas sa disponibilité complète en gameplay. Le rapport natif de retrait résout 466 couples objet/niveau : 22 × 20 ARM + 26 non ARM au niveau zéro.

`FGridWeaponArchetype` porte l'autorité mécanique : `Kind`, `HandPolicy`, `AttackSourceSlots`, type/sous-type de dégâts, attribut d'échelle, précision, PA, portée, N1, croissance, réactions, projectile, affinités et bindings d'actions. `bHandAndKindProven` constitue un garde explicite. Équiper en main gauche ne confère pas automatiquement une attaque en main gauche.

La progression N1..N20 est une projection des bases `DamageDiceN1`, `PhysicalArmorN1`, `MagicalArmorN1` et de cinq `FGridWeaponIntegerGrowthRule`. Chaque règle contient `StepEveryLevels`, `StepAmount` et ses `Exceptions` ; chaque exception est `FGridWeaponGrowthException { ItemLevel, Value }`, correction absolue. Le `StatKey` et le champ `MaxLevel_20` de l'ancien SVG n'existent pas. La règle contenante identifie la statistique ; les bornes de niveau sont un contrat de résolution.

Les affinités sont `PrimaryClassId`, `SecondaryClassIds`, `SecondarySourceLabel` dans l'archétype. Les six `FGridClassPreference` sont des descriptions/conseils de classe dans le catalogue. Il n'existe pas de table `CLASS_AFFINITY` avec enum `RecommendationTier`. Ces conseils ne sont pas des prérequis d'équipement.

`FGridReactionPolicy` porte `ReactionId`, `Trigger`, `Chance`, `Absorption`, sans `ReactionKind` ou `AbsorptionPolicy`. Le projectile mécanique porte activation, paramètres de lancer générique, vitesse, arc, durée et décalage de retombée ; la collision relève des acteurs et de leurs politiques, sans champ `CollisionBehavior` dans cette structure.

## C — Autorités visuelles

`DA_WeaponVisualCatalogue` contient `ArchetypeBindings`, `VisualProfiles`, `ActionIcons`. Une liaison joint `ArchetypeId` à `VisualId`. Le profil possède icône d'objet, meshes monde/équipé/décoration, transformations, finitions, lumière, VFX permanents, scintillement et projectile visuel. `ProjectileAppearance` distingue pose, axes, rotation stable/tumble/spin ; la balistique reste dans le domaine mécanique.

`ActionIcons` est une map de **12 catégories** `EGridEquippedWeaponActionIconKind` vers des textures. Cette map n'est ni une définition d'action ni l'icône de l'objet. L'ancienne palette `DA_EquippedWeaponActionIcons` est retirée ; son absence est contrôlée par Automation. Une catégorie d'icône est dérivée, sans relation FK persistée depuis chaque binding.

Les noms de propriétés exacts remplacent `VisualBindings`, `CosmeticProgression`, `ProjectileVisual` et `IdleLightAndVFX` du SVG initial : respectivement `ArchetypeBindings`, `LevelFinishIds`/décoration, `ProjectileMesh`/`ProjectileAppearance`, `LightEmitter`/`VisualEffects`/scintillement. Le `WorldSparkle*` du SVG abrège les propriétés explicites `bEnableWorldSparkle`, `WorldSparkleMaterial`, `WorldSparkleColor`, `WorldSparkleIntensity`, `WorldSparkleSpeed`, `WorldSparkleVariation`.

## D — Actions, effets et présentation

Un `FGridItemActionBinding` appartient à un archétype ARM ou à une définition non ARM. Chaque binding contient seulement `ActionId` et `PresentationId`.

`DA_ActionCatalogue` possède deux collections effectivement utilisées : `Actions` (`FGridAction`) et `DetailedActions` (`FGridRuntimeAction`, contenant `FGridCombatActionDefinition`). La validation cherche l'identité dans les formes autorisées ; `ResolveDetailedNonArmAction` exige la forme détaillée, valide sa présentation et son identité. La preuve native constate 14 actions détaillées. Le maintien des deux formes mécaniques disjointes est une décision approuvée d’OPT01.4–5 : elles ne représentent pas deux copies d’une même action. Une unification ultérieure nécessiterait une nouvelle décision, la préservation intégrale des propriétés détaillées et des valeurs ARM dérivées du niveau, ainsi qu’une preuve de parité ; elle n’est pas un reliquat de la migration.

L'action compacte possède `Kind`, `Targeting`, les flags de portée/ligne de vue, `SourceItemQuantityCost`, `ManaCost`, `CooldownRounds`, `WeaponDamagePercent`, `Effects`. Chaque `FGridActionEffect` possède `Kind`, `Magnitude`, `StatusId` ; le `TypedPayload` initial n'existe pas ici. Le catalogue valide la présence de `StatusId` pour les opérations de statut, pas une table SQL de statuts. `UGridStatusEffectDefinitionAsset` utilise **`EffectId`**, avec durée, cumul, tags, contrôle, périodicité, modificateurs et réactions. Les formes détaillées ont leurs propres payloads et références de statuts : ne pas prétendre qu'une simple chaîne remplace tous ces mécanismes.

`DA_ActionPresentationCatalogue` contient une collection `Presentations` composée de `FGridActionPresentation`. L’ancienne collection `DetailedPresentations` a été migrée puis retirée ; `FGridPlayerAttackPresentationProfile` reste une projection runtime, pas une deuxième forme authorée. Le profil porte le mouvement, les temporisations, les offsets et les canaux audio et VFX. Il décrit les événements rendus. Les autorisations d’action et les valeurs mécaniques proviennent des bindings et du catalogue d’actions.

Le tooltip d'inventaire délègue depuis `WBP_ItemTooltip.InitFromInventorySlot` à `UGridItemTooltipWidget::PresentFromInventorySlot`. La vue du slot fournit les textes, poids, caractéristiques et comparaisons à partir du registre actif et de l'instance. Le Designer conserve la mise en forme.

## E — Instances, possession et persistance

La clé d'une instance est `FGridItemInstance.RuntimeObjectId` (`FGuid`). Sa référence de définition s'appelle **`ItemDefinitionId`**, jointe à `ItemId`. `ItemLevel` appartient à l'objet physique ; il est distinct du niveau RPG du personnage. La résolution exige ARM N1..N20 et non ARM N0, même si `FGridItemInstance::IsValid` n'effectue qu'un contrôle structurel N0..N20.

L'instance conserve quantité, propriétaire, emplacement, réserves de protection déjà absorbées, lumière, position et variantes de lecture. Elle ne conserve plus de nom/poids/profil N1 servant d'autorité parallèle. Les deux réserves `AbsorbedEquipmentPhysicalArmor` et `AbsorbedEquipmentMagicalArmor` survivent aux transferts ; leur solde est recalculé depuis l'autorité statique et l'état dépensé.

`FGridPartyInventoryState` agrège personnages actifs, équipements, réserve de personnages et curseur. Un objet physique doit avoir une localisation cohérente : inventaire, équipement, curseur, monde ou réceptacle. `EGridItemOwnerType` comporte aussi `None`, `HeldBySelectedCharacter`, `Removed` ; ce sont des états du modèle, pas de nouveaux conteneurs à créer. Les slots stockent des valeurs d'instance ; l'unicité de possession repose sur les services de transfert et leurs validations, pas sur une référence UObject unique.

`FGridCharacterEquipmentState` possède 18 slots hors `None`. Un objet à deux mains occupe sa source physique et réserve virtuellement la seconde main : ne pas y créer un second GUID, une quantité ou une attaque. La hotbar référence l'action et, pour l'équipement, le GUID et l'emplacement source ; elle ne possède pas une nouvelle instance.

`UGridLevelAsset.LooseItemInstances` et `ItemSpawns` contiennent `ItemId`, niveau, quantité, identité de placement et coordonnées ; le placement libre ajoute transformation locale et lecture. Les réceptacles, serrures, loot et kits initiaux utilisent aussi les identités canoniques : ces producteurs ne sont pas de nouvelles autorités de définition. Les snapshots `FGridRuntimeItemState`, `FGridPendingWorldItemState`, `FGridRuntimeReceptacleState` sont agrégés par `FGridLevelRuntimeState`, puis `FGridDungeonRuntimeState`.

`UGrimrockPartySaveGame::CurrentSaveVersion = 27` exige la version exacte et valide les états au chargement. Il contient inventaire, donjon, champ durable des quêtes, ordre des portraits, position du groupe et horloge logique. La liaison de capture et de restauration des quêtes au Pawn reste [suspendue](../Design/PROJECT_COMPLETION_ROADMAP.md#fonctionnalités-partielles-et-travaux-déjà-définis). Le niveau RPG et des projections de personnage sont reconstruits ; les vues résolues d'objet et les catalogues ne sont pas des données persistées dans les instances.

**Exception de lecture à préserver :** `ReadableContentAsset` et `ReadableContentId`, plus les overrides d'instance, restent distincts du `ReadText` par défaut. Les assets `DA_BookPage_Test` et `DA_Scroll_Test` sont encore nommés dans les sauvegardes privées v27 ; leur ancienneté ne justifie pas leur suppression. La recette finale ARM-CLEAN06 a validé les sept sauvegardes v27, dont les deux versions plus récentes, ainsi que Save/Continue en PIE et Shipping. Le contrôle ultérieur CLEANUP04-B.1 a confirmé le chargement, la reconstruction et les round-trips sur sept copies isolées. Les originaux ont été préservés.

## Cardinalités entre panneaux

| Relation logique | Cardinalité et contrainte |
| --- | --- |
| Sous-système → racine | 0 ou 1 racine validée par GI ; une tentative de configuration |
| Racine → catalogue de chaque rôle | Exactement 1 pour chaque rôle après validation |
| Racine → définitions | 1 → 0..n structurellement ; 48 présentes, `ItemId` unique |
| Définition ARM → archétype | 0..n définitions → 1 archétype ; pas de catalogue dans chaque définition |
| Instance / placement → définition | 0..n → 1 définition connue ; une identité absente est une erreur |
| Archétype → binding visuel | 1 binding pour chaque archétype effectivement pris en charge ; les 82 lignes ne garantissent pas 82 objets prêts |
| Binding visuel → profil | 0..n → 1 profil existant ; `VisualId` unique dans les profils |
| Munition → kind | Une munition par `AmmoKindId` enregistré ; les doublons sont refusés |
| Archétype → kind requis | 0..n → 0..1 ; un kind requis doit être enregistré |
| Propriétaire d'actions → bindings | 1 → 0..n ; un binding résout action et présentation par leurs IDs |
| Personnage → équipement | Un état d'équipement actif associé par index ; un emplacement possède au plus une instance physique |
| Instance → contenu lisible | 0..n → 0..1 asset ; overrides éventuels dans l'instance |

## F — Équipement futur : extension documentaire

La gamme d'armures et vêtements n'est pas implémentée. Le socle générique d'équipement l'est, avec trois objets non ARM : torche, shuriken et pierre. Aucun asset actuel de casque, vêtement ou bijou n'est déduit de la présence d'un slot.

| Famille proposée | Slots déjà déclarés compatibles conceptuellement |
| --- | --- |
| Armure légère, intermédiaire, lourde | Catégorie de protection ; choisir ensuite `Chest`, `Legs`, etc. selon la pièce |
| Vêtements | `Shirt`, éventuellement `Chest` / `Legs` selon règle de couches à définir |
| Casques | `Head` |
| Épaulières | `Shoulders` |
| Protections corporelles | `Chest`, `Legs` ; aucune occupation de plusieurs slots implicite |
| Brassards / gants | `Bracers` / `Gloves` |
| Ceintures / bottes / capes | `Belt` / `Feet` / `Cloak` |
| Anneaux | `Ring1` ou `Ring2`, une même définition peut accepter les deux |
| Amulettes | `Amulet` |
| Accessoires | `Talisman`, `QuickSlot1`, `QuickSlot2` selon leur usage ; les mains restent régies par `HandPolicy` |

**À réutiliser :** les cinq champs communs, `RuntimeObjectId`, `EquipmentSlots`, `Bonuses`, `Resistances`, `EquippedMesh`, réserves dépensées et services de possession. `FGridEquipmentStatBonus` fournit déjà six attributs, santé/mana maximum, charge et protections physique/magique. `FGridDamageResistanceSet` couvre physique, feu, glace, foudre, poison, sacré, nécrotique et arcane. Ne pas créer un second registre ou dupliquer poids, noms, icônes et protections sur l'instance.

**À définir ultérieurement :** catégorie/sous-catégorie explicite, qualité, prérequis, éventuelle progression des équipements non ARM, bonus de compétences, passifs conditionnels, conditions de cumul/retrait, conflits de couches corporelles et variantes visuelles. Les tags actuels ne constituent pas un schéma validé de ces nouvelles propriétés. Une qualité fixe appartiendrait à la définition/variante ; une qualité tirée ou modifiée nécessiterait un état d'instance et une politique de sauvegarde. Ce choix n'est pas arrêté.

Le niveau physique non ARM est aujourd'hui strictement zéro : appliquer une progression de niveau aux futures armures exigerait une évolution explicite du contrat, des validateurs et de la persistance. Les passifs/réactions ARM et les modificateurs de statuts existants ne prouvent pas un mécanisme générique d'effets au port d'une armure. Toute extension durable devra avoir une autorité unique, une version et une conversion sur copies ; aucun de ces travaux n'est engagé ici.

## Sources de contrôle

Les chemins suivants sont relatifs à la racine du dépôt :

- `Source/GrimrockPrototype/Public/Runtime/Items/GridItemDefinitionAsset.h` : héritage, cinq champs, spécialisations et slots.
- `Source/GrimrockPrototype/Public/Runtime/Items/GridItemCatalogues.h` et son `.cpp` privé : catalogues, structures, validations et jointures.
- `Source/GrimrockPrototype/Public/Runtime/Items/GridItemSubsystem.h` et son `.cpp` privé : configuration, niveaux, projection et actions détaillées.
- `Source/GrimrockPrototype/Public/Runtime/GridInventoryTypes.h` : instance, possession, résistances, bonus et 18 slots.
- `Source/GrimrockPrototype/Public/Runtime/Combat/GridWeaponProgressionTypes.h` : règles de croissance partagées et profil de niveau, détachés de la classe de catalogue historique.
- `Source/GrimrockPrototype/Public/Core/GridLevelAsset.h`, `GridLevelPlacementTypes.h`, `Runtime/GridDungeonRuntimeState.h` : placements et snapshots.
- `Source/GrimrockPrototype/Public/Save/GrimrockPartySaveGame.h` et son `.cpp` privé : version et contrôles de chargement.
- `Source/GrimrockPrototype/Public/RPG/StatusEffects/GridStatusEffectDefinitionAsset.h` : identité `EffectId` et payloads de statut.
- `Config/DefaultGame.ini` : chemin de `DA_ItemSystem` et alias des Primary Asset IDs. Les assets actifs résident sous `Content/GrimrockPrototype/Core/DataAssets/Items/`.

Les packages source de la racine et des deux catalogues conservent leurs anciens imports actifs. Unreal les résout par Core Redirects au chargement. Les packages cuisinés utilisent les noms réfléchis définitifs des deux catalogues. L'inspection binaire statique seule ne prouve pas les valeurs de chaque propriété : la suite native réussie sur le SHA de référence et le rapport natif privé complètent cette vérification. Aucun commandlet de conversion ou de réparation n'a été exécuté pour CLEANUP01.

## Traçabilité historique des 29 entités du SVG initial

Les noms relationnels de l’ancien SVG sont conservés comme repères historiques, et non comme types à créer ; les correspondances ci-dessous désignent les porteurs C++ actuels. Les champs obsolètes sont expliqués dans les sections A à E.

| Entité initiale | Correspondance actuelle / porteur |
| --- | --- |
| `ITEM_SYSTEM` | UGridItemSystemAsset · DA_ItemSystem |
| `ITEM_DEFINITION` | UGridItemDefinitionAsset · abstraite |
| `WEAPON_CATALOGUE` | UGridWeaponCatalogueAsset |
| `WEAPON_VISUAL_CATALOGUE` | UGridWeaponVisualCatalogueAsset |
| `ACTION_CATALOGUE` | UGridActionCatalogueAsset · DA_ActionCatalogue |
| `PRESENTATION_CATALOGUE` | UGridActionPresentationCatalogueAsset |
| `ARMAMENT_DEFINITION` | UGridArmamentDefinitionAsset · 22 assets |
| `CONSUMABLE_DEFINITION` | UGridNonArmamentDefinitionAsset · ActionBindings |
| `AMMO_DEFINITION` | UGridAmmoDefinitionAsset · 1 asset |
| `OTHER_EQUIPMENT_DEFINITION` | UGridOtherEquipmentDefinitionAsset · 3 assets |
| `GENERIC_ITEM_VISUAL` | UGridNonArmamentDefinitionAsset · 22 assets directs |
| `WEAPON_ARCHETYPE` | FGridWeaponArchetype |
| `ITEM_ACTION_BINDING` | FGridItemActionBinding |
| `AMMO_KIND` | FName AmmoKindId / RequiredAmmoKindId |
| `CLASS_AFFINITY` | Champs de FGridWeaponArchetype |
| `LEVEL_PROGRESSION` | N1 + 5 FGridWeaponIntegerGrowthRule |
| `REACTION_POLICY` | FGridReactionPolicy |
| `PROJECTILE_POLICY` | FGridProjectilePolicy |
| `PROGRESSION_EXCEPTION` | FGridWeaponGrowthException |
| `VISUAL_BINDING` | FGridWeaponVisualBinding |
| `VISUAL_PROFILE` | FGridWeaponVisual |
| `ACTION_ICON` | EGridEquippedWeaponActionIconKind → texture |
| `ACTION_DEFINITION` | FGridAction |
| `ACTION_EFFECT` | FGridActionEffect |
| `STATUS_EFFECT_ASSET` | UGridStatusEffectDefinitionAsset |
| `PRESENTATION_PROFILE` | FGridActionPresentation |
| `ITEM_INSTANCE` | FGridItemInstance |
| `LEVEL_ASSET` | UGridLevelAsset · DA_GridLevel_* |
| `ITEM_PLACEMENT` | FGridLooseItemInstance / FGridItemSpawnInstance |


## Complément UML — objets inventoriables (02.12.2026)

[InventoryItemsUML.svg](InventoryItemsUML.svg) est le diagramme spécialisé de référence des objets inventoriables et complète le présent modèle relationnel textuel. Référence des déclarations C++ : `26308853f77a817512d06ae391512c562021baee`. Quatre panneaux : A héritage des définitions, B possession et états physiques, C catalogues partagés, D résolution et lectures transitoires. Les membres présentés sont sélectionnés (notamment pour les structures secondaires et les états de personnage) ; les regroupements de champs de même type sont graphiques. Les triangles représentent l'héritage, les losanges pleins la composition de valeurs C++, les traits simples les références et les pointillés les dépendances de lecture. Les jointures entre panneaux sont nommées sans inventer de pointeurs persistants.

`FGridResolvedItem` est une structure de lecture transitoire obtenue via `UGridItemSubsystem::ResolveItem` ou `ResolvePhysicalItem`, non une classe de loot ni une donnée stockée dans `FGridInventorySlot`. `FGridItemInstance` porte le GUID, la quantité, le niveau physique, le propriétaire et les réserves consommées. La définition et les catalogues portent l'autorité statique. `FGridItemInspectionView` et `FGridItemExaminationData` complètent le chemin jusqu'à Examiner ; le tooltip conserve sa projection distincte. Les systèmes de donjon, les acteurs monde, les monstres, les capacités RPG sans objet et les familles futures sont hors du périmètre du diagramme. Les résolutions déjà obtenues sont réutilisées dans les chemins d’inspection, d’attaque équipée et d’inventaire optimisés ; les projections ayant une responsabilité distincte restent utiles. Aucun cache global supplémentaire n’a été créé. Les détails et preuves figurent dans le bilan OPT01.

## ITEM-ARCHITECTURE-OPT01 — simplification approuvée

Le [bilan d’optimisation](ITEM_ARCHITECTURE_OPT01.md) documente la migration achevée : onze types intermédiaires et deux sous-classes retirés, 19 packages migrés, 48 définitions et 466 projections comparées à l’identique, persistance v27 conservée. Les chiffres décrivent la recette de clôture, pas une mesure CPU.

## Références historiques — ITEM-ARCHITECTURE-DOC01

Les versions historiques des deux anciens SVG ne constituent plus des références actives. Le nouveau DataModel.svg global ne reprend pas l’ancien schéma centré sur les objets. Leurs dernières versions sont conservées dans Git, sans modification :

- [Modèle relationnel historique CLEANUP02](https://github.com/PhilippeMartin1964/GrimrockPrototype/blob/7757e60b92da29f7302419597ae00b52ee4b8f7a/docs/Architecture/DataModel.svg) : photographie du 22.11.2026, avec propositions d’équipement et sources Graphviz ; contient des types et collections retirés.
- [UML cible initial OPT01](https://github.com/PhilippeMartin1964/GrimrockPrototype/blob/7757e60b92da29f7302419597ae00b52ee4b8f7a/docs/Architecture/InventoryItemsUML_Target.svg) : proposition conditionnelle du 02.12.2026, antérieure à la décision de conserver deux formes mécaniques d’action.

Ne pas utiliser ces photographies pour définir de nouveaux types, éditer les assets ou déduire les autorisations runtime. Les références actives sont le [contrat normatif](ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md), le [contrat d’édition](../Design/ARM_CLEAN06_ITEM_AUTHORING_CONTRACT.md), le présent modèle et [InventoryItemsUML.svg](InventoryItemsUML.svg).
