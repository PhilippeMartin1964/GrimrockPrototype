# UI-ITEM01 — Item Tooltip and Equipment Comparison

Date : **21 septembre 2026**  
Statut : **UI-ITEM01 fonctionnel ; polish visuel en cours. UI-ITEM01-ICON01 : validation UE locale requise.**

## Objectif

UI-ITEM01 transforme le tooltip d'objet en projection structurée et passive.

Le tooltip doit pouvoir afficher :

- identité de l'objet ;
- type ;
- description ;
- quantité ;
- poids unitaire et poids total d'une pile ;
- slots d'équipement compatibles ;
- capacités intrinsèques connues ;
- bonus de statistiques ;
- résistances ;
- comparaison avec l'équipement actuellement porté par le personnage sélectionné.

Il ne possède aucune autorité gameplay et ne déplace aucun item.

## Asset réutilisé

Le projet possède déjà :

~~~text
Content/GrimrockPrototype/Blueprints/UI/Inventory/WBP_ItemTooltip
~~~

UI-ITEM01 ne crée pas un second tooltip.

Le WBP existant doit être migré vers le nouveau read model après validation C++.

## Read model

`UGridInventorySlotWidget::GetTooltipView()` retourne :

~~~text
FGridItemTooltipView
├── identité
├── description / type
├── quantité
├── poids unitaire / total
├── compatible slots
├── bEquippable
├── bReadable
├── bProvidesLight / bLightEnabled
├── bCanAssignToHotbar
├── StatLines[]
└── EquipmentComparisons[]
~~~

Les lignes de statistiques utilisent :

~~~text
FGridItemTooltipStatLine
├── StatId (Name stable pour les icônes)
├── Label
├── ItemValue
├── EquippedValue
├── Delta
├── DeltaState
├── ValueText
└── DeltaText
~~~

Le Blueprint peut donc choisir ses couleurs et sa typographie sans recalculer les valeurs.

Depuis UI-ITEM01-CLEAN01, le read model ne transporte plus de résumés textuels parallèles (`UsageSummary`, `StatSummary`, `ComparisonSummary`). Les tableaux structurés sont l'unique projection visuelle du tooltip. Depuis ARMEMENT-INSPECTION-CLEAN01.2C, l'ancien `GetTooltipText()` du slot est retiré ; Examiner dispose de sa propre présentation native issue du système d'objets.

## Statistiques projetées

UI-ITEM01 utilise uniquement les autorités déjà existantes dans `UGridItemDefinitionAsset`.

Statistiques :

~~~text
StrengthBonus
DexterityBonus
ConstitutionBonus
IntelligenceBonus
WisdomBonus
CharismaBonus
MaxHealthBonus
MaxManaBonus
CarryWeightBonus
ArmorBonus
~~~

Résistances :

~~~text
Physical
Fire
Ice
Lightning
Poison
Holy
Necrotic
Arcane
~~~

Aucune statistique inventée n'est calculée dans l'UI.

## Comparaison d'équipement

Pour chaque slot compatible :

~~~text
item survolé
-> CompatibleEquipmentSlots
-> équipement du SelectedCharacterIndex
-> définition de l'objet équipé
-> delta candidat - équipé
~~~

Exemple :

~~~text
Ceinture
Ancienne ceinture

Force +3      Δ +2
Armure +1     Δ -1
Résistance feu +8  Δ +3
~~~

Un delta positif est `Positive`, un delta négatif `Negative`, zéro `Neutral`.

La couleur reste du ressort du WBP.

Un slot compatible vide reste une référence de comparaison valide : les bonus et résistances du candidat sont alors comparés à zéro et le rendu peut afficher « vide ». Cela permet de voir immédiatement ce que l'équipement apporte dans un emplacement libre.

Si l'objet survolé est déjà l'objet équipé dans ce slot exact, la comparaison avec lui-même est omise.

