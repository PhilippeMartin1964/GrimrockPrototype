# GrimrockPrototype — Journal des décisions

Le journal conserve les décisions datées et la terminologie de leur époque. La [roadmap](PROJECT_COMPLETION_ROADMAP.md) porte leur état actuel. ARM-CLEAN06 est implémenté et clôturé. Les [invariants objets et armes](../Architecture/ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md), [l’édition](ARM_CLEAN06_ITEM_AUTHORING_CONTRACT.md) et la [consolidation](../Technical/Consolidation.md) font autorité pour les nouveaux travaux. Les schémas et preuves anciennes restent consultables à leur SHA.

## 2026-11-13 — ARM-CLEAN06 : nouveau modèle DataAssets approuvé

**Décision confirmée par le propriétaire.** Le [contrat architectural ARM-CLEAN06](../Architecture/ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md) et le [contrat d'édition](ARM_CLEAN06_ITEM_AUTHORING_CONTRACT.md) font dorénavant autorité sur **tous les futurs développements** d'objets et d'armement.

- Un seul **DA_ItemSystem** indexe les définitions ItemId et référence une fois les quatre catalogues : combat N1–N20, visuels/les deux familles d'icônes, actions, présentations audio/Niagara.
- **DA_Weapon_xxx** : base ItemId, DisplayName, Description, WeightKg, Tags + **ArchetypeId seulement**. Zéro référence WeaponCatalogue/WeaponVisualCatalogue individuelle, ni dés N1, icône, mesh, actions génériques ou SFX/VFX copiés.
- **UGridItemSubsystem** donne l'unique lecture ; instances, niveaux et sauvegardes ne conservent que les clés, niveaux et états mutables.
- **Aucun legacy au runtime final**. Les conversions Editor ponctuelles doivent préserver toutes les données et les sauvegardes puis être éliminées.
- **Statut : cible APPROUVÉE, NON implémentée** ; tests de gameplay antérieurs et parité restent obligatoires. [Plan détaillé](../Architecture/ARM_CLEAN06_MIGRATION_PLAN.md).

---


Ce fichier conserve les décisions validées afin de ne pas perdre la connaissance acquise entre les sessions ChatGPT, Codex et les commits Git.

---

## 2026-05-19 — Organisation du chantier objets / mécanismes / connexions

### Décisions validées

- Les objets placés dans le donjon doivent être simplifiés et rapprochés de l’esprit *Legend of Grimrock*.
- La logique doit reposer sur une séparation entre :
  - événements émis ;
  - commandes reçues ;
  - liens logiques.
- Le modèle cible est :

```text
SourceObjectId + SourceEvent -> TargetObjectId + TargetCommand
```

- Les objets ne doivent pas se connaître directement.
- Un bouton ne doit pas ouvrir une porte directement.
- Un bouton émet un événement.
- Le système de liens exécute une commande sur la porte.
- Les portes doivent être principalement des cibles de commandes.
- Le runtime doit évoluer vers un dispatcher central, probablement `UGridActivationComponent`.

---

## 2026-05-19 — Objets concrets vs comportements factorisés

### Décisions validées

- Les objets doivent rester distincts dans la palette et dans les DataAssets lorsqu’ils sont visuellement différents.
- `Button_Normal`, `Button_Secret` et `Button_Wall` sont trois objets distincts.
- Ces trois boutons peuvent partager la même classe C++ :

```cpp
AGridButtonActor
```

- Ils sont différents visuellement, mais pas nécessairement conceptuellement.
- Les différences doivent être portées par les archétypes, les meshes, les matériaux et les paramètres.

---

## 2026-05-19 — Catégories d’objets

### Décisions validées

- `EGridObjectCategory` doit rester conservateur.
- Il ne faut pas supprimer inutilement les catégories existantes.
- `Spawn` doit être conservé.
- `Readable` doit être conservé.
- Les catégories recommandées sont :

```text
None
Mechanism
Receptacle
Passage
Item
Decoration
Readable
Spawn
Trigger
Light
Hazard
```

- `Light` et `Hazard` peuvent être ajoutés plus tard si nécessaire.
- `Category` sert d’abord à classer l’objet dans l’éditeur et la palette, pas à contenir toute la logique runtime.

---

## 2026-05-19 — WallInscription

### Décisions validées

- `WallInscription` est l’objet existant.
- Il ne doit pas être renommé en `Inscription`.
- Il appartient à la catégorie `Readable`.
- Il peut émettre `OnUse`.
- Il doit conserver son rôle narratif actuel.

---

## 2026-05-19 — Porte secrète

### Décisions validées

- La porte secrète doit être un objet explicite.
- Elle appartient à la catégorie `Passage`.
- Elle doit probablement reposer sur :

```cpp
AGridSecretDoorActor
```

- `Door_Secret` doit être un archétype distinct de `Door_Stone`.
- Le principe de mesh fixe + mesh mobile doit être conservé.
- La partie fixe doit être visible en édition et en runtime.

---

## 2026-05-19 — Réceptacles

### Décisions validées

- Les réceptacles concrets suivants doivent exister :
  - `Alcove`
  - `TorchHolder`
  - `Altar`
  - `OfferingBowl`
  - `CoinSlot`
  - `Lock/Keyhole`

- Ils peuvent partager une classe C++ :

```cpp
AGridReceptacleActor
```

- Le support de torche ne doit pas coder la torche en dur.
- Le support de torche est un réceptacle paramétré.
- La torche est un item.
- La lumière est un effet lié à la présence d’un item valide dans le réceptacle.

---

## 2026-05-19 — Événements

### Décisions validées

Événements recommandés :

```text
OnActivate
OnDeactivate
OnToggle
OnEnter
OnExit
OnInsertItem
OnRemoveItem
OnUse
OnUnlock
OnTimer
OnSpawn
```

---

## 2026-05-19 — Commandes

### Décisions validées

Commandes recommandées :

```text
Activate
Deactivate
Toggle
Open
Close
ToggleOpen
Lock
Unlock
Enable
Disable
StartTimer
StopTimer
ResetTimer
Teleport
Spawn
Destroy
ShowText
PlayAnimation
PlaySound
```

---

## 2026-05-19 — Organisation ChatGPT / Codex / Git

### Décisions validées

- ChatGPT ne doit pas être la mémoire principale du projet.
- Codex ne doit pas être la mémoire principale du projet.
- La mémoire stable doit être dans le dépôt Git, dans `Docs/Design`.
- Les décisions importantes doivent être ajoutées dans ce fichier.
- Codex doit recevoir des tâches courtes, ciblées, avec fichiers autorisés.
- Il ne faut pas demander à Codex de refactoriser tout le système d’un coup.
- Chaque tâche doit produire :
  - un diff minimal ;
  - une compilation ;
  - un test UE5 ;
  - un commit Git ;
  - une mise à jour éventuelle des documents.

---

## 2026-05-19 — Feuille de route validée

### Étapes validées

1. Créer la documentation de référence.
2. Ajouter les types C++ `EGridObjectEvent`, `EGridObjectCommand`, `FGridObjectLink`.
3. Adapter progressivement `UGridObjectArchetypeAsset`.
4. Créer ou corriger les archétypes concrets.
5. Créer ou consolider un dispatcher runtime.
6. Brancher d’abord Button -> Door.
7. Brancher ensuite Lever, PressurePlate, Receptacle.
8. Adapter l’inspecteur éditeur.
9. Créer une carte de test.
10. Nettoyer l’ancien code après validation.

---

## 2026-05-19 — Clôture du chantier Event -> Command / Archétypes

### Synthèse des patchs réalisés

- Patch A : `EGridObjectEvent`, `EGridObjectCommand` et `FGridObjectLink` ont été finalisés.
- Patch B : la palette éditeur est compatible avec plusieurs `ArchetypeId` pour un même type conceptuel.
- Patch C : les archétypes concrets attendus ont été normalisés.
- Patch D : `Door_Secret` a été validée comme archétype `Door`.
- Patch E : `Receptacle_Alcove`, `Receptacle_TorchHolder`, `Receptacle_Altar` et `Receptacle_OfferingBowl` ont été validés comme archétypes `Receptacle`.
- Patch F : les règles génériques d’acceptation/refus des items par réceptacle ont été ajoutées.
- Patch G : la validation éditeur signale les liens incomplets de réceptacle.

### Décision

Le chantier Event -> Command / Archétypes est clos.

Les variantes visuelles passent par `ArchetypeId` et par les assets d’archétype, pas par multiplication de `EGridLevelObjectType`.

---

## Suites possibles, hors chantier clos

- Améliorer le preview éditeur composite des portes secrètes.
- Ajouter la logique `TorchHolder` -> lumière / effet visuel.
- Implémenter les commandes avancées `Teleport`, `Spawn`, `ShowMessage`, `Lock` et `Unlock`.
- Créer une carte de test dédiée aux mécanismes.
- Nettoyer les anciens comportements legacy après sauvegarde/migration des assets.

## 2026-05-20 — Phase 1 UX Grid Editor

- Suppression des boutons d’action inutiles de l’inspecteur.
- Remplacement visuel de Links par Connectors.
- Suppression du bouton APPLY BEHAVIOR.
- Application automatique des changements de comportement.
- Suppression du bloc danger Clear Links.
- Conservation de Move To Current Cell et Rotate 90°.
- Aucun changement apporté à EGridObjectEvent ni EGridObjectCommand.

## 2026-05-20 — Phase 2B UX Grid Editor

- L’inspecteur contextualisé affiche désormais les informations utiles selon le type d’objet sélectionné.
- Le header utilise `Archetype->DisplayName` lorsque disponible.
- La section `Game Object` affiche les informations essentielles de placement, catégorie, interaction et blocage.
- Les sections `Door`, `Lever`, `Button`, `Pressure Plate`, `Teleporter`, `Light` et `Receptacle` exposent les champs déjà existants.
- `Advanced / Debug` conserve les champs techniques : `ObjectId`, `ArchetypeId`, `Tag`, `Notes`, `RuntimeActorClass`, `PreviewMesh`, `FixedMesh`, `MovingMesh`.
- Aucun champ sérialisé n’a été ajouté.
- Aucun changement apporté à `EGridObjectEvent`, `EGridObjectCommand`, `FGridObjectLink`, au runtime dispatcher ou aux assets.

## 2026-05-20 — Phase 2C UX Grid Editor

- L’inspecteur affiche désormais une section `Connectors` directement dans l’objet sélectionné.
- Les connecteurs sortants sont regroupés par événement source.
- Les connecteurs entrants sont affichés séparément avec la source, l’événement et la commande.
- Les objets liés utilisent `Archetype->DisplayName` lorsque disponible.
- Les liens cassés affichent `Missing object` en warning.
- Aucun workflow de création de connecteur n’a été ajouté à ce stade.
- Aucun changement apporté à `EGridObjectEvent`, `EGridObjectCommand`, `FGridObjectLink`, au runtime dispatcher ou à la sérialisation.

## 2026-05-20 — Phase 3A Fix UX Grid Editor

- Les flèches de connecteurs utilisent désormais le même calcul de placement que les previews éditeur via `GetObjectPlacementTransform()` lorsque disponible.
- Le fallback tient compte de `PlacementZOffset`, `WallInset`, `LocalOffsetAlongWall`, `LocalOffsetVertical`, `PlacementKind` et `Edge`.
- Les portes sont ciblées au milieu vertical du passage plutôt qu’au sol.
- Les flèches sont plus fines, plus discrètes, avec des dashes et une tête de flèche réduits.
- Aucun changement apporté au runtime, à la sérialisation, aux enums ou au modèle de liens.

## 2026-05-20 — Phase 3B UX Grid Editor

- Le viewport affiche désormais les connecteurs sortants et entrants de l’objet sélectionné.
- Les connecteurs conservent toujours leur direction logique réelle `Source -> Target`.
- Deux options éditeur ont été ajoutées : `bShowOutgoingConnectors` et `bShowIncomingConnectors`.
- Deux checkboxes ont été ajoutées dans le toolkit : `Show Outgoing Connectors` et `Show Incoming Connectors`.
- Les connecteurs entrants utilisent une couleur distincte, violet/bleu, plus discrète.
- Le rendu réutilise `GetObjectEditorWorldCenter()` pour garantir un départ et une arrivée cohérents avec les previews.
- Aucun changement apporté au runtime, à la sérialisation, aux enums ou au modèle de liens.

## 2026-05-20 — Phase 3C UX Grid Editor

- Le viewport affiche désormais des labels légers sur les flèches de connecteurs.
- Les labels utilisent les display names des enums au format `Event / Command`.
- Les labels sont dessinés via `FCanvas`, sans actor, composant ni `UTextRenderComponent`.
- Les labels ne sont affichés que pour les connecteurs dont la flèche est visible.
- Une option `bShowConnectorLabels` a été ajoutée à l’acteur éditeur.
- Une checkbox `Show Connector Labels` a été ajoutée au toolkit.
- Aucun changement apporté au runtime, à la sérialisation, aux enums ou au modèle de liens.

## 2026-05-20 — Phase 4B Clarifications UX GridObjectArchetypeAsset

- Clarification des labels et tooltips éditeur pour les champs ambigus d'archétype.
- `PreviewMesh` / `PreviewMaterial` sont affichés comme mesh/matériau principaux ainsi que mesh/matériau de preview.
- `SupportedType`, `Category` et `ObjectCategory` sont présentés comme type gameplay, catégorie de palette et catégorie fonctionnelle.
- Les flags legacy de placement restent advanced et documentés comme champs de compatibilité.
- `bBlocksMovement`, `bIsReadable`, `bIsLightSource` et `bUseLightFlicker` ont un wording éditeur plus clair.
- Aucun nom de champ sérialisé, comportement runtime, enum, DataAsset ou modèle de liens n'a été modifié.

## 2026-05-20 — Phase 5A DataAsset Naming Normalization

- Les DataAssets principaux ont été renommés directement dans UE5, testés et validés.
- Les anciens noms orientés puzzle/test ont été remplacés par des noms génériques.
- Les noms canoniques actuels sont :
  - `Button_Normal`
  - `Button_Secret`
  - `Button_Wall` à créer
  - `Lever`
  - `PressurePlate`
  - `Trigger`
  - `Door_Stone`
  - `Door_Secret`
  - `Receptacle_TorchHolder`
  - `Item_Torch`
  - `ItemSpawn_Torch`
  - `WallInscription`
- Le choix a été fait de préférer `Lever`, `PressurePlate` et `Trigger` aux formes longues tant qu’il n’existe pas plusieurs variantes.
- Aucun changement C++ ou runtime n’a été nécessaire.

## 2026-05-21 — CONNECTORS UI Filtering and Explicit Event Semantics

- Le panneau CONNECTORS utilise désormais un formulaire `Source / Event / Target / Command`.
- Les sources sont filtrées pour n’afficher que les objets capables d’émettre des événements.
- Les targets sont filtrées pour n’afficher que les objets capables de recevoir des commandes.
- Les readable-only, décorations et objets purement visuels sont exclus des sources.
- Les boutons, leviers, plaques, réceptacles et inscriptions sont exclus des targets pour l’instant.
- `ItemSpawn` et `MonsterSpawn` sont exclus temporairement des targets tant que le spawn commandé reste TODO runtime.
- Le rouge est réservé aux connecteurs cassés.
- Décision de design : un connecteur doit s’exécuter uniquement pour son événement explicite ; aucune inversion implicite ne doit être déduite par le runtime.

## 2026-05-21 — Suppression de l’ancien Behavior Editor générique

- Le panneau global `BEHAVIOR EDITOR` a été supprimé.
- Les champs génériques `TriggerMode`, `Delay`, `Duration`, `Invert Connectors`, `Fire On Enter`, `Fire On Exit` et `Item Spawn` ont été supprimés.
- Les structs `FGridActivationBehaviorParams`, `FGridTriggerBehaviorParams` et `FGridItemSpawnBehaviorParams` ont été supprimées.
- `FGridObjectBehaviorParams` conserve uniquement les comportements encore utiles : `Teleporter`, `Receptacle`, `ButtonAnimation`.
- Le runtime reste basé sur l’exécution explicite des connecteurs par `SourceEvent`.
- Aucun fallback implicite ni inversion automatique n’est conservé.

## 2026-05-21 — Item_Torch placé et récupérable

- `Item_Torch` est un item placé manuellement dans le niveau, pas un spawner.
- `ItemSpawn_Torch` n’est pas utilisé pour représenter les torches posées à la main.
- Une torche placée au sol est éteinte : mesh uniquement, sans flamme Niagara ni lumière active.
- La torche peut être placée près d’un edge de cellule pour rester lisible dans le donjon.
- Le joueur peut la ramasser depuis la même cellule avec l’action `Use`.
- Quand `Item_Torch` est ramassée, elle est ajoutée à l’état d’inventaire léger du Pawn et équipée automatiquement en main.
- La torche tenue en main utilise le chemin d’item tenu existant et active sa flamme/lumière via `OnPlacedInWorld`.
---

## 2026-05-22 - Simplification du panneau Selected Object

- La section `Connectors` dupliquee dans `Selected Object` est supprimee. Les connecteurs restent visibles uniquement dans le panneau dedie `CONNECTORS`.
- `Game Object` ne repete plus `Gameplay Type`, `Cell X`, `Cell Y` ni `Edge / Facing`; ces informations restent dans le header de l'objet selectionne.
- `Initially Enabled` et `Initially Active` sont renommes `Enabled at Start` et `Active at Start`.
- `Advanced / Debug` devient principalement read-only : `ObjectId`, `ArchetypeId` et `Tag` sont en lecture seule ; `Notes` reste editable.
- Le bouton `Rotate 90 deg` est remplace par un widget d'orientation `North / East / South / West`.
- L'edition des receptacles utilise des listes d'items pour `Accepted Items` et un dropdown `None + Item archetypes` pour `Initial Content`.
- Les regles avancees de receptacle, comme rejected archetypes et accepted item tags, ne sont pas exposees par defaut.

---

## 2026-05-22 - Orientation et connecteurs non logiques

- `RotationStepYaw` a ete supprime.
- L'orientation est desormais pilotee uniquement par `Edge / Facing` via le widget `North / East / South / West`.
- Le widget d'orientation n'apparait que pour les objets orientables.
- Le panneau `CONNECTORS` n'affiche plus le bouton `+` pour les objets qui ne peuvent ni emettre d'evenements ni recevoir de commandes.
- Les items au sol comme `Item_Torch` sont physiques et recuperables, mais ne participent pas au systeme de connecteurs.
- Correction : les objets visibles au sol, notamment les decorations `Floor`, affichent aussi le widget d'orientation. `RotationStepYaw` reste supprime.

---

## 2026-06-14 — Système de serrures, clés, crochetage et conteneurs verrouillables

### Décisions validées

- Les portes de donjon ne portent pas de serrure interne.
- Une porte reste un objet passif commandable par le système de liens.
- Une clé agit sur une serrure ou un mécanisme séparé, jamais directement sur une porte.
- Une serrure murale est un objet placé indépendant, généralement classé comme mécanisme ou réceptacle selon son implémentation.
- Les coffres, boîtes, reliquaires, sarcophages et autres conteneurs peuvent posséder une serrure interne, car ils sont eux-mêmes l'objet verrouillable.
- Le même modèle de données de lock doit servir aux serrures murales et aux conteneurs verrouillables.
- Le crochetage doit être abstrait comme une résolution de compétence et d'outil dans le jeu, sans simulation physique réelle.
- Les serrures piégées doivent prévoir détection, désamorçage, politique de déclenchement et effets par liens ou scripts.
- Le document de référence est `docs/Design/GRIMROCK_LOCK_SYSTEM.md`.

---

## 2026-06-15 — Création des assets d'items ramassables

- Un item ramassable nécessite deux assets distincts : `DA_Item_XXX` pour son identité d'inventaire et de gameplay, et `DA_Object_XXXPickup` pour son placement dans le niveau et son exposition dans la palette.
- Le contenu initial d'un réceptacle référence `DA_Item_XXX`, jamais l'archétype `DA_Object_XXXPickup`.
- Le guide de production est `docs/Design/ITEM_AND_PICKUP_ASSET_CREATION_GUIDE.md`.
- Ce guide complète `docs/Architecture/ITEM_PICKUP_AND_PLACEMENT_FOUNDATION.md` et ne le remplace pas.

---

## 2026-06-15 — Fondation des actions contextuelles d'inventaire

- Le clic droit sur un item d'inventaire devient le point d'entrée principal des actions contextuelles.
- Le drag/drop et le Cursor existants restent disponibles pendant la migration.
- Le premier patch calcule et expose les actions aux Blueprints sans les exécuter.
- Le contexte de cible utilise le premier impact `ECC_Visibility` dans la direction du groupe.
- `Examiner` réutilise les données du tooltip existant.
- `Lancer` n'est proposé que pour un item explicitement lançable.
- Une clé compatible peut proposer `Insérer dans la serrure` lorsque la WallLock verrouillée est en face.
- L'ouverture de porte reste exclusivement `WallLock.Activated -> Door.Open`.
- La suppression de la recherche automatique de clé par simple clic sur la serrure est reportée au patch d'exécution explicite des actions.
- Le document de référence est `docs/Design/ITEM_CONTEXT_ACTION_SYSTEM.md`.

---

## 2026-08-01 — Barre d'initiative du combat V2

- Le HUD affiche en haut-centre le combattant actif puis les prochains
  personnages ou monstres dans l'ordre autoritaire du TurnManager.
- Chaque slot contient le portrait, le camp, l'état de tour, un état vital
  compact et les effets majeurs empêchant d'agir.
- Le slot actif est agrandi ; les slots suivants glissent lorsqu'un tour se
  termine.
- Huit slots sont visibles par défaut. MON12.7.1 remplit cette capacité en
  continuant sur les rounds suivants et remplace l'ancien débordement `+ N`.
- Un combattant vaincu est retiré après notification autoritaire ; un
  combattant incapable d'agir reste lisible avec l'état `Incapacitated` avant
  que son tour soit ignoré.
- La barre est informative : elle ne sélectionne pas de cible et ne déclenche
  aucune action.
- Le widget ne calcule jamais l'initiative et n'utilise aucun `Tick` de
  rafraîchissement. Il lit l'ordre global et ses événements depuis le
  TurnManager.
- Le modèle et les événements autoritaires appartiennent à MON12.4 ; la
  représentation UMG appartient à MON12.7.
- Le document de référence reste
  `docs/Design/COMBAT_SYSTEM_V2_ACTION_POINTS_INITIATIVE.md`.

---

## 2026-08-01 — MON12.3 : état de tour et PA des personnages

- Le verrou `PlayerAttackCommittedCharacterIds` n'est plus l'autorité des
  actions du groupe.
- Chaque personnage possède un `FGridPlayerCharacterTurnState` identifié par
  son `CharacterId` stable.
- Les états communs sont `Waiting`, `Active`, `Completed`, `Incapacitated` et
  `Defeated`.
- Chaque personnage vivant reçoit 4 PA au début de la phase joueur.
- Les attaques existantes coûtent 2 PA ; deux attaques peuvent donc être
  acceptées pendant la même phase.
- Une attaque sans PA est refusée avec `InsufficientActionPoints` sans tirage,
  dégâts ni consommation d'objet.
- Les budgets restent indépendants entre personnages et sont restaurés à la
  manche suivante, sans report des PA inutilisés.
- `PlayerPhase / EnemyPhase` est conservé jusqu'à MON12.4 ; tous les héros
  vivants sont provisoirement `Active` pendant la phase joueur.
- Le panneau lit et affiche l'état ainsi que `PA courant / maximum` et se
  rafraîchit via `OnPlayerCharacterTurnStateChanged`, sans `Tick`.
- Le document d'implémentation est
  `docs/Design/MON12_3_CHARACTER_TURN_ACTION_POINTS.md`.

---

## 2026-08-01 — MON12.4 : initiative globale et tours individuels

- L'initiative est lancée une fois par rencontre pour tous les personnages et
  monstres, puis l'ordre est conservé entre les manches.
- Un flux aléatoire d'initiative dérivé du seed de rencontre est séparé du flux
  des attaques afin que les jets de combat ne soient pas déplacés.
- Le tri utilise le total, la base, la Dextérité finale puis l'identifiant
  stable.
- Un seul combattant est `Active`. Les personnages reçoivent leurs 4 PA au
  début de leur propre tour ; les autres restent `Waiting` ou `Completed`.
- Une attaque provenant d'un autre personnage est refusée avec
  `NotActiveCombatant` sans consommation ni résolution.
- `NumPad 2` termine le tour du personnage actif ; atteindre 0 PA le termine
  automatiquement.
- Les tours de monstres réutilisent leurs budgets, planificateurs et
  présentations existants dans le même ordre global.
- `PlayerPhase` et `EnemyPhase` sont conservés temporairement comme indication
  du camp du combattant actif, et non plus comme phases complètes de camp.
- `InitiativeOrder`, `GetUpcomingInitiativeOrder()`, puis la projection
  multi-round `GetInitiativePreview()`,
  `OnTurnOrderChanged`, `OnActiveCombatantChanged` et
  `OnCombatantStateChanged` forment le contrat autoritaire de la barre UMG
  MON12.7.
- Le document d'implémentation est
  `docs/Design/MON12_4_GLOBAL_INITIATIVE_INDIVIDUAL_TURNS.md`.

---

## 2026-08-02 — MON12.5 : déplacement du groupe avec PA et PAM

- Le groupe possède une réserve commune de `2 PAM`, restaurée au début de
  chaque manche sans report.
- Une translation d'une cellule coûte `1 PA` au personnage actif et `1 PAM`
  au groupe.
- Les quatre translations sont autorisées uniquement pendant le tour d'un
  personnage actif ; les rotations gauche/droite de 90 degrés restent
  gratuites.
- Le TurnManager valide le tour, le repos, la direction, la cellule, le
  passage, l'occupation par un monstre, les PA et les PAM avant tout débit.
- Un refus ne consomme aucune ressource et diffuse une raison explicite via
  `OnPartyMovementRejected`.
- `FGridPartyMobilityState` et `OnPartyMobilityStateChanged` constituent le
  contrat autoritaire de la future représentation UMG.
- Le Pawn conserve l'interpolation. Un tour épuisé par une translation ne se
  termine qu'à l'arrivée sur la case, jamais pendant le mouvement visuel.
- Le déplacement d'exploration hors combat reste inchangé.
- Le document d'implémentation est
  `docs/Design/MON12_5_PARTY_MOVEMENT_ACTION_POINTS.md`.

---

## 2026-08-02 — MON12.6 : définitions et catalogue d'actions

- Le HUD représente des actions disponibles, jamais directement les slots
  `MainHand` et `OffHand`.
- `FGridCombatActionDefinition` est la définition commune aux armes,
  capacités, sorts, objets rapides et actions universelles.
- `FGridAvailableCombatAction` conserve la provenance concrète, les coûts
  courants, l'état disponible et une raison localisable de désactivation.
- Le catalogue est une lecture pure : le TurnManager reste l'autorité qui
  revalide puis consomme les ressources.
- Une arme peut fournir plusieurs actions par
  `UGridItemDefinitionAsset::CombatActions`.
- Les capacités et sorts de classe proviennent de
  `URPGClassAsset::CombatActions` ; le personnage persiste la référence vers
  le DataAsset canonique de sa classe.
- Les armes MON11 non migrées conservent automatiquement une action construite
  depuis `OffensiveProfile`. Une torche sans action ne crée aucune entrée.
- L'attaque MON11 est le premier profil exécuté par
  `RequestCharacterCombatAction()`. Les sorts, capacités, défenses et objets
  rapides restent catalogués mais leurs exécuteurs appartiennent à
  MON12.8–MON12.9.
- Le document d'implémentation est
  `docs/Design/MON12_6_COMBAT_ACTION_CATALOG.md`.

---

## 2026-08-02 — MON12.7 : HUD de combat orienté actions

- Le HUD crée jusqu'à quatre panneaux liés aux membres réellement présents.
- Les gros boutons de mains du panneau transitoire sont masqués ; la barre
  centrale provient exclusivement de `FGridAvailableCombatAction`.
- Un clic transmet l'identité et la provenance de l'action à
  `RequestCharacterCombatAction()` ; le widget ne consomme aucune ressource.
- La première version de la barre lisait `GetUpcomingInitiativeOrder()` et
  affichait huit slots au maximum, puis `+ N`. Ce comportement est remplacé
  par la chronologie glissante MON12.7.1.
- Le slot actif est agrandi à `72 x 72`; les suivants utilisent `56 x 56`.
- Les tours terminés et les vaincus sortent de la barre après notification ;
  les panneaux de personnages vaincus restent visibles mais désactivés.
- Les PAM sont affichés depuis `FGridPartyMobilityState` et actualisés par
  `OnPartyMobilityStateChanged`.
- Tous les rafraîchissements sont événementiels. Aucun `Tick` UI n'est ajouté.
- Le panneau historique reste le fallback tant que
  `CombatHudWidgetClass` n'est pas affectée dans le Pawn.
- Le document d'implémentation est
  `docs/Design/MON12_7_ACTION_ORIENTED_COMBAT_HUD.md`.

---

## 2026-08-06 — MON12.7.1 : chronologie d'initiative glissante

- La barre montre huit activations par défaut, configurables de sept à dix, et
  continue sur les rounds suivants au lieu d'afficher un débordement `+ N`.
- Un séparateur `ROUND N` est inséré entre les activations de deux rounds sans
  consommer de slot.
- Le TurnManager produit la projection autoritaire par
  `GetInitiativePreview()` ; le HUD n'effectue aucun tri.
- Les slots et séparateurs sont mis en pool et actualisés sans recréation des
  widgets à chaque événement.
- `InitiativeModifier` permet aux futurs effets de hâte ou ralentissement de
  réordonner immédiatement les seules activations à venir. L'actif et les tours
  déjà joués ne sont jamais déplacés rétroactivement.
- Le jet d'initiative de rencontre reste immuable et l'ordre complet est
  recalculé au début du round suivant.
- Le document d'implémentation est
  `docs/Design/MON12_7_1_SLIDING_DYNAMIC_INITIATIVE.md`.

---

## 2026-08-07 — Nettoyage du panneau de statut MON12.7

- `UGridCombatActionPanelWidget` devient strictement un panneau de statut.
- Les widgets, vues, callbacks et tests directs `MainHand / OffHand` hérités de
  MON12.1 et MON12.2 sont supprimés.
- Le catalogue n'est plus dupliqué dans le panneau : seule la barre d'actions
  du HUD appelle `GetAvailableCombatActions()` et
  `RequestCharacterCombatAction()`.
- Le fallback de Pawn vers le panneau unique MON12.1 est supprimé ;
  `CombatHudWidgetClass` devient obligatoire.
- Les sources `MainHand / OffHand` restent dans le gameplay d'équipement et
  dans la provenance des actions génériques.

---

## 2026-08-07 — MON12.8.1 : modèle persistant de barre de raccourcis

- Chaque `FGridCharacterInventoryState` possède exactement dix raccourcis
  personnels, indexés `0` à `9` et vides au début d'une partie.
- `FGridCombatHotbarBinding` conserve uniquement l'identité stable de l'action
  et de sa source ; aucune disponibilité ni aucun coût runtime n'est
  sérialisé.
- Une arme mémorise son instance runtime préférée. Un consommable s'appuie sur
  son identifiant de définition ; sa règle d'épuisement est précisée par
  MON12.8.9.
- Le modèle est modifié exclusivement par `UGridPartyInventoryComponent`, qui
  expose lecture, affectation et suppression par personnage et par index.
- Les sauvegardes passent en version `3`. Les versions `1` et `2` reçoivent
  automatiquement dix slots vides lors de leur restauration.
- L'UI, le glisser-déposer, les touches numériques et la résolution des
  raccourcis appartiennent aux jalons suivants.
- Le document d'implémentation est
  `docs/Design/MON12_8_1_PERSISTENT_COMBAT_HOTBAR_MODEL.md`.

---

## 2026-08-07 — MON12.8.2 : dix slots fixes et glisser-déposer

- La liste automatique du catalogue est remplacée par dix widgets persistants
  affichés dans l'ordre `1 2 3 4 5 6 7 8 9 0`.
- Déposer une potion ou un parchemin crée une référence par définition sans
  déplacer la pile ; déposer une arme équipée crée une référence par instance.
- Un raccourci suit la même arme si elle change de main. Une arme absente reste
  configurée mais son slot devient indisponible. Depuis MON12.8.9, une même
  instance d'arme ne peut toutefois occuper qu'un slot à la fois.
- Glisser un raccourci vers un slot vide le déplace ; vers un slot occupé, les
  deux bindings sont échangés atomiquement. Le clic droit efface le slot.
- Les widgets sont mis en pool et rafraîchis sur événements, sans `Tick` et
  sans reconstruction complète de la barre.
- Le clic gauche et les touches numériques n'exécutent pas encore l'action ;
  ils sont réservés à MON12.8.3. Les consommables seront exécutés en MON12.8.4.
- Le document d'implémentation est
  `docs/Design/MON12_8_2_FIXED_COMBAT_HOTBAR_DRAG_DROP.md`.

---

## 2026-08-07 — MON12.8.3 : exécution par clic et clavier

- Le clic gauche court et les touches principales `1 2 3 4 5 6 7 8 9 0`
  appellent la même entrée `RequestHotbarSlot()`.
- Le binding est résolu de nouveau contre le catalogue avant chaque demande ;
  le TurnManager reste seul responsable de la validation et des dépenses.
- Le clic n'est exécuté qu'au relâchement si aucun drag n'a été détecté. Le
  déplacement et l'échange MON12.8.2 ne déclenchent donc jamais une attaque.
- Le Pawn bloque les raccourcis numériques lorsque le menu, l'inventaire, la
  création de personnage ou une autre interface modale possède les entrées.
- Les attaques d'équipement et l'attaque universelle à mains nues sont les
  profils actuellement exécutables. Les effets de capacité, sorts, potions et
  parchemins restent grisés jusqu'à leurs exécuteurs dédiés.
- Le document d'implémentation est
  `docs/Design/MON12_8_3_COMBAT_HOTBAR_EXECUTION.md`.

---

## 2026-08-07 — MON12.8.4 : potions et parchemins de combat

- Un `GridItemDefinitionAsset` de type `Potion` ou `Scroll` peut exposer une
  action `QuickItem` orientée données, sans exécuteur spécifique par asset.
- L'identité est toujours normalisée en `Use_<ItemDefinitionId>` et la quantité
  disponible additionne toutes les piles du personnage actif.
- Les profils `Effect/Self` restaurent les PV et/ou le mana. Les profils
  `Attack/FirstAxialTarget` réutilisent le pipeline d'attaque existant.
- Une action refusée ne consomme ni PA, ni mana, ni objet. Une action acceptée
  consomme exactement le coût source déclaré, au minimum une unité.
- Depuis MON12.8.9, chaque consommation acceptée supprime le binding ; tout
  exemplaire restant doit être assigné explicitement.
- Le document d'implémentation est
  `docs/Design/MON12_8_4_QUICK_ITEM_COMBAT_ACTIONS.md`.

---

## 2026-08-07 — MON12.8.5 : palette des capacités et sorts

- Le HUD expose séparément les actions `Universal`, `Ability` et `Spell` du
  personnage actif dans `Panel_ActionPalette` ; la barre fixe reste limitée à
  dix raccourcis.
- `WBP_GridCombatHudAction` sert aussi de visuel de palette. Le numéro est
  masqué et le clic seul n'exécute rien ; seul le drag vers la barre crée un
  binding.
- Une action de classe est identifiée par `ActionId`, `SourcePolicy` et
  `ClassId`. Elle ne possède jamais de source objet, d'identifiant runtime ou
  de coût en quantité.
- Les profils `Attack / FirstAxialTarget` réutilisent le pipeline d'attaque et
  paient PA et mana de manière transactionnelle. Tout refus restaure le mana
  réservé et ne dépense aucun PA.
- Les profils `Effect / Self` restaurent immédiatement PV et/ou mana. Un effet
  inutile est grisé et refusé sans dépense.
- Les profils `Cell` et `Area` sont confiés au mode de ciblage explicite de
  MON12.8.6 ; MON12.8.5 ne tente jamais de les exécuter axialement.
- Le document d'implémentation est
  `docs/Design/MON12_8_5_CLASS_ACTION_PALETTE.md`.

---

## 2026-08-07 — MON12.8.6 : cellule et zone d'effet

- Un raccourci `Cell` ou `Area` ouvre un mode de ciblage sans payer de
  ressource. Le clic suivant confirme une cellule ; `Échap` annule.
- Le contrôleur joueur convertit le point d'impact sous la souris en cellule
  et donne temporairement la priorité au ciblage sur les interactions monde.
- `RangeCells` mesure la portée jusqu'au centre. `AreaRadiusCells` décrit un
  diamant en distance de Manhattan autour de ce centre.
- La prévisualisation expose les cellules couvertes et les monstres vivants de
  la rencontre. Une cellule vide, une zone sans ennemi ou une cible hors portée
  reste invalide et gratuite.
- Une zone résout une attaque par monstre, mais PA, mana et quantité d'objet
  source sont payés une seule fois après validation complète.
- Le document d'implémentation est
  `docs/Design/MON12_8_6_CELL_AREA_TARGETING.md`.

---

## 2026-08-07 — MON12.8.7 : disponibilité et affectations de la barre

- Les dix slots restent visibles hors combat et affichent alors la barre du
  personnage sélectionné dans l'inventaire.
- Initiative, panneaux de combattants, PAM et fin de tour restent masqués en
  exploration ; les raccourcis sont configurables mais non exécutables.
- `Attack_Unarmed` reste toujours dans la palette, indépendamment des armes
  équipées, afin de permettre son affectation manuelle.
- Si le WBP ne fournit pas `Panel_ActionPalette`, le HUD crée un `WrapBox` de
  secours au-dessus de `Panel_Actions`.
- Pendant l'ouverture de l'inventaire, la barre passe temporairement devant le
  menu pour recevoir les dépôts ; le reste du HUD est masqué et toute exécution
  par clic ou clavier reste bloquée.
- Une arme lançable peut être affectée directement depuis l'inventaire. Elle
  devient une action rapide stable par définition, consomme une unité après
  acceptation et produit le projectile récupérable attendu.
- Le document d'implémentation est
  `docs/Design/MON12_8_7_HOTBAR_AVAILABILITY_ASSIGNMENT.md`.

---

## 2026-08-08 — MON12.8.8 : audit de cohérence du HUD et désaffectation

- Le clic droit efface uniquement le binding du raccourci. Une pile reste dans
  l'inventaire avec la même quantité et une arme équipée reste dans sa main ;
  aucun objet n'est déposé au sol.
- Le tooltip des slots attribués rend ce comportement explicite.
- Le panneau de statut ne répète plus `Waiting` ou `Completed`. Il affiche
  uniquement `ACTIF`, `INCAPACITÉ` ou `VAINCU` lorsque cette précision est utile.
- Le HUD racine reste seul propriétaire de la visibilité combat/exploration des
  panneaux. Les copies `bCombatActive` et `bCollapseOutsideCombat` du panneau
  enfant sont supprimées.
- Les abonnements HUD redondants aux événements d'attaque et d'action sont
  supprimés ; inventaire, état du combattant, état de tour, initiative, phase et
  fin de combat restent les sources de rafraîchissement autoritaires.
- Trois WBP doivent être finalisés dans Unreal Editor : `WBP_GridCombatHud`,
  `WBP_GridCombatHudAction` et `WBP_GridCombatHudInitiativeSlot`. Le panneau
  `WBP_GridCombatActionPanel` est déjà débarrassé de ses anciens boutons de main.
- Le document d'audit et de mise à niveau est
  `docs/Design/MON12_8_8_COMBAT_HUD_COHERENCE_AUDIT.md`.

---

## 2026-08-09 — MON12.8.9 : unicité et épuisement des objets de raccourci

- Une instance d'arme identifiée par `PreferredSourceRuntimeId` ne peut être
  affectée qu'à un seul slot par personnage.
- Une définition `QuickItem` identifiée par `SourceDefinitionId` ne peut elle
  aussi occuper qu'un seul slot.
- Déposer de nouveau la même arme déplace son binding vers le slot cible sans
  déplacer, dupliquer ou déséquiper l'objet.
- Chaque consommation acceptée efface le binding `QuickItem`, même si d'autres
  exemplaires restent dans l'inventaire ; une action refusée le conserve.
- Les anciennes sauvegardes sont normalisées au chargement : doublons d'armes
  et raccourcis de consommables épuisés sont supprimés sans changer la version
  sérialisée.
- Le document d'implémentation est
  `docs/Design/MON12_8_9_HOTBAR_ITEM_LIFETIME.md`.

---

## 2026-08-12 — MON13.2 : instanciation native des `MonsterSpawn`

- `ObjectId` reste l'unique `SpawnId` et l'identité persistante de l'Actor ;
  aucun second GUID n'est créé.
- `DA_MonsterSpawn.RuntimeActorClass` reste à `None`. La classe concrète vient
  exclusivement de `MonsterDefinitionAsset.MonsterActorClass`.
- La résolution runtime exige le DataAsset, un identifiant concordant, une
  classe concrète, une cellule praticable et une orientation cardinale.
- L'Actor est créé en différé et initialisé avant `BeginPlay`; un refus ne
  conserve aucun état partiel.
- Les Actors générés sont suivis par `SpawnId`, détruits lors d'un rebuild ou
  d'un changement de niveau, puis recréés avant restauration MON9.
- L'aperçu éditeur utilise un Actor editor-only à mesh squelettique et ne crée
  aucune logique de combat.
- Les placements désactivés et les commandes dynamiques restent hors périmètre
  jusqu'à MON13.3.
- Le document d'implémentation est
  `docs/Design/MON13_2_MONSTER_SPAWN_PIPELINE.md`.

---

## 2026-08-13 — MON13.3 : commandes runtime des `MonsterSpawn`

- Les commandes générales existantes sont réutilisées : `Spawn`, `Despawn`,
  `Teleport`, avec alias `Activate/Enable`, `Deactivate/Disable` et `Toggle`.
- `Despawn` est une absence persistante mais réversible : un `Spawn` ultérieur
  restaure le dernier état connu sous le même `SpawnId`.
- La commande de lien `Teleport` ramène le monstre à la pose de son placement ;
  l'API Blueprint/C++ accepte une cellule et une orientation explicites.
- Les événements `MonsterSpawned`, `MonsterDespawned` et
  `MonsterTeleported` sont ajoutés à la fin de `EGridObjectEvent`.
- Le Grimrock Grid Editor expose `MonsterSpawn` comme cible de connector avec
  `Spawn`, `Despawn`, `Teleport` et leurs alias ; les quatre événements du
  monstre sont également disponibles comme événements sources.
- `FGridLevelRuntimeState::MonsterPlacements` conserve présence et dernier état
  complet, y compris cellule, orientation, PV, mort et `EncounterGroupId`.
- Un refus de spawn ou de téléportation ne modifie ni l'Actor, ni l'occupation,
  ni l'état persistant ; un échec de capture interdit le despawn.
- La gestion globale des rencontres et la téléportation inter-niveaux restent
  hors périmètre.
- Le document d'implémentation est
  `docs/Design/MON13_3_MONSTER_RUNTIME_COMMANDS.md`.

---

## 2026-08-13 — MON13.4 : rencontres et vagues de monstres

- Aucun nouvel objet de grille n'est créé : un `MonsterSpawn` groupé sert
  d'ancre et reçoit la commande `StartEncounter`.
- `EncounterWaveIndex` ordonne les membres d'un même `EncounterGroupId`; une
  vague future doit être désactivée au démarrage.
- Une vague est créée atomiquement. Tout échec détruit les Actors créés par la
  tentative et restaure l'état persistant précédent.
- Seul `CommitDeath` ajoute un `SpawnId` aux membres vaincus. `Despawn` ne fait
  jamais progresser la rencontre.
- L'ancre émet `EncounterWaveStarted` après chaque vague réussie et
  `EncounterCompleted` une seule fois après la dernière vague.
- La vague active, l'ancre, la fin et les membres vaincus sont conservés dans
  `FGridLevelRuntimeState::MonsterEncounters` et sérialisés par SaveGame.
- Le document d'implémentation est
  `docs/Design/MON13_4_MONSTER_ENCOUNTER_WAVES.md`.

---

## 2026-08-13 — MON13.5 : clôture du pipeline `MonsterSpawn`

- La définition de production `DA_MON_RatGiant` doit référencer
  `BP_MON_RatGiant_C`, et non la classe native `AGridMonsterActor` seule.
- Les fixtures runtime MON13 chargent désormais la véritable classe gameplay du
  Rat, son mesh et son Animation Blueprint. Elles vérifient la présence de
  `MonsterMovement`, `MonsterBehavior` et `MonsterCombat`.
- Un test de contrat charge directement `DA_MON_RatGiant` et refuse toute
  régression vers la classe native de base.
- Le test PIE autoritaire suit la carte versionnée : trois Rats désactivés, deux
  vagues, `Trigger.Activated -> StartEncounter`, deux membres en vague 0 et un
  membre en vague 1.
- Le playtest frais ignore toujours l'état sauvegardé ; un Continue normal
  restaure les deux membres et l'état actif de la vague 0 depuis une sauvegarde
  temporaire qui n'est jamais le slot utilisateur.
- `StartEncounter` ne force pas le début du combat. Le démarrage par perception
  demeure une requête distincte du TurnManager.
- Le document de clôture est
  `docs/Design/MON13_5_MONSTER_SPAWN_CLOSURE.md`.

---

## 2026-08-14 — MON14.1 : engagement automatique par perception visuelle

- Le gameplay normal ne dépend plus de F5 pour raccorder exploration et combat : les événements runtime demandent une évaluation centralisée et différée via `UGridAutomaticPerceptionEngagementSubsystem`.
- Une source directe d'engagement automatique doit posséder une ligne de vue logique MON4 valide sur le groupe. L'ouïe seule continue à mettre à jour `Alert` et `LastKnownPartyCell`, mais ne déclenche pas automatiquement le combat.
- `StartCombatFromPerception()` conserve son contrat historique vue/ouïe hors du scope automatique afin de rester utilisable comme diagnostic et de préserver les tests MON5 existants.
- Les demandes sont coalescées et émises après changement de cellule du groupe, rebuild, ouverture de porte, cycle de vie `MonsterSpawn` et activation atomique d'une vague.
- `StartEncounter` reste une transaction MON13 de rencontre/spawn et ne doit jamais appeler directement `StartCombat()` ; une vague réussie ne fait que demander l'évaluation de perception après sa transaction.
- La propagation d'aggro MON7 reste l'autorité pour compléter les participants à partir des sources visuelles, avec la déduplication du TurnManager.
- Aucun `Tick` IA, `UAIPerceptionComponent`, dépendance Editor ou recherche globale fragile du TurnManager n'est ajouté.
- `Dormant` reste l'état d'un monstre présent ; `bInitiallyEnabled=false` signifie toujours absence. La sérialisation d'un état initial `Dormant` sur `MonsterSpawn` est reportée à MON14.2.
- Le document d'implémentation est `docs/Design/MON14_1_AUTOMATIC_PERCEPTION_ENGAGEMENT.md`.

---

## 2026-08-14 — MON14.2 : Facing visuel, état initial et données de patrouille

- La ligne de vue runtime des monstres conserve la géométrie axiale MON4, mais elle est désormais filtrée par le `Facing` cardinal courant : une cible située derrière ou latéralement n'est pas vue.
- `HasStraightLineOfSight()` reste le helper géométrique MON4 ; `HasDirectionalLineOfSight()` porte le contrat MON14.2 utilisé par `UGridMonsterBehaviorComponent`.
- L'ouïe reste omnidirectionnelle et fondée sur la distance de Manhattan. Le contrat MON14.1 « vue = engagement automatique, ouïe seule = alerte » ne change pas.
- `MonsterSpawn.InitialMonsterState` est sérialisé et limité à `Idle` ou `Dormant`. `bInitiallyEnabled=false` reste exclusivement une absence de l'Actor.
- Un spawn frais applique l'état initial avant `BeginPlay`. Une restauration MON9/MON13 reste ensuite autoritaire et remplace cet état par l'état sauvegardé.
- `EGridMonsterPatrolMode` introduit `None`, `Loop` et `PingPong`. Chaque waypoint contient une cellule, un Facing optionnel et un temps d'attente.
- Les données de patrouille sont copiées vers l'Actor mais ne produisent encore aucun mouvement, aucune attente et aucun retournement hors combat. Leur exécution appartient à MON14.3.
- Une patrouille active requiert au moins deux waypoints ; les cellules, orientations et attentes sont validées par `UGridLevelAsset::ValidateMonsterSpawns()`.
- Aucun `Tick` IA n'est ajouté par MON14.2.
- Le document d'implémentation est `docs/Design/MON14_2_DIRECTIONAL_PERCEPTION_PATROL_DATA.md`.


---

## 2026-09-01 — HOTBAR01.2 : suppression définitive de l’Action Palette

### Décisions validées

- La barre `1–9,0` est l’unique barre d’actions générale.
- `Panel_ActionPalette` est supprimé de `WBP_GridCombatHud` et de l’API native `UGridCombatHudWidget`.
- Aucun fallback C++ ne doit recréer une palette intermédiaire.
- Les objets viennent directement de l’inventaire ; les sorts viennent directement du Spellbook ; les futures capacités doivent venir de leur écran métier.
- `Panel_Targeting` reste conservé et indépendant de toute palette.
- Le payload de drag `InitializeFromActionPalette()` / `bFromActionPalette` est supprimé.
- Le Spellbook conserve son payload dédié et ne dépend pas de la palette.
- La conservation du binding historique de lancer MainHand a été annulée par HOTBAR01.2.1 ; aucune compatibilité de sauvegarde n’est maintenue pour ce binding en phase prototype.


---

## 2026-09-01 — HOTBAR01.2.1 : suppression de la compatibilité de sauvegarde du lancer MainHand

### Décisions validées

- Le projet est encore en phase prototype : les sauvegardes anciennes ne constituent pas un contrat de compatibilité lors des refactors structurels.
- Aucun shim de compatibilité de sauvegarde ne doit être conservé sans décision explicite.
- L'ancien binding synthétique de lancer MainHand est supprimé du modèle de hotbar, du HUD, de l'exécution clavier et des tests.
- Le lancer depuis une MainHand reste une fonctionnalité actuelle via le menu contextuel **Lancer** et le contrôleur de visée physique ; seule sa représentation persistante historique en hotbar disparaît.
- Les raccourcis physiques actuels sont exclusivement les bindings `ThrowItem_<ItemDefinitionId>` créés directement depuis l'inventaire.
- Si une sauvegarde prototype existante contient encore un ancien binding supprimé, elle peut être supprimée/réinitialisée au lieu d'introduire du code de migration.


---

## 2026-09-01 — PIT03 : Controlled Pit Trapdoor

### Décisions validées

- Une Pit possède un état runtime persistant `Open/Closed`.
- `Open` est l'unique état dans lequel le groupe et les World Items tombent.
- `Closed` se comporte comme un plancher logique.
- Les commandes standard `Open/Close/Toggle/Activate/Deactivate` sont réutilisées ; aucun nouvel enum de commande n'est ajouté.
- Une Pit émet `Opened` et `Closed`.
- Ouvrir une Pit sous des World Items déclenche immédiatement leur routage PIT02.
- Ouvrir une Pit sous le groupe déclenche immédiatement PIT01.
- `AGridPitTrapdoorActor` porte uniquement la présentation de l'état ; `AGridLevelRuntimeActor` reste l'autorité gameplay.
- `Fixed Mesh` représente la fosse ouverte permanente ; `Moving Mesh` représente le couvercle Closed optionnel.
- PIT03 ne comprend pas encore l'animation articulée ; la commutation visuelle est instantanée.

---

## 2026-09-01 — PIT03.1 : Trapdoor Opening / Closing Animation [SUPERSEDED par PIT03.2]

### Décisions validées

- Le Moving Mesh d'une Pit est animé par rotation relative autour de son pivot authored.
- Paramètres d'instance : `OpenRelativeRotation` et `MoveDuration`.
- Valeurs par défaut : Pitch -90°, Yaw 0°, Roll 0°, durée 0,75 s.
- Le gameplay reste dans le dernier état stabilisé pendant le mouvement.
- `Opened` et les chutes PIT01/PIT02 ne se produisent qu'à l'endpoint Open.
- `Closed` n'est émis qu'à l'endpoint Closed.
- Une inversion repart de la fraction courante et adapte sa durée à la distance restante.
- Toggle pendant une animation inverse le target state, pas le dernier état gameplay.
- Le target endpoint est persisté ; une animation partielle n'est pas sérialisée entre niveaux.
- Sans Moving Mesh, Open/Close restent immédiats.
- La collision du couvercle suit le dernier endpoint gameplay stabilisé.


---

## 2026-09-01 — Pit : chute automatique vers le niveau inférieur

### Décisions validées

- Une `Pit` ouverte et activée est intrinsèquement une cellule de chute.
- Le déclenchement ne dépend plus de `Transition.bIsTransition` ni de `bRequireUseAction`.
- `TargetLevelId=None` est le mode standard : le runtime résout automatiquement le niveau inférieur.
- La résolution préfère le niveau inférieur selon `LogicalPosition.Z`, puis utilise l'ordre du `DungeonAsset` comme fallback prototype.
- Un `TargetLevelId` explicite valide reste un override.
- Un `TargetLevelId` explicite invalide retombe automatiquement sur le niveau inférieur et produit un warning.
- `TargetFacing=None` conserve l'orientation actuelle du groupe.
- Si aucun niveau inférieur n'existe réellement, le runtime produit désormais une erreur explicite au lieu d'échouer silencieusement.


---

## 2026-09-01 — Pit : priorité physique et fosse statique toujours ouverte

### Décisions validées

- À la fin d'une translation, la détection d'une Pit ouverte est exécutée avant les triggers, plaques, TurnManager et transitions ordinaires.
- Une Pit sans paire complète `Left Leaf Mesh` + `Right Leaf Mesh` est une fosse statique physiquement ouverte.
- Une commande `Close` est rejetée sur une Pit sans paire complète de volets.
- Le runtime reconnaît une Pit par `Type=Pit` ou par un archetype dont `SupportedType=Pit`.
- Un GUID d'objet invalide n'empêche plus une fosse statique de fonctionner.
- Le flag générique `bInitiallyEnabled` ne neutralise plus la physique d'une fosse Open.
- PIT01 possède désormais un test de bout en bout qui effectue réellement un déplacement d'une case voisine vers la Pit et exige le démarrage automatique de `BeginPitFall`.


---

## 2026-09-01 — Pit : atterrissage automatique si la cellule verticale est vide

### Décisions validées

- Une Pit ouverte déclenche la chute même si la cellule aux mêmes coordonnées sur le niveau inférieur est `Empty`, hors limites ou bloque l’occupation.
- Le runtime cherche alors la cellule praticable la plus proche sur le niveau inférieur.
- Le choix est déterministe : distance de Manhattan minimale, puis ordre stable Y/X.
- PIT01 et PIT02 utilisent exactement la même règle d’atterrissage.
- Une cellule praticable contenant une autre Pit ouverte reste une erreur explicite tant que les chutes en cascade ne sont pas prises en charge.


---

## 2026-09-02 — Pit : clarification des coordonnées de transition dans l'inspecteur

### Décisions validées

- Pour une Pit, la section `Transition` est toujours visible.
- `Is Transition` n'est plus présenté comme un paramètre fonctionnel de Pit ; l'inspecteur affiche `Transition Mode = Intrinsic Pit Fall`.
- Si `Use Same Cell Coordinates = True`, les champs `Target Cell X/Y` sont désactivés.
- L'inspecteur affiche alors les coordonnées réellement demandées, c'est-à-dire la cellule source de la Pit.
- Si `Use Same Cell Coordinates = False`, `Target Cell X/Y` redeviennent éditables.
- `Target Level Id` et `Target Facing` restent configurables pour une Pit.
- `Require Use Action` est désactivé pour une Pit car il n'a aucune sémantique runtime.


---

## 2026-09-02 — PIT03.2 : trappe à deux volets

### Décisions validées

- Le modèle Pit à un seul Moving Mesh est supprimé.
- Une trappe contrôlée utilise exactement deux volets indépendants.
- Charnière gauche par défaut : (-85, 0, -5) cm.
- Charnière droite par défaut : (+85, 0, -5) cm.
- L'axe de charnière est Y local ; l'animation est donc portée par Pitch.
- Le volet gauche ouvre à -80° et le volet droit à +80° par défaut.
- Les meshes de volets sont des champs dédiés de l'archetype : PitLeftLeafMesh et PitRightLeafMesh.
- Les meshes peuvent être authored autour de leur centre géométrique ; le runtime crée et positionne les pivots.
- Un seul volet configuré est invalide.
- Sans deux volets, la Pit est une fosse statique toujours ouverte.
- MovingMesh/MovingMaterial sont désormais invalides pour SupportedType=Pit.
- Les reversals, événements Opened/Closed et changement gameplay à l'endpoint restent inchangés.


---

## 2026-09-02 — PIT03.2 : correction du pivot sans déplacer le volet fermé

### Décisions validées

- Les meshes actuels de volets ont déjà leur position fermée correcte dans l'espace local de la Pit.
- Déplacer une charnière ne doit donc jamais translater visuellement le volet à l'état Closed.
- Pour une charnière locale `H`, le composant volet reçoit la translation relative `-H`.
- À rotation nulle, `H + (-H) = 0` : le transform fermé authored est strictement conservé.
- Lors de l'ouverture, la rotation du parent hinge fait orbiter le volet autour de la charnière souhaitée.
- Les valeurs de référence restent Left=(-85,0,-5), Right=(+85,0,-5), angle 80°.


---

## 2026-09-02 — PIT03.2 : Open active immédiatement

### Décisions validées

- Une commande `Open` rend la Pit gameplay Open immédiatement, sans attendre la fin de l'animation des volets.
- Un groupe qui entre sur la cellule pendant Opening tombe immédiatement via PIT01.
- Les World Items présents sont routés immédiatement via PIT02.
- L'événement `Opened` est émis lors du passage gameplay à Open, donc à réception de la commande.
- La collision des deux volets est désactivée dès le début de Opening.
- La fermeture reste asymétrique : gameplay Open et collision désactivée pendant Closing, puis Closed uniquement à l'endpoint complètement fermé.
- Une inversion Closing -> Opening ne réémet pas `Opened` si la Pit n'avait jamais cessé d'être gameplay Open.


---

## 2026-09-02 — PIT01 : impact audio et caméra à l'atterrissage

### Décisions validées

- Le son d'impact du groupe est joué uniquement après un `TravelToDungeonLevel()` réussi.
- L'audio appartient au Party Pawn et utilise une liste `PitFallLandingSounds` distincte du cri de chute.
- L'impact caméra est un offset vertical du SpringArm, jamais un déplacement du Pawn.
- Valeurs par défaut : 14 cm de compression, 0,07 s d'impact, 0,16 s de récupération.
- Le feedback d'atterrissage se compose avec le Head Bob existant dans `ApplyCameraOffsets()`.
- Un échec de transition ne joue ni impact sonore ni bump caméra.


---

## 2026-09-02 — Pit : contrat d'archetype aligné sur PIT03.2

### Décisions validées

- `EGridLevelObjectType::Pit` exige désormais explicitement une `RuntimeActorClass`.
- Le runtime actor canonique provisionné reste `AGridPitTrapdoorActor`.
- `Pit` ne retourne plus vrai pour `UsesMovingMeshParams()` : le vieux `Moving Mesh` mono-volet est définitivement hors contrat.
- `Pit` conserve `UsesFixedMeshParams() = true` pour la géométrie permanente de la fosse.
- Les volets passent uniquement par `PitLeftLeafMesh` et `PitRightLeafMesh`.


---

## 2026-09-02 — ITEM-SPARKLE01 : World Item Sparkle Presentation

### Décisions validées

- Le scintillement est une propriété générique de `UGridItemDefinitionAsset`, pas un comportement codé spécifiquement pour les clés.
- L'effet est actif uniquement dans l'état World Pickup.
- Un item attaché, tenu ou retiré du monde ne scintille pas.
- Le matériau de base de l'item n'est jamais modifié.
- `AGridItemActor` utilise un second `UStaticMeshComponent` de présentation, sans collision, physique ni ombre.
- Un `UMaterialInstanceDynamic` fournit `SparkleColor`, `SparkleIntensity`, `SparkleSpeed`, `SparkleVariation` et `SparklePhase`.
- L'animation temporelle appartient au matériau GPU ; aucun Tick C++ de scintillement n'est ajouté.
- `SparklePhase` désynchronise plusieurs items à partir de leur identité runtime.
- Un asset avec World Sparkle activé sans matériau est invalide.
- Le mode de réceptacle `PhysicalAtHit` est considéré comme une présentation physique World Pickup et peut donc scintiller ; les placements attachés restent OFF.

---

## 2026-09-03 — ITEM-PHYSICS01 : stabilisation physique des pickups monde

### Décisions validées

- Les pickups libres restent des rigid bodies Chaos : collision `PhysicsActor`, gravité et `SimulatePhysics` demeurent la source de vérité de leur pose.
- `UGridItemDefinitionAsset` expose désormais `bUseItemWeightAsWorldPhysicsMass` et `WorldPhysicsInitialTiltDegrees`.
- L'utilisation de `Weight` comme masse physique est opt-in afin de ne pas modifier le comportement des anciens items.
- Le tilt initial est déterministe à partir de l'identité runtime et ne sert qu'à casser un équilibre numérique parfait, par exemple une gemme debout sur sa pointe.
- Le nudge est appliqué lors d'un placement initial de niveau ou d'un dépôt frais dans le monde, jamais lors de la restauration d'une sauvegarde.
- La pose finale reste entièrement déterminée par Chaos et la collision du `WorldMesh`.
- Filtre Automation : `Grimrock.Items.ITEM_PHYSICS01.WorldPickupSettling`.


---

## 2026-09-03 — MON-AI-BLOCKED-INVESTIGATION01 : attente stable derrière un obstacle

### Décisions validées

- Une cible encore audible mais temporairement inaccessible n'est pas considérée comme perdue.
- `ProcessInvestigation()` reste en activité `Investigating` et n'appelle plus `BeginSearch()` tant que `bCanHearParty=true` et qu'aucun chemin n'existe.
- Le monstre ne lance donc plus les rotations de recherche répétées qui pouvaient apparaître comme un tremblement derrière une porte grillagée.
- Une nouvelle tentative de pathfinding est planifiée après 0,25 s ; l'ouverture de la porte permet alors une reprise naturelle du déplacement.
- Lorsque l'ouïe est perdue, le cycle historique de recherche MON14.3 reste inchangé.
- Test Automation : `Grimrock.Monsters.MON14.3.BlockedHearingWait`.

## 2026-09-04 — MATERIAL-OWNERSHIP01 — Static Mesh Material Slots autoritaires

- Suppression définitive de `PreviewMaterial`, `FixedMaterial`, `MovingMaterial`, `PitLeftLeafMaterial` et `PitRightLeafMaterial` de `GridObjectArchetypeAsset`.
- Le runtime et la preview ne transportent plus de matériau d'archétype : ils assignent le Static Mesh et conservent ses Material Slots.
- Les matériaux de présentation explicitement distincts (par exemple chaîne de porte, sparkle item, override plafond éditeur) restent hors de ce contrat.

## 2026-09-14 — WORLDOBJ-CLASS01 — Classification simplifiée

- `SupportedType` / Gameplay Type est l'unique classification fonctionnelle principale d'une World Object Definition.
- Le Gameplay Type `Relocation` remplace définitivement l'ancien type Teleporter pour les escaliers, portails et passages automatiques.
- `EGridObjectCategory`, `ObjectCategory` et la catégorie de palette portée par la définition sont supprimés sans compatibilité.
- `FGridObjectPaletteEntry.PaletteCategory` est l'unique autorité de groupement de palette.
- `Stairs_Up` et `Stairs_Down` sont des Relocations de sol, classées `Navigation` dans la palette, avec une destination par défaut non configurée.
- `bRelocationInitiallyEnabled` porte l'état initial d'une Relocation et vaut vrai par défaut.


---

## 2026-09-25 — MON13.6 : Encounter Start Reliability

- `StartEncounter` conserve son spawn atomique MON13 mais porte désormais une intention explicite d'entrée en combat.
- Une rencontre explicitement déclenchée ne dépend ni de la LOS ni du Facing ; ces règles restent celles des monstres d'exploration MON14.1.
- L'intention d'engagement passe toujours par `UGridAutomaticPerceptionEngagementSubsystem`, le checkpoint pré-combat et un point runtime sûr.
- Une demande de rencontre temporairement bloquée par une action ou un mouvement est replanifiée au lieu d'être perdue.
- Répéter `StartEncounter` pendant une vague active ne respawn rien mais réémet l'engagement.
- Plusieurs `EncounterGroupId` déclenchés dans la même fenêtre différée sont coalescés sans perte ; les monstres hors groupe restent exclus.
- Aucun Tick IA, aucun nouvel objet de grille et aucune dépendance directe Encounter -> TurnManager n'est introduit.
- Document : `docs/Design/MON13_6_ENCOUNTER_START_RELIABILITY.md`.


---

## 2026-09-25 — MON14.3.3 : Monster Movement Authority Cleanup

- Le pipeline automatique MON14.1/MON14.3 préexistant est l'unique amorçage de l'exploration ; `BootstrapRuntimeExploration()` et `ProcessMonsterNow()` sont supprimés.
- `UGridMonsterBehaviorComponent` est l'autorité de réconciliation de `MonsterState` avec perception + `LastKnownPartyCell`.
- `Alert/Pursuing` sans connaissance exploitable du groupe est normalisé en `Idle`.
- Capture et Restore utilisent la même règle pure.
- `StartCombatForEncounterGroups()` renseigne la cellule courante du groupe comme cible mémorisée avant le combat forcé.
- Abort et Finish réconcilient les participants vivants après annulation des présentations.
- `CancelAttackPresentation()` ne force plus `Pursuing` hors contexte : une annulation active repasse par l'invariant d'awareness du Behavior.
- Une entrée de patrouille est remise à zéro lorsque l'Actor associé au même PersistenceId change.
- `ApplyMonsterPlacementMetadata()` reste autoritaire pour `EncounterGroupId`, `PatrolMode` et `PatrolWaypoints`.
- Movement, Occupancy et Pathfinder restent inchangés.
- Les tests de patrouille/alarme utilisent le pipeline automatique de production au lieu de `ProcessMonsterNow()`.

## 2026-10-04 — DOC-CLOSURE01 / rebaseline documentaire

### Décisions validées

- La baseline runtime/content canonique clôturée est `9045ef2db75c09997db4fc65dbf99d4598f4df5c`.
- `master == origin/master` a été confirmé avant la validation finale.
- Régression globale : **1026/1026**, 0 warning, 0 échec, 0 non exécuté.
- Win64 Shipping : Build/Cook/Stage/Package/Pak/Archive validés ; cook 0 error / 0 warning ; AutomationTool ExitCode=0.
- MON21.6 est **VALIDÉ / CLOS**.
- MAP-THEME01 est **VALIDÉ / CLOS**.
- CPP-CLEAN01 est **VALIDÉ / CLOS**.
- RUNTIME-TRANSFORM-DIAG01 est **VALIDÉ / CLOS**.
- Les anciennes remarques Weekly correspondantes sont historiques et ne doivent pas redevenir des jalons actifs sans nouvelle régression.
- DOC-CLOSURE01 est un commit **documentation-only** : il avance le HEAD Git sans modifier la baseline runtime/content validée et ne nécessite pas de rerun UE à lui seul.
- Les documents historiques datés restent valides pour leur époque ; les documents de synthèse rebaselinés au 4 octobre 2026 priment pour l’état courant.


## 2026-10-05 — UI-COMBAT-UNIFY01 : Normalize Combat HUD Widget Contracts

### Décisions validées

- `WBP_GridCombatActionPanel` reste un composant de présentation réutilisable ; il ne possède plus de responsabilité viewport.
- `WBP_GridCombatHud` reste l'unique propriétaire de la présentation combat plein écran et crée les quatre panneaux de membres.
- Le fallback natif `EnsureStatusWidgets()` est supprimé : `Text_StatusEffects` et `Text_StatusFeedback` appartiennent au Widget Blueprint.
- Les paramètres éditables des deux contrats passent par `EditDefaultsOnly` et les catégories `Combat|UI|...` afin d'être réglés de manière cohérente dans les defaults des WBP.
- `PartyMemberPanelSpacing` devient le réglage unique de l'espacement horizontal des panneaux générés dans `Panel_PartyMembers`.
- Aucun `.uasset` n'est modifié à l'aveugle ; la migration du Widget Tree reste manuelle dans UE 5.5.4.
- La référence d'authoring courante devient `docs/Design/UI_COMBAT_WIDGETS_CURRENT.md` ; MON12.1, MON12.7, UI-GLOBALHUD01.3 et UI-COMBAT-CLEAN01 restent historiques.
- Validation locale requise avant clôture : `Grimrock.UI.CombatUnify01`, `Grimrock.Monsters.MON12.CombatActionPanel`, `Grimrock.Monsters.MON12.CombatHUD`, `Grimrock.RPG.MON16.6` et `Grimrock.UI.GlobalHud01`.


## 2026-10-05 — UI-COMBAT-LAYOUT01 : Adjustable Bottom Combat Layout [SUPERSEDED par UI-COMBAT-UNIFY02]

### Décisions validées

- `PersistentHudBottomClearance` est une marge commune aux deux surfaces de combat basses : `Panel_PartyMembers` et `Panel_CombatBottomRight`.
- La valeur par défaut reste 56 px mais le minimum configurable devient 0 afin de ne pas imposer une position au designer.
- `PartyMembersPositionOffset` déplace indépendamment le groupe des quatre panneaux personnages.
- `CombatControlsPositionOffset` déplace indépendamment PAM / Fin du tour / texte de refus.
- Les offsets sont ajoutés à la translation authored du Widget Blueprint ; aucune position Designer n'est écrasée.
- Convention des offsets : X positif vers la droite, Y positif vers le bas.
- `WBP_GridCombatActionPanel` ne reçoit aucune propriété de position viewport : il reste un enfant réutilisable, positionné par le HUD parent.
- Filtre Automation dédié : `Grimrock.UI.CombatLayout01`.


## 2026-10-05 — UI-COMBAT-UNIFY02 : Single Bottom Layout Authority

### Décisions validées

- UI-COMBAT-LAYOUT01 est annulé : `PartyMembersPositionOffset`,
  `CombatControlsPositionOffset` et `PersistentHudBottomClearance` sont
  supprimés du C++.
- Le runtime ne translate plus les surfaces basses du Combat HUD.
- Le double Canvas `Canvas_Root -> Panel_CombatHud` est considéré comme une
  dérive de la hiérarchie historique et doit être supprimé manuellement.
- `Panel_CombatHud` devient la racine unique du WBP et doit être un `Overlay`.
- `Panel_PartyMembers` et `Panel_CombatBottomRight` deviennent frères dans
  un unique `HorizontalBox_CombatBottomBar`.
- Les deux slots utilisent `Vertical Alignment = Bottom` ; un Spacer Fill les
  sépare horizontalement.
- La marge au-dessus de la barre persistante est authored une seule fois via le
  `Padding Bottom` du slot Overlay de `HorizontalBox_CombatBottomBar`.
- `WBP_GridCombatActionPanel` conserve `SizeBox_ActionPanel` comme racine :
  ce SizeBox définit une taille intrinsèque, pas une position écran.
- Aucune nouvelle couche ni aucun fallback legacy de positionnement n'est ajouté.


---

## 2026-10-08 — RPG-SKILL01 : Skill Point Economy

### Décisions validées

- Aucun compteur Skill Point n'est persisté.
- `Granted = Level + 3` et `Spent = somme des SkillRanks`.
- `FGridCharacterInventoryState::SkillRanks` reste l'autorité durable.
- `FRPGSkillPointService` est l'unique économie joueur : achat de rang,
  plafond par niveau et Safe Undo limité à la session courante.
- `FRPGSkillService` reste une primitive métier de rang, pas une voie joueur
  parallèle de dépense de points.

## 2026-10-08 — RPG-LEVELUX01 : Level Up non modal / Save v24

### Décisions validées

- La popup Level Up modale et son blocage input/pause sont supprimés.
- `URPGLevelUpNotificationSubsystem` ne possède qu'une file transitoire de
  toasts ; aucun acknowledgement durable n'existe.
- `LastAcknowledgedLevel` est supprimé du personnage et du Save.
- `UGrimrockPartySaveGame::CurrentSaveVersion = 24`, exact-match, sans
  migration arrière.

## 2026-10-08 — RPG-ATTR01 : Attribute Point Economy

### Décisions validées

- Aucun compteur Attribute Point n'est persisté.
- Les points accordés dérivent de `floor(Level / 4)`.
- `Character.Attributes` reste l'autorité durable ; le budget dépensé est
  reconstruit depuis Class + Race + Attributes.
- `FRPGAttributePointService` porte achat et Safe Undo de session.

## 2026-10-09 — UI-RPG-DESC01 : contrat final Talent

### Décisions validées

- Fiche unique : NOM / TYPE / STATUT / PRINCIPE / EFFETS /
  [UTILISATION] / [VARIANTES] / ACQUISITION.
- 6 classes, 18 branches, 90 Talents conceptuels : 86 simples et exactement
  4 familles à variantes exclusives.
- Consultation d'un Talent != acquisition ; TYPE != STATUT.
- Aucun ComboBox de variante ; toutes les variantes sont visibles
  simultanément.
- Le panneau de détail est vide avant le premier Talent consulté.
- Les 15 recettes de l'Alchimiste utilisent des noms joueur canoniques ;
  `Recipe_*` reste une identité gameplay et n'est jamais humanisé comme
  libellé.
- LOC01 est une évolution future de localisation, pas une dette DESC01.

## 2026-10-09 — UI-RPG-CODE-AUDIT01 : suppression des compatibilités mortes

### Décisions validées

- `FRPGTalentRuntimeService`, `FRPGSkillRuntimeService` et leurs tests
  auto-référentiels sont supprimés.
- `FGridTalentEntryView`, `FGridSkillsPageView::Talents` et
  `GetTalentEntry*` sont supprimés après recompilation réussie de
  `WBP_GridSkills`.
- `CollectAutomaticSatisfiedRequirements()` est supprimé ; le chemin générique
  `CollectSatisfiedRequirements()` reste l'autorité.
- Les Talents passent uniquement par
  `FRPGClassProgressionService` /
  `FRPGClassProgressionTransactionService` puis
  `FGridSkillsPageService -> FGridTalentTreeView`.
- Les Skills joueur passent par `FRPGSkillPointService` ; aucune façade de
  mutation parallèle n'est conservée.


---

## 2026-10-17 — UI-PARTYHUD01.5 : persistance de l'ordre des portraits

- `PartyPortraitOrder` est une préférence de présentation UI keyed uniquement par les `CharacterId` actifs.
- L'ordre autoritaire gameplay de `ActiveCharacters` et `ActiveEquipment` n'est jamais réordonné.
- Le runtime conserve `UGridPartyInventoryComponent::PartyPortraitOrder` comme donnée transient.
- `UGrimrockPartySaveGame` persiste une copie `TArray<FGuid> PartyPortraitOrder`.
- Le schéma exact-match passe de **v24 à v25**.
- La v24 est rejetée ; aucune migration arrière n'est maintenue.
- Au chargement, l'ordre sauvegardé est resanitisé : ids invalides/obsolètes/dupliqués supprimés, personnages actifs manquants ajoutés.
- New Game efface explicitement l'ordre précédent.


---

## 2026-10-17 — UI-PARTYHUD01.6 : contenu du tooltip de portrait

- Le tooltip de portrait reste compact : nom, classe, niveau, PV, mana lorsque
  le personnage possède un pool de mana, armure physique et armure magique.
- Les écrans détaillés restent propriétaires de l'équipement, du poids, des
  caractéristiques, résistances, Skills, Talents et statuts détaillés.
- Le portrait réutilise `NavigationTooltipWidgetClass` du Persistent HUD ; aucun
  second asset UMG de tooltip n'est introduit.
- Le read model du rail porte les textes d'identité et le niveau ; UMG ne lit
  pas directement `FGridCharacterInventoryState`.
- Les références d'armure du rail appliquent le contrat RPG03.3 complet,
  y compris les modificateurs C2 de référence.
- UI-PARTYHUD01.6 ne modifie pas le SaveGame ; le schéma reste v25 exact-match.


---

## 2026-10-17 — UI-PARTYHUD01.7 : hiérarchie visuelle et filigrane de drag

- Le Persistent HUD est un layer de contexte bas : `PersistentHudZOrder = 25`.
- Character Sheet / Inventory / Skills / Map restent au-dessus sur leurs layers
  100+ ; les modales et le curseur custom conservent leurs layers supérieurs.
- Le drag d'un portrait utilise un clone du même portrait comme
  `DefaultDragVisual`, opacité 0.45, sans sélection ni tooltip et non
  hit-testable.
- Le pivot du drag devient `CenterCenter` afin que le filigrane reste lisible
  sous le pointeur.
- Aucun état gameplay, ordre de roster ou schéma SaveGame n'est modifié.


---

## 2026-10-17 — UI-PARTYHUD01 : clôture

- Les sept sous-jalons UI-PARTYHUD01 sont clos.
- Le rail permanent du groupe reste une projection du
  `UGridPartyInventoryComponent`.
- L'ordre visuel est identifié par `CharacterId`, séparé du roster gameplay et
  persisté dans SaveGame v25.
- Le Persistent HUD est un layer de contexte bas et ne recouvre plus les
  fenêtres Character Sheet / Inventory.
- Le drag dispose d'un ghost semi-transparent ; sélection, tooltip et curseur
  custom restent indépendants.


---

## 2026-10-17 — MON21.4.2 : snapshot Quest durable

- `UGridQuestSubsystem::CampaignState` reste l'autorité runtime transient.
- `UGrimrockPartySaveGame` persiste une copie
  `FGridCampaignQuestRuntimeState CampaignQuestState`.
- Le schéma exact-match passe de **v25 à v26** sans migration arrière.
- Le subsystem expose capture, validation d'un snapshot arbitraire et restore
  atomique.
- Un snapshot invalide ne peut pas modifier `CampaignState`.
- Le registre de définitions reste transient ; le scan dungeon-wide est réservé
  à MON21.4.3.
- Le branchement Pawn Save/Load est réservé à MON21.4.4.


---

## 2026-10-17 — MON21.4.2 : validation et suspension

- MON21.4.2 est validé localement : 3/3, 0 warning, 0 échec.
- La characterization MON21.4 reste 4/4.
- TD07.3.2 SaveContract reste 4/4.
- UI-PARTYHUD01 reste 18/18 après le passage SaveGame v26.
- MON21.4 est suspendu volontairement à la demande de l'utilisateur.
- Aucun travail MON21.4.3/.4/.5 ne doit être engagé sans nouveau feu vert.
- Le point de reprise autoritaire est MON21.4.3 — Dungeon-wide Quest Definition Registration.

---

## 2026-10-24 — ARMEMENT01.10.3.3.4 : frontière C++ / Designer UMG (rectification)

- Décision **explicite** du développeur : **la logique de calcul ET le pilotage des widgets restent en C++** ; le **WBP Designer** est seul responsable de la hiérarchie, des TextBlocks et de leurs propriétés graphiques.
- L'interprétation antérieure (« C++ = valeurs brutes seulement, toute logique d'interface dans les Graphs ») était **incorrecte et annulée**.
- Le C++ lit les chaînes localisées `ST_UI`, calcule les valeurs, formatte les `FText` dynamiques, exécute `SetText` sur des composants authorés, masque/affiche les sections et crée les instances **d'un WBP de ligne complet** (jamais ses cellules individuellement).
- Les propriétés visuelles (police, taille, couleur, marge, colonne et alignement) sont configurées et modifiables dans le Designer. Les Event Graphs doivent rester minimaux ; ils n'ont pas à réimplémenter du code natif.
- Application concrète : `UGridCombatTooltipWidget` alimente `WBP_GridCombatTooltip`, et `UGridCombatArmorRowWidget` alimente les quatre TextBlocks de `WBP_GridCombatArmorRow`. Reparenting et suppression des Graphs historiques à réaliser dans UE Editor, sans édition binaire des `.uasset`.
- Les anciennes infobulles textuelles restent le repli jusqu'à validation PIE. Tests C++ et capture UMG nécessaires avant clôture du jalon.
- Référence permanente : `docs/UI_UMG_PRESENTATION_CONTRACT.md` ; localisation : `docs/UI_WBP_LOCALIZATION_WORKFLOW.md`.

