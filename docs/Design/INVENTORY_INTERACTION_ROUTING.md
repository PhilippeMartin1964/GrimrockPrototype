# Inventory Interaction Routing

> **ARM-CLEAN06 — ARCHITECTURE CIBLE APPROUVÉE (13.11.2026).** [Contrat](../Architecture/ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md), [migration](../Architecture/ARM_CLEAN06_MIGRATION_PLAN.md). Les mécaniques/tests historiques demeurent ; les anciens schémas DataAsset sont remplacés. **Migration clôturée. Les schémas et procédures de migration de cette page sont historiques.**


Ce document consolide le routage Blueprint / C++ des interactions d'inventaire. Il décrit le système tel qu'il doit rester maintenable après l'ajout du menu contextuel, des actions par index, des swaps atomiques, des transferts vers les cibles en face du groupe et du panneau paper doll UI-INV2B.

## Règle générale

`C++ = règles, validation, exécution gameplay`.

Le C++ possède l'état d'inventaire, les règles de compatibilité, les transferts atomiques, les effets gameplay et les logs.

`Blueprint / UMG = présentation, layout, relai d'intention`.

Les Blueprints affichent les slots, tooltips, menus et panneaux. Ils captent les événements UI, puis appellent une fonction C++ explicite. Ils ne doivent pas contenir de logique gameplay durable.

```mermaid
flowchart LR
    Mouse["Clic souris / drag"] --> UMG["Blueprint / UMG"]
    UMG --> Intent["Relai d'intention<br/>SlotType, SlotIndex, EquipmentSlot, ActionIndex"]
    Intent --> CPP["C++"]
    CPP --> Validation["Validation gameplay"]
    Validation --> Execution["Exécution atomique"]
    Execution --> Refresh["Refresh UI / runtime"]
```

## Frontière avec le système souris monde

Deux modèles coexistent et ne doivent pas être confondus.

| Modèle | Déclencheur | Cible utilisée | Usage |
|---|---|---|---|
| Item tenu au curseur | Clic gauche monde avec un item déjà porté par le curseur | Cible sous la souris | Interaction directe : wall lock, réceptacle, dépôt monde, lancer |
| Action contextuelle d'inventaire | Clic droit sur un slot, puis bouton du menu | Cible face au groupe au moment de construire l'action | Action explicite : équiper, lire, insérer, placer, déposer |

Le clic gauche monde répond à la question :

```text
Que fait l'item que je tiens sur ce que je vise avec la souris ?
```

Le menu contextuel répond à la question :

```text
Quelles actions explicites sont disponibles pour cet item d'inventaire maintenant ?
```

La cible sous la souris est prioritaire pour le routage monde direct. La cible face au groupe est un contexte d'aide pour le menu clic droit, pas une substitution automatique au hit souris.

## UI-INV2B — Paper doll equipment

La cible visuelle officielle du panneau personnage est un paper doll :

- personnage vu de pied en cap au centre ;
- slots d'équipement autour du personnage ;
- panneau de stats séparé ;
- `Cursor` hors panneau d'équipement.

### Slots paper doll canoniques

Colonne gauche :

```text
Head       -> Tête
Amulet     -> Amulette
Shoulders  -> Épaules
Shirt      -> Chemise
Chest      -> Torse
Cloak      -> Cape
Bracers    -> Brassards
```

Colonne droite :

```text
Gloves     -> Gants
Belt       -> Ceinture
Legs       -> Jambes
Feet       -> Bottes
Ring1      -> Anneau I
Ring2      -> Anneau II
```

Bas :

```text
MainHand   -> Main principale
OffHand    -> Main secondaire
```

`Talisman`, `QuickSlot1`, `QuickSlot2` et `Accessory` ne sont pas des slots du paper doll validé. Ils pourront appartenir plus tard à une barre rapide ou un autre système.

### Etat fonctionnel actuel

Le C++ actuel peut router les slots déjà existants dans `EGridEquipmentSlot`. Les slots suivants sont la cible visuelle mais demandent encore un alignement C++ :

```text
Face
Shirt
Bracers
```

Tant que ces slots ne sont pas ajoutés au modèle, les Blueprints ne doivent pas tenter d'exécuter une mutation fonctionnelle sur eux.