Le tooltip reste volontairement limité aux informations rapides déjà prévues par UI-ITEM01 : identité, poids, lumière, bonus/résistances et comparaison d'équipement. Il n'affiche pas de fiche de combat détaillée (dégâts, portée, coût en PA, etc.). Ces informations détaillées pourront appartenir au futur écran ouvert par l'action clic droit « Examiner » via `PresentItemExamination`.

## État d'utilisation

Le read model expose uniquement des capacités dérivées des autorités existantes :

- équipable ;
- lisible ;
- assignable à la hotbar depuis l'inventaire ;
- source de lumière allumée / éteinte.

La règle `Readable` est désormais partagée avec `UGridItemContextActionLibrary::IsItemReadable()` afin que le tooltip et le menu contextuel ne maintiennent pas deux définitions différentes d'un objet lisible.

Les usages dépendant d'une cible monde, par exemple clé/serrure ou gemme/réceptacle, restent résolus par le système d'actions contextuelles et ne sont pas inventés par le tooltip.

## Présentation actuelle

`GetTooltipView()` alimente le WBP_ItemTooltip via sa présentation native. L'ancien résumé textuel du slot n'a plus de consommateur ; les trois nœuds inactifs du WBP_InventorySlot ont été retirés et validés en PIE puis par le contrôle Blueprint natif. Le getter homonyme du portrait HUD est indépendant et conservé.

Aucun résumé textuel préformaté n'est stocké en parallèle dans le read model.

## Automation

Filtre :

~~~text
Grimrock.UI.Item01
~~~

Tests :

~~~text
Grimrock.UI.Item01.TooltipProjection
Grimrock.UI.Item01.EquipmentComparison
~~~

Ils vérifient :

- identité / type / description ;
- quantité ;
- poids total d'une pile ;
- état équipable ;
- état lisible partagé ;
- projection des stats ;
- comparaison avec zéro quand le slot compatible est vide ;
- comparaison d'un Belt avec l'objet équipé ;
- delta positif et négatif ;
- résumé de comparaison.

## Passe UMG après validation

Après validation Automation, ouvrir uniquement `WBP_ItemTooltip`.

Le ticket C++ expose déjà toutes les données nécessaires ; le WBP ne doit pas recalculer les bonus ou les deltas.

La migration visuelle sera faite progressivement dans l'éditeur afin de préserver le tooltip existant.


## Validation Automation reçue

Validation locale du 21 septembre 2026 :

~~~text
Filter                 : Grimrock.UI.Item01
Succeeded              : 2
Succeeded with warnings: 0
Failed                 : 0
Not run                : 0
Process exit code       : 0
~~~

Le read model tooltip et la comparaison d'équipement sont donc validés côté C++.

La migration visuelle vers `GetTooltipView()` est réalisée d’après le retour utilisateur et les captures du 22 septembre 2026. Le travail restant est le polish visuel, notamment le branchement des icônes.


## UI-ITEM01-ICON01 — Identifiants stables des statistiques

Date : **22 septembre 2026**. Validation UE de cette extension : **à exécuter localement**.
Les validations antérieures ne valident pas cette modification.