---

## 2026-10-24 — ARMEMENT01.10.3.3.4 : validation C++ et clôture restante

- Les tests ciblés sur le présentateur C++ ont **réussi 3/3**, 0 avertissement, 0 échec, code de sortie 0 : rapport utilisateur `Saved/Automation/TD04/TD04-20261024-152922`.
- L'utilisateur a indiqué avoir réglé la propriété `Armor Row Widget Class` du WBP principal, avec un résultat paraissant fonctionnel. **Aucune preuve complète de PIE ni de nettoyage des Graphs n'a encore été fournie.**
- Audit distant : les deux `WBP_GridCombatTooltip.uasset` et `WBP_GridCombatArmorRow.uasset` **ne sont pas encore présents dans `master`** sous `Content/GrimrockPrototype/Blueprints/UI/EventFeed/`. Il faut les enregistrer dans Unreal puis les versionner via Git LFS, dans un seul commit spécifique après la recette.
- **Ne pas retirer `PresentCombatTooltip` du C++ avant la suppression de son override dans le WBP et la publication des assets nettoyés**. Conserver temporairement la compatibilité malgré le code inutilisé pour éviter des références Blueprint cassées.
- Prochaine étape : nettoyage des Graphs en UE, tests `ARMEMENT01.10` et `EventHUD01`, capture PIE et commit des assets ; seulement ensuite supprimer le code de compatibilité, dans un jalon distinct.

