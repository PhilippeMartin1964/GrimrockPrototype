# ITEM-EXAMINATION-UI01 — Harmonisation de la fiche Examiner

Décision du 2 décembre 2026 : l’aperçu 3D reste à gauche, **un seul panneau de détails à droite**. Ordre : identité, description unique, informations générales, actions associées, puis caractéristiques existantes. Aucun panneau de caractéristiques à gauche. Aucune modification du gameplay, des faits de caractéristiques, de la 3D, du registre ou des sauvegardes.

## UI01.1 — préparation native et source de localisation

- Projection d'action canonique intacte. Examiner seul supprime les doublons exacts entre nom/description d'objet et d'action. Les noms spécialisés et descriptions distinctes restent.
- Coût et lignes de données d'action : séparateur localisé, sans deuxième deux-points sur un libellé déjà ponctué.
- Quantité physique visible même à 1 ; poids total uniquement pour une pile. Poids unitaire du registre.
- Bindings supplémentaires optionnels jusqu'au Designer : `Image_ItemIcon`, `Text_ItemType`, `HorizontalBox_TotalWeight`, `Text_TotalWeight`, `Text_NoActions`. L'icône provient de `View.Item.ItemIcon`, sans nouvelle résolution. Le type réutilise la classification et le vocabulaire de l'inventaire.
- Nouvelles clés dans UI.csv et traductions proposées dans le script anglais. **Aucune nouvelle clé lue avant matérialisation de ST_UI.** Les titres provisoires des actions compactes utilisent les clés existantes (ATTAQUE / Action) ; le lot suivant les remplacera par les titres fonctionnels localisés.
- Tests adaptés : données physiques, doublons, coût, séparateurs, quantité, poids total, PIE.

## Porte native — avant UI01.2

UE fermé, checkout propre et synchronisé :

~~~powershell
cd D:\Development\GrimrockPrototype
git status --short
git pull --ff-only origin master
& "D:\UE_5.5\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" ".\GrimrockPrototype.uproject" -run=UIStringTableAuthoring -unattended -nop4 -nosplash -nullrhi
if ($LASTEXITCODE -ne 0) { throw "Echec materialisation ST_UI : $LASTEXITCODE" }
~~~

Confirmer code 0 et les dix clés dans `/Game/Localization/StringTables/ST_UI`. Pas de WBP avant cette preuve. Sauvegarder et versionner la table native. Gather/export/import/compile du target Game reste requis.

| Clé | FR | EN |
| --- | --- | --- |
| `Item.Examination.GeneralInformation` | Informations générales | General information |
| `Item.Examination.TypeLabel` | Type : | Type: |
| `Item.Examination.WeightLabel` | Poids unitaire (kg) : | Unit weight (kg): |
| `Item.Examination.QuantityLabel` | Quantité : | Quantity: |
| `Item.Examination.TotalWeightLabel` | Poids total (kg) : | Total weight (kg): |
| `Item.Examination.NoActions` | Aucune action associée. | No bound actions. |
| `Item.Examination.Action.Name.Melee` | Attaque de mêlée | Melee attack |
| `Item.Examination.Action.Name.Ranged` | Attaque à distance | Ranged attack |
| `Item.Examination.Action.Name.Use` | Utiliser | Use |
| `Item.Examination.Action.Name.Generic` | Action | Action |

## UI01.2 — matérialisation native

Le propriétaire a exécuté le commandlet avec `Changed=true`, code de sortie 0, aucun avertissement ni erreur, et publié uniquement `ST_UI.uasset` au commit [f4f9b2d8](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/f4f9b2d8a35e7c7f4aa061e60ea89a78489d8f4e). Les modifications locales du WBP et de L_Dungeon sont exclues de ce commit.

## UI01.3 — intitulés fonctionnels

Le présent lot remplace les titres génériques provisoires par les quatre clés ST_UI matérialisées. Un nom d'action authoré distinct du nom d'objet demeure prioritaire. En l'absence de titre distinct, le type mécanique résolu choisit Attaque de mêlée ou Attaque à distance ; un QuickItem avec profil Effect choisit Utiliser ; les autres cas restent Action. Aucune action, icône, condition, ni définition de gameplay n'est ajoutée ou modifiée. Les tests couvrent les quatre cas et la conservation du texte spécialisé. Le smoke de localisation vérifie les dix nouvelles clés dans les deux cultures.

## UI01.4 — disposition UMG après la porte

Modifier les WBP existants dans `/Game/GrimrockPrototype/Blueprints/UI/Inventory/`. Aucun nouveau WBP ni Event Graph. `WBP_ItemExamination` (parent `UGridItemExaminationWidget`) : conserver les bindings existants. Déplacer le nom et le badge niveau dans l'identité à droite, sans copie. L'en-tête Examiner et Fermer restent. Le panneau droit défilant contient :

~~~text
ScrollBox_Details
  VerticalBox_Details
    Text_DescriptionTitle (UI.Section.Description)
    HorizontalBox_ItemIdentity
      Image_ItemIcon (UImage, Is Variable, 84 x 84 via SizeBox)
      VerticalBox_ItemIdentity
        Text_ItemName (existant, déplacer)
        HorizontalBox_ItemType
          Text_ItemTypeLabel (ST_UI Item.Examination.TypeLabel)
          Text_ItemType (UTextBlock, Is Variable)
        Border_LevelBadge
          Text_ItemLevel (existants, déplacer)
    Text_Description (existant, texte enveloppé)
    Separator_Identity
    Text_GeneralInformationTitle (ST_UI Item.Examination.GeneralInformation)
    HorizontalBox_Weight
      Text_WeightLabel (ST_UI Item.Examination.WeightLabel)
      Text_Weight (existant)
    HorizontalBox_Quantity
      Text_QuantityLabel (ST_UI Item.Examination.QuantityLabel)
      Text_Quantity (existant)
    HorizontalBox_TotalWeight (HorizontalBox, Is Variable)
      Text_TotalWeightLabel (ST_UI Item.Examination.TotalWeightLabel)
      Text_TotalWeight (UTextBlock, Is Variable)
    Separator_Actions
    Section_Actions (existant)
      Text_ActionsTitle (ST_UI Item.Examination.Actions)
      VerticalBox_Actions (existant)
      Text_NoActions (UTextBlock, Is Variable, ST_UI Item.Examination.NoActions)
    Section_Stats (existant, INCHANGÉ, après les actions)
      Text_StatsTitle
      VerticalBox_Stats