## Tableau des interactions

| Interaction | Capture | Validation | Exécution | Refresh UI | Logs principaux |
|---|---|---|---|---|---|
| Clic gauche slot inventaire | `UGridInventorySlotWidget` puis `UGridInventoryWidget::HandleRegisteredSlotClicked` | `UGridInventoryWidget` et `UGridPartyInventoryComponent` | Fonctions cursor/inventory du composant | `RefreshInventory` après mutation | `GridInventory UI Drop`, `GridInventory SlotClicked` |
| Clic gauche slot équipement fonctionnel | `UGridInventorySlotWidget` avec `SlotType=Equipment` | `HandleEquipmentSlotClicked` puis composant inventaire | `TryEquipCursorItemToCharacterSlot` ou `TryTakeEquipmentSlotToCursor` | `RefreshInventory` après mutation | `GridInventory UI EquipmentClicked` |
| Clic slot placeholder | Blueprint ou widget slot désactivé | Aucune validation gameplay | Aucune mutation | Aucun refresh requis | Aucun crash attendu |
| Clic droit slot | `UGridInventorySlotWidget::NativeOnMouseButtonDown` | `BuildContextActionsForSlot`, `UGridItemContextActionLibrary` | Aucune mutation à l'ouverture | Blueprint ouvre `WBP_ItemActionMenu` | `GridInventory RightClick`, `GridItemActions Build` |
| Drag/drop | `NativeOnDragDetected` / `NativeOnDrop` | `HandleSlotDrop` | Inventaire vers inventaire délégué au composant (fusion ou swap) ; swap atomique pour les échanges avec l'équipement | `RefreshInventory`; sync visuel si équipement touché | `GridInventory UI Drop`, `GridInventory SwapSlots` |
| Clic action menu | `WBP_ItemActionButton` | Action reconstruite et validée par index | `ExecuteInventoryContextActionByIndex` puis `ExecuteResolvedInventoryContextAction` | `RefreshInventory` si action exécutée | `GridItemActions ExecuteByIndex`, `Execute ...` |
| Clic extérieur menu | `WBP_ItemActionMenu` click catcher | Blueprint vérifie que le clic est hors panneau | `CloseItemActionMenu("ClickOutside")` puis retrait du menu uniquement | Pas de refresh gameplay | `GridItemActionMenu Closed` |
| Tooltip hover | `WBP_ItemTooltip` / slot widget | Lecture passive | Aucune mutation | Affichage tooltip uniquement | Pas de log requis |
| Examiner | Menu action par index | Source physique et action valides | `TryOpenItemExamination` | `WBP_ItemExamination`, aperçu 3D ou icône ; refus si contexte invalide | `[ItemExamination] Opened` / `Open refused` |
| Lire | Menu action par index | Item lisible | `PresentItemReading` | Panneau Blueprint persistant | `GridItemActions Execute Read` |
| Placement sur cible | Menu action par index | Cible face au groupe, acceptation réceptacle | `UGridItemTransferService` | Refresh + sync visuel si source équipée | `GridItemActions Execute PlaceOnTarget`, `GridItemTransfer` |
| Insertion serrure | Menu action par index | WallLock face au groupe et clé compatible | `TransferInventorySlotToWallLock` | Refresh après succès | `GridItemActions Execute InsertIntoTarget`, `GridWallLock UnlockSuccess` |
| Equip | Menu action par index | Slot exact dans `SelectedAction.EquipmentSlot` | `EquipItemFromInventorySlot` | Refresh + sync visuel/lumière | `GridItemActions Execute Equip` |
| Enlever | Menu action par index | Slot source équipé et inventaire disponible | `UnequipItemToInventory` | Refresh + sync visuel/lumière | `GridItemActions Execute Unequip` |
| Drop au sol | Menu action par index | Source valide et runtime actif | `TryDropItemInstanceAtCell`, puis retrait source | Refresh + sync visuel si source équipée | `GridItemActions Execute DropToGround` |

## Flux clic gauche sur slot équipement

Flux cible pour un slot fonctionnel :