`FGridItemTooltipStatLine::StatId` est un `FName` exposé en `BlueprintReadOnly`,
initialisé à `NAME_None`. `AddTooltipStatLine` le renseigne pour les statistiques
simples et les comparaisons (slot vide, occupé et statistique présente seulement
sur l'objet porté). Le filtrage des valeurs nulles et le calcul des deltas restent inchangés.

| StatId exact | Statistique | Texture existante suggérée (nom d'asset) |
|---|---|---|
| `Strength` | Force | `T_Attribute_Strength` |
| `Dexterity` | Dextérité | `T_Attribute_Dexterity` |
| `Constitution` | Constitution | `T_Attribute_Constitution` |
| `Intelligence` | Intelligence | `T_Attribute_Intelligence` |
| `Wisdom` | Sagesse | `T_Attribute_Wisdom` |
| `Charisma` | Charisme | `T_Attribute_Charisma` |
| `MaxHealth` | PV max | `T_PV` |
| `MaxMana` | Mana max | `T_Mana` |
| `CarryWeight` | Charge max | `T_Weight` (réutilisation possible) |
| `Armor` | Armure physique | À choisir dans Unreal |
| `PhysicalResistance` | Résistance physique | À choisir dans Unreal |
| `FireResistance` | Résistance feu | `T_Resistance_Fire` |
| `IceResistance` | Résistance glace | `T_Resistance_Ice` |
| `LightningResistance` | Résistance foudre | `T_Resistance_Lightning` |
| `PoisonResistance` | Résistance poison | `T_Resistance_Poison` |
| `HolyResistance` | Résistance sacrée | `T_Resistance_Holy` |
| `NecroticResistance` | Résistance nécrotique | `T_Resistance_Necrotic` |
| `ArcaneResistance` | Résistance arcanique | `T_Resistance_Arcane` |

Les six textures d'attributs existent sous
`Content/GrimrockPrototype/UI/Portraits/Attributes/`. Les textures PV, Mana, poids
et résistances listées existent sous `Content/GrimrockPrototype/Blueprints/UI/Icons/`.
Leur rendu à petite taille reste à vérifier dans Unreal.

### Branchement UMG manuel après compilation et validation

1. Fermer Unreal, récupérer `master`, reconstruire l'éditeur UE 5.5.4 puis rouvrir le projet.
2. Dans `WBP_ItemTooltipStatLine`, rafraîchir le nœud `Break Grid Item Tooltip Stat Line`
   si la sortie `Stat Id` n'apparaît pas ; vérifier les connexions existantes après rafraîchissement.
3. Ajouter une variable Blueprint `StatIcons` de type Map : clé **Name**, valeur
   **Texture2D Object Reference**, non exposée à l'instanciation. Renseigner les entrées
   dans les valeurs par défaut du widget. Commencer par `Strength`.
4. Utiliser `StatLineData.StatId` comme clé du `Find` de cette Map. Ne pas utiliser `Label`.
5. Si la clé est trouvée et la texture valide, appeler `Set Brush from Texture`
   sur `Image_StatIcon`, `Match Size = false`, puis afficher l'image.
   Sinon, appliquer `Hidden` à l'image pour préserver son emplacement et éviter un rectangle blanc.
6. Exécuter ce branchement dans le chemin commun de construction, avant le `Branch`
   existant sur `bHasComparison` : les lignes sans delta ont aussi besoin d'une icône.

Widget existant : **Image**, nom `Image_StatIcon`, `Is Variable = oui`, parent direct
`SizeBox_StatIcon`. Chemin : `SizeBox_StatLineRoot / Border_StatLine /
HorizontalBox_StatLine / SizeBox_StatIcon / Image_StatIcon`.
Conserver le dimensionnement existant pendant la première vérification.

Aucune texture n'est chargée par le C++ pour ces statistiques. Aucun `.uasset` n'est modifié
par ce ticket. Toutes les propriétés et API existantes restent disponibles.

### Vérification

Le filtre `Grimrock.UI.Item01` inclut désormais **5 tests**, dont
`Grimrock.UI.Item01.Icon01.StatIdentifiers` ajouté pour les 18 identifiants,
leur association aux bonnes valeurs, la comparaison contre un slot vide et les
pertes de statistiques présentes uniquement sur l'objet porté.
Les recherches des lignes dans les tests existants utilisent désormais `StatId`.

Commande locale (depuis le dépôt, Unreal fermé ; compilation de l'éditeur incluse) :

```powershell
.\Scripts\ValidateUE.ps1 -EngineRoot D:\UE_5.5 -AutomationFilter "Grimrock.UI.Item01"
```

Aucun succès de compilation ou d'Automation UE n'est revendiqué avant réception de la sortie locale.