---

## 2026-10-24 — ARMEMENT01.10.3.3.7 : tooltip combat réellement explicatif

- L'Event Feed conserve son calcul compact. La tooltip ne le recopie plus : elle nomme séparément le jet, `SourceAccuracy` (précision globale de l'attaquant) et `AttackAccuracyBonus` (modificateur de l'attaque), puis le total.
- La Défense explique la base, l'esquive du défenseur, le total et le **pourquoi du résultat** (comparaison, 1 ou 20 naturel, attaque garantie et critique effectif).
- Pas d'attribution fictive de la précision globale à un item, une caractéristique ou une compétence : cette granularité n'est pas dans la trace actuelle.
- Les coups directs sans jet et les bonus/malus zéro/négatifs sont pris en charge. La logique, la localisation dynamique et les `SetText` restent en C++; les styles et le layout restent dans les WBP.
- 18 nouvelles clés `Combat.Tooltip.Attack.*`, `Defense.*` et `Outcome.*` dans `UI.csv`. **Matérialisation de `ST_UI` requise** sur le poste Unreal avant validation.
- Deux nouveaux tests d'automation, **6 tests attendus** pour le filtre ARMEMENT01.10.3.3, non validés tant que les logs utilisateurs et la capture PIE ne sont pas fournis.
- Référence : `docs/Design/ARMEMENT01_10_3_3_COMBAT_TOOLTIP_STRUCTURE.md` §4.2.



---

## 2026-10-24 — ARMEMENT01.10.3.3.8 : une ligne modifiable = un composant Designer

- Validation .7 **6/6**, ST_UI matérialisée et affichage PIE confirmé ; problème restant : `Text_Attack` et `Text_Defense` imposent des blocs multilignes uniformes.
- Demande : pouvoir modifier **individuellement** chaque composante de Jet d'attaque et Défense via les propriétés des TextBlocks dans l'éditeur UMG, sans déplacer la logique en Blueprint.
- Décision : neuf nouveaux TextBlocks dans le **Designer WBP existant** (jet, précision source, précision action, total attaque ; base défense, esquive, total défense, issue, critique). C++ fournit leurs FText localisés, la visibilité et les conditions.
- **Compatibilité** : conserver les deux vieux champs `Text_Attack` et `Text_Defense` comme fallback tant que les neuf nouvelles liaisons ne sont pas présentes, sans double rendu. Préserver les .uasset locaux et le travail utilisateur sur `UI.csv`.
- Aucun widget individuel construit en C++, pas de paramétrage typographique natif, pas de Graph obligatoire et pas de nouvelle clé ST_UI. Test de non-régression additionnel, **7/7 attendus** sur le filtre.
- Référence : `docs/Design/ARMEMENT01_10_3_3_COMBAT_TOOLTIP_STRUCTURE.md` §4.3.


---

## 2026-10-24 — ARMEMENT01.10.3.3.9 : suppression des fallbacks graphiques historiques

- L'utilisateur confirme 7/7 tests et une présentation UMG opérationnelle avec les neuf champs indépendants. Nouveau commit utilisateur `92c1d234` enregistre les deux WBP et ST_UI.uasset sur master.
- Décision : plus aucun champ legacy `Text_Attack/Text_Defense` ni doublon `PresentCombatTooltip` ; supprimer également la projection historique `AttackDice` et le texte multiligne recomposé pour le fallback UMG.
- Les 9 champs Attaque/Défense du Designer deviennent le contrat exclusif. Une classe WBP incomplète provoque le repli **générique de l'Event Feed**, sans conserver une deuxième UI graphique.
- Migration sûre en deux étapes : supprimer d'abord les champs et l'override du WBP dans Unreal avec les anciennes fonctions C++ disponibles, sauvegarder, **puis** tirer le C++ nettoyé. Un .uasset ne se modifie pas dans le connecteur GitHub.
- Test de contrat natif additionnel, 8 tests ciblés attendus, puis les régressions ARMEMENT01.10 et UI.EventHUD01 ; le jalon n'est clos qu'après les logs, recette PIE et versionnement sélectif des assets.
- Contrat : `docs/UI_UMG_PRESENTATION_CONTRACT.md` et `docs/Design/ARMEMENT01_10_3_3_COMBAT_TOOLTIP_STRUCTURE.md` §4.4.

---

## 2026-10-24 — ARMEMENT01.10.3.3.10 : rendre visibles les étapes réelles des dégâts

- Retours PIE du Guerrier : 4 armes testées, dégâts selon Excel, équipement et SaveGame opérationnels. La rubrique DÉGÂTS ne montrait qu'un résultat « après modificateurs et résistances » ; le problème relève de la **présentation**, pas du résolveur.
- Autorité : `FGridCombatDamageTrace` et ses étapes réellement enregistrées à l'impact ; ne pas inférer une origine d'attribut à partir de `SourceDamageBonus` agrégé, ne pas mélanger pré-armure et perte PV.
- Décision : 12 TextBlocks de dégâts éditables indépendamment dans le Designer, propriétés visuelles jamais définies en C++ ; l'ancien `Text_Damage` est retiré, sans fallback graphique.
- 14 clés localisées `UI.csv → ST_UI` ; 3 tests automatisés additionnels attendus = filtre ciblé 11/11 ; aucun changement du resolver, du catalogue Excel, des armes, des contraintes de mains, du WBP ABSORPTION ou des SaveGames.
- Le code et CSV peuvent être publiés sur master ; les nouveaux composants WBP et `ST_UI.uasset` doivent **être créés/sauvegardés dans UE5.5.4**, puis validés localement et committés sélectivement.
- Guide : `docs/Design/ARMEMENT01_10_3_3_10_DAMAGE_TOOLTIP_DETAILS.md`.

---

## 2026-10-26 — RPG-SHIELD02.1 : armures physique/magique rechargeables (contrat)

- Référence contrôlée : manuel officiel DOS2 — deux réserves physiques/magiques absorbantes qui bloquent dégâts et statuts appropriés, **réinitialisées en fin de combat** ; récupération pendant combat par actions autorisées et repos hors combat.
- Décision de gameplay : recharger intégralement les deux armures après **victoire normale** ou **repos explicite** ; conserver le d20, les résistances, la déplétion pendant combat, les références propres aux équipements et la protection des statuts. Aucun soin automatique PV/mana, aucune destruction/« réparation obligatoire » du bouclier.
- État du code : `FinishCombat(Victory)` existe, mais la recharge n'y est pas encore ; `IsPartyAtRest` n'est **pas** du repos. La sauvegarde disque et les chemins de dégâts de surfaces/restauration d'alliés requièrent revue.
- Ce commit ne change **aucun gameplay** et ne valide aucun test Unreal. Les phases d'exécution seront RPG-SHIELD02.2 (fin de combat), .3 (repos), .4 (chemins de dégâts/restauration), .5 (persistance).
- Source de vérité : [RPG_Shields_Protection_Contract_v0_2.md](../Rules/RPG_Shields_Protection_Contract_v0_2.md) ; v0.1 conservée avec renvoi historique.

---

## 2026-12-06 — ARMEMENT-LEVEL05 : cinq niveaux d'armement

- Décision propriétaire : ARM N1–N5, niveau physique fixe ; rareté indépendante, uniques nommés conservés. N0 non ARM et niveau personnage inchangés. Pas de multiplicateur WD de rareté ni de forge qui monte le niveau.
- Conserver 82 archétypes, 22 ARM matérialisés, 14 onglets du classeur vérifié. Ancres statistiques candidates 1/6/10/15/20 ; migration par bande, avec différence de caractéristiques intermédiaires explicitement assumée et à recetter.
- Protéger les sauvegardes v27 et les données natives ; pas de conversion implicite ni de runtime intermédiaire incohérent. Reporter dorure et suite d'INSPECTION02 jusqu'au nouveau socle.
- Contrat cible : [ARMEMENT-LEVEL05](Armement/ARMEMENT_LEVEL05_SPECIFICATION.md). Le runtime N1–20 reste autoritaire avant la bascule.

### 2026-12-06 — LEVEL05 : les parties du prototype sont jetables

Décision explicite du propriétaire : abandonner la migration des sauvegardes v27 et les transferts intermédiaires. Incrémenter la version à la bascule, refuser les anciennes parties et tester le format courant avec une partie neuve. Aucun nouveau travail de compatibilité/archivage des parties sans besoin explicite. Conserver le travail de création, les catalogues, les Readables et les modifications locales. Supprimer les outils temporaires LEVEL05 déjà devenus inutiles ; accélérer la bascule des cinq niveaux.