```text
UGridInventorySlotWidget
  -> SlotType = Equipment
  -> EquipmentSlot = EGridEquipmentSlot cible
  -> InventorySlotIndex = static_cast<int32>(EquipmentSlot)
  -> UGridInventoryWidget::HandleRegisteredSlotClicked
  -> UGridInventoryWidget::HandleEquipmentSlotClicked
  -> UGridPartyInventoryComponent
  -> RefreshInventory
```

Si le joueur tient un `CursorItem`, le système tente d'équiper l'item dans le slot cible. Si le joueur ne tient rien et que le slot est occupé, le système tente de prendre l'item au cursor.


## Flux clic droit

1. Le slot reçoit `RightMouseButton` dans `UGridInventorySlotWidget::NativeOnMouseButtonDown`.
2. Le slot appelle `OwningInventoryWidget->HandleItemSlotRightClicked(SlotType, SlotIndex)`.
3. `UGridInventoryWidget` reconstruit `LastContextItem`, `LastFacingTargetContext` et `LastContextActions`.
4. `UGridItemContextActionLibrary` résout la cible face au groupe et génère les actions compatibles.
5. `OnContextActionsRequested(SlotType, SlotIndex)` est diffusé.
6. `WBP_GridInventory` crée ou affiche `WBP_ItemActionMenu`.
7. Le Blueprint positionne seulement `Border_MenuPanel`, pas le widget plein écran.

Le clic droit d'inventaire ne déplace pas l'item et ne démarre pas une interaction monde.

## Flux drag/drop

1. `UGridInventorySlotWidget` crée un `UGridInventoryDragDropOperation` avec source, index et identité de l'item.
2. Le slot cible appelle `HandleSlotDrop(SourceType, SourceIndex, TargetType, TargetIndex)`.
3. Un transfert Inventory vers Inventory est toujours délégué à `UGridPartyInventoryComponent::TryMoveCharacterInventorySlot`, qui décide de fusionner deux piles compatibles ou d'échanger deux items différents. Le drag UI ne scinde jamais une pile.
4. Pour les échanges impliquant l'équipement, `HandleSlotDrop` peut tenter un swap atomique entre deux slots occupés.
5. Le swap valide chaque item contre son slot de destination avant mutation.
6. Si le swap est impossible, rien n'est déplacé.
7. Les autres flux continuent d'utiliser les fonctions historiques du composant/pawn pour les slots vides ou le Cursor.
8. Après mutation, l'UI est rafraîchie et les visuels équipés sont resynchronisés si un équipement visible est touché.

## Flux menu contextuel

Le menu visible doit toujours exécuter les actions par index.

Règle stricte : ne jamais appeler `ExecuteInventoryContextAction(ActionType, ...)` depuis le menu visible.

Le bouton doit appeler :

```text
ExecuteInventoryContextActionByIndex(SourceSlotType, SourceSlotIndex, ActionIndex)
```

L'ancienne API par `ActionType` reste disponible uniquement pour compatibilité technique. Elle refuse les actions ambiguës, par exemple plusieurs actions `Equip`, avec `Reason=AmbiguousActionType`.

## Flux lire

```text
Item lisible
  -> clic droit
  -> action Lire
  -> ExecuteInventoryContextActionByIndex
  -> Execute Read
  -> PresentItemReading
  -> WBP_InventoryBag crée WBP_ItemReadPanel
  -> fermeture par bouton ou clic extérieur
```

Après ramassage, `FGridItemInstance` est la source de vérité pour `ReadableContentAsset`, `ReadableContentId`, `ReadTitleOverride` et `ReadTextOverride`. Les transferts inventaire/équipement utilisent des copies complètes de la structure.

## Flux fermeture par clic extérieur

1. `WBP_ItemActionMenu` reste plein écran.
2. `Border_ClickCatcher` ou `Button_CloseArea` couvre l'écran derrière `Border_MenuPanel`.
3. Le clic extérieur appelle `OwnerInventoryWidget.CloseItemActionMenu("ClickOutside")`.
4. `UGridInventoryWidget` loggue `GridItemActionMenu Closed Reason=ClickOutside`.
5. Le Blueprint reçoit `OnItemActionMenuCloseRequested` et retire uniquement `WBP_ItemActionMenu`.