~~~

Conserver zone 3D, contrôles de navigation et styles du Designer. Stat rows inchangées. Les labels statiques ne sont pas réécrits par C++. Les poids restent numériques, unité dans le label. Niveau déjà formaté dynamiquement. Icône avec brush dynamique, tint blanc, pas d'asset fixe. Le C++ change seulement la visibilité de Text_NoActions.

`WBP_ItemExaminationAction` : conserver les sept bindings. Image_ActionIcon à gauche de Text_ActionName et Text_ActionCost ; en dessous Text_ActionDescription, Text_ActionUsage, Text_ActionEffects, Text_ActionConditions. Pas de titre d'objet répété, ni de champ vide. Les descriptions propres à l'action restent. Ne pas doubler le label de coût dans le Designer.

## Recette finale ouverte

UI01.1 : statuts Windows exacts et PIE agent validés au SHA 6a22cb18. UI01.2 : ST_UI matérialisée et publiée. UI01.3 : validation Windows du lot de titres. UI01.4 : authoring natif WBP. UI01.5 : traduction FR/EN, PIE et Shipping. La compilation des ressources de localisation et leur publication restent requises ; le smoke renforcé vérifie les dix nouvelles clés. Utiliser `Scripts/Localization/ApplyEnglishSmokeTranslations.ps1 -EngineRoot D:/UE_5.5` (chaîne native complète, sorties conservées), UE fermé, puis contrôler les fichiers générés avant indexation sélective. Le propriétaire a validé visuellement l'interface et décidé de ne pas ajouter de clé `Niveau :` ; aucune nouvelle retouche esthétique n'est requise pour ce lot. Tester épée N1/N5, bouclier passif, orbe, torche, potion, huile, pierre, munitions, clé et livre (si examinables avec mesh authoré). Vérifier ordre, quantité 1/pile, icônes exactes, absence de doublons et de fausses actions, restauration modale et navigation 3D. Aucune modification binaire hors UE.

Références : [contrat WBP](../../UI_UMG_PRESENTATION_CONTRACT.md), [workflow localisation](../../UI_WBP_LOCALIZATION_WORKFLOW.md), [authoring Examiner](ARMEMENT_INSPECTION02_5_WBP_AUTHORING.md).

## Clôture du périmètre visuel — 03.12.2026

**Décision du propriétaire :** visualisation des objets en jeu acceptée ; traduction anglaise générale reportée. UI01 est clos pour son périmètre de présentation. La recette finale FR/EN exhaustive et le nouveau cook/Shipping du périmètre natif ne sont pas déclarés réalisés : les ressources de localisation restantes et leurs preuves sont à reprendre lors du chantier de traduction, sans rouvrir la disposition de la fiche acceptée.

- Authoring natif publié : [e7ddf899](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/e7ddf89987ad555331a5fb9cd4f6526d10fdb152), puis [72ecc8f7](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/72ecc8f74b5dcf68089144155409b66f772de923), dont WBP_ItemExamination et les ajustements natifs de L_Dungeon et DA_GridLevel_00.
- Les deux SHA natifs présentaient un échec LocalAuto sur Grimrock.Monsters.MON12.9.ActionRollover ([#256](https://github.com/PhilippeMartin1964/GrimrockPrototype/issues/256), [#257](https://github.com/PhilippeMartin1964/GrimrockPrototype/issues/257)). Le format de coût localisé utilise un tiret simple ; l'ancienne assertion attendait un tiret cadratin. [a7372441](https://github.com/PhilippeMartin1964/GrimrockPrototype/commit/a7372441490c93a873d12606640462194ae477c5) aligne exclusivement cette assertion sur le format existant. Aucun texte joueur ni comportement modifié.
- Statuts observés sur le SHA exact `a7372441490c93a873d12606640462194ae477c5` le 03.12.2026 : UE5.5.4/SilentTask SUCCESS et UE5.5.4/LocalAuto SUCCESS. Aucun statut InspectionGPU/InspectionPIE distinct n'a été observé sur ce SHA ; ne pas assimiler la réussite LocalAuto à une nouvelle recette GPU, PIE ou à un cook de ce SHA. La recette visuelle est l'acceptation du propriétaire, pas une liste de cas automatisés reconstituée.
- Les dispositions et le contrat de bindings ci-dessus sont conservés comme historique et référence. La section « Recette finale ouverte » décrit les opérations prévues avant la décision de report ; elle ne constitue plus une porte bloquante pour la reprise artistique.

**Suite autorisée :** [ARMEMENT-INSPECTION02.3B — ARM014](ARM014_Epee_Droite.md), selon le [plan](ARMEMENT_INSPECTION02_PLAN_IMPLEMENTATION.md). Relever les slots et le matériau natif avant toute modification, ne pas réintroduire les essais globaux retirés, puis démontrer une progression localisée sur le mesh de référence. Aucun changement mécanique ni nouveau chantier UI.