`RemoveFromParent` ne doit jamais viser `WBP_GridInventory`.

La fermeture est idempotente : si le menu est déjà fermé, l'appel ne doit pas produire d'erreur et ne doit pas modifier l'inventaire.

## Règles de maintenance

- Les Blueprints ne décident pas si un item est compatible avec une main, une armure, un bijou, une serrure ou un réceptacle.
- Les Blueprints ne retirent pas eux-mêmes un item de l'inventaire ou de l'équipement.
- Les Blueprints ne doivent pas ouvrir une porte, déverrouiller une serrure ou déplacer un item par logique locale.
- Toute action visible du menu conserve son `ActionIndex`.
- Toute mutation C++ doit préserver l'atomicité : succès complet ou aucun changement.
- Le Cursor peut rester pour les anciens flux, mais il n'est pas un slot paper doll.
- `Talisman`, `QuickSlot1`, `QuickSlot2` et `Accessory` ne doivent pas être traités comme slots paper doll.
- Les slots placeholders ne doivent pas muter l'inventaire tant que le C++ ne les supporte pas.

## Logs utiles

- `GridInventory RightClick`
- `GridInventory UI EquipmentClicked`
- `GridItemActions Build`
- `GridItemActions ExecuteByIndex`
- `GridItemActions Execute Equip`
- `GridItemActions Execute Unequip`
- `GridItemActions Execute DropToGround`
- `GridItemActions Execute PlaceOnTarget`
- `GridInventory SwapSlots`
- `GridEquipmentLight Recompute`
- `GridItemActionMenu Closed`
- `GridItemActionMenu Closed Reason=ClickOutside`
- `GridItemTransfer Success/Failed`

Le flux nominal de fermeture du menu ne doit pas produire de warning `RemoveFromParent`.


## UI-INV02 — transfert entre membres par portrait

Le drag d'inventaire transporte désormais `SourceCharacterIndex` en plus du slot et du `RuntimeObjectId`.

```text
UGridInventorySlotWidget::NativeOnDragDetected
    -> UGridInventoryDragDropOperation
    -> UGridPartyMemberWidget::NativeOnDrop
    -> UGridInventoryWidget::HandlePartyMemberItemDrop
    -> UGridItemTransferService::TransferInventorySlotToCharacter
```

Le service effectue le préflight de capacité, la mutation source, l'insertion destination et le rollback source en cas d'échec.

Un drag obsolète est rejeté si le `RuntimeObjectId` du slot source a changé. Le drag portrait transfère toujours la pile complète ; la sélection de personnage n'est pas modifiée par le drop.


## UI-SPLIT02 — monde interactif pendant l'inventaire

Le workspace split n'est pas un écran modal. WBP_CharacterSheet et WBP_InventoryBag occupent les bords, tandis que la zone centrale laisse le clic atteindre le monde.

Règle :

~~~text
split inventory visible + clic sur zone 3D
-> interaction monde autorisée

item action menu visible
-> interaction monde bloquée

page legacy plein écran visible
-> interaction monde bloquée
~~~

La prise d'un objet monde doit notifier UGridPartyInventoryComponent et rafraîchir automatiquement les deux fenêtres split.

## UI-SPLIT02 — presenter clic droit

Le clic droit natif reste dans UGridInventorySlotWidget/UGridInventoryWidget. La création visuelle de WBP_ItemActionMenu appartenait historiquement au Graph de WBP_GridInventory.

Après split, cette présentation doit vivre dans WBP_InventoryBag. Le C++ loggue désormais PresentationMissing si OnContextActionsRequested n'a aucun listener.


## UI-ITEM01 — tooltip read model

Le survol ne reconstruit aucune règle gameplay en Blueprint.

~~~text
UGridInventorySlotWidget
-> GetTooltipView()
-> FGridItemTooltipView
-> WBP_ItemTooltip
~~~

Les règles de lecture réutilisent `UGridItemContextActionLibrary::IsItemReadable()`. La comparaison d'équipement lit le même `SelectedCharacterIndex` et le même `UGridPartyInventoryComponent` que la feuille et le sac.
