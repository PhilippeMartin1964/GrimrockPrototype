# ARMEMENT-INSPECTION02.5 — Contrat d'authoring du WBP joueur

## Préconditions et portes

- 02.5A `f7773143`, 02.5B.1 `2f573988`, route 02.5B.3 `d778ec76` : les deux statuts Windows success (Editor + Shipping + Grimrock).
- Le présent lot complète les faits non-ARM (bonus et résistances), la réserve magique sous forme restante/maximale et les actions réellement résolues, sans déclencher d'action. Les actions détaillées reprennent leur DisplayName et coûts nominaux ; les compactes exposent leur catégorie et coût d'attaque connu seulement, pas de nom technique ni permission d'exécuter. Les prérequis détaillés, réactions et effets conditionnels ne sont pas encore projetés ; ils restent un approfondissement après la recette de base.
- Le CSV est préparé, mais ST_UI et traduction Game ne sont PAS matérialisés. Aucun nouveau libellé dynamique n'est lu par C++ avant matérialisation. Il faut valider le SHA de ce lot et franchir la porte ST_UI avant de créer le WBP. Ne jamais fabriquer un .uasset hors UE.

## Étape native 1 — localisation

Dans le checkout propre, synchronisé sur master, fermer UE. Utiliser le commandlet existant :

~~~powershell
cd D:\Development\GrimrockPrototype
& "D:\UE_5.5\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Development\GrimrockPrototype\GrimrockPrototype.uproject" -run=UIStringTableAuthoring -unattended -nop4 -nosplash -nullrhi
if ($LASTEXITCODE -ne 0) { throw "Echec materialisation ST_UI : $LASTEXITCODE" }
~~~

Vérifier code 0, log de matérialisation et les 12 clés suivantes dans `/Game/Localization/StringTables/ST_UI` ouvert dans UE. Le tableau contient les traductions EN proposées à importer dans Game.po, non encore appliquées. Ne commencer le Designer qu'après preuve.

| Clé | FR | EN |
|---|---|---|
| Item.Examination.Title | Examiner | Examine |
| Item.Examination.PreviewUnavailable | Aperçu 3D indisponible | 3D preview unavailable |
| Item.Examination.View.Front | Face | Front |
| Item.Examination.View.Side | Profil | Side |
| Item.Examination.View.Back | Dos | Back |
| Item.Examination.View.Reset | Recentrer | Reset view |
| Item.Examination.ControlsHint | Glisser gauche : tourner · glisser droit ou milieu : déplacer · molette : zoom | Left drag: rotate · right or middle drag: pan · wheel: zoom |
| Item.Examination.Weight | Poids unitaire (kg) | Unit weight (kg) |
| Item.Examination.Quantity | Quantité | Quantity |
| Item.Examination.Stats | Caractéristiques | Item attributes |
| Item.Examination.Actions | Actions associées | Bound actions |
| Item.Examination.Close | Fermer | Close |

Réutiliser `UI.Section.Description` pour le titre de description et `Navigation.Back` si nécessaire. Les noms/descriptions d'objet viennent du registre ; les valeurs dynamiques et niveaux sont alimentés en C++.

## Étape native 2 — Designer

Créer **un seul** WBP : `/Game/GrimrockPrototype/Blueprints/UI/Inventory/WBP_ItemExamination` (parent **GridItemExaminationWidget**). Class Defaults : Is Focusable, StatRowWidgetClass = `WBP_ItemTooltipNativeLine` existant (vérifier ses deux TextBlocks Text_Label et Text_Value). Aucun Event Graph nécessaire. Conserver les éléments suivants exactement nommés et Is Variable pour les liaisons natives :

~~~text
Overlay_Root
  Border_ModalBackdrop
  Border_ExaminationFrame
    VerticalBox_Content
      HorizontalBox_Header
        Text_Title
        Text_ItemName
        Border_LevelBadge
          Text_ItemLevel
        Button_Close
          Text_Close
      HorizontalBox_Main
        VerticalBox_Preview
          SizeBox_Preview
            Overlay_Viewport
              Border_Black
              Image_RenderTarget
              Image_FallbackIcon
              Text_PreviewUnavailable
          HorizontalBox_ViewControls
            Button_Front
              Text_Front
            Button_Profile
              Text_Profile
            Button_Back
              Text_Back
            Button_Reset
              Text_Reset
          Text_ControlsHint
        ScrollBox_Details
          VerticalBox_Details
            Text_DescriptionTitle
            Text_Description
            HorizontalBox_Weight
              Text_WeightLabel
              Text_Weight
            HorizontalBox_Quantity
              Text_QuantityLabel
              Text_Quantity
            Section_Stats
              Text_StatsTitle
              VerticalBox_Stats
            Section_Actions
              Text_ActionsTitle
              VerticalBox_Actions
~~~

Section_Stats et Section_Actions sont des VerticalBox ; Border_LevelBadge un Border ; Image_* des Image ; Button_* des Button ; Text_* des TextBlock. VerticalBox_Stats et VerticalBox_Actions sont vides au Designer. Tous les noms déclarés dans GridItemExaminationWidget.h sont obligatoires en pratique (HasDesignerContract). Les autres noms sont libres. Les TextBlock statiques réfèrent directement aux clés du tableau ; pas de liaison de texte dans le Graph. Les valeurs Text_ItemName, Text_ItemLevel, Text_Description, Text_Weight, Text_Quantity restent dynamiques. Les styles/marges/polices restent au Designer.

Proposition de disposition : cadre centré, fenêtre couvrant environ 75–85 % de l'écran, viewport carré, noir pur, image blanche opaque (pas de tint noir), brush sans asset fixe. Root plein écran : backdrop hit-testable, contenu visible/self-hit-test invisible selon besoin ; les images peuvent être hit-test invisible (le parent gère la souris). Le fond et le cadre sont distincts. Ne pas étirer le RT carré. Pas de nouveau matériau UI avant preuve de nécessité : affectation directe du RT existante, rendu/alpha/gamma à vérifier.

## Étape native 3 — raccordement et recette

Dans `/Game/GrimrockPrototype/Blueprints/Runtime/BP_GrimrockPartyPawn`, Class Defaults > Inventory | UI > Item Examination Widget Class = WBP_ItemExamination. Sauvegarder, compiler. Ne pas remplacer les deux WBP d'inventaire et ne pas retirer PresentItemExamination avant validation du nouveau chemin. Vérifier PIE : clic droit sac et main équipée, épée N5, bouclier réserve, clé/pierre/livre N0, fermeture Escape/X, rotation/zoom/pan, aucune commande de mouvement/attaque, pas de perte du curseur, fond noir et lumière PBR, retour au même inventaire, action Lire inchangée. Tester changement carte et combat, fallback sans mesh, plusieurs ouvertures/fermetures. Puis Shipping, cultures fr/en et cook. Ne pas déclarer recette achevée sans ces preuves.

Le rendu et les effets animés dans GamePreview nécessitent une vérification GPU ; l'agent NullRHI ne peut pas les établir. Aucun changement de gameplay, sauvegarde ou progression N1–N20.


## Diagnostic première ouverture

La capture du 28.11 confirme les douze clés ST_UI présentes localement. Le propriétaire a choisi le dossier Inventory. En cas de texte bleu Print String, l'ancien événement PresentItemExamination est encore appelé comme repli ; ne pas modifier le Graph avant diagnostic. Filtrer Output Log sur `[ItemExamination]` : contexte, classe pawn non assignée, source physique, CreateWidget, BindWidget/StatRowWidgetClass, ligne Text_Label/Text_Value ou présentation/viewport. Le succès donne `Opened Class=...`. Le repli est conservé jusqu'à validation de la route native. La hiérarchie doit placer ScrollBox_Details directement sous HorizontalBox_Main et Text_ControlsHint sous VerticalBox_Preview (voisin de HorizontalBox_ViewControls). Ces corrections de disposition sont distinctes du diagnostic d'ouverture. Aucun asset natif modifié par ce lot.


## Recette PIE — premier affichage et correction éclairage

Le propriétaire a confirmé l'ouverture après affectation de StatRowWidgetClass à WBP_ItemTooltipNativeLine. Les statistiques et actions sont visibles ; l'épée longue N1 est presque noire sur fond noir. Hypothèse : scène GamePreview vide sans environnement spéculaire, sources directionnelles faibles. Le runtime utilise désormais DaylightAmbientCubemap (référence native, sans mesh de ciel), met à jour les captures de scène à la première demande et utilise deux sources directionnelles suivant la caméra (12/6 lux nominaux), exposition manuelle +1. Aucun changement de mesh, matériau, WBP ou lumière du donjon. Test structurel : disponibilité de la cubemap ; la preuve de rendu et du cook effectif reste distincte de la compilation Shipping/NullRHI. Si le rendu reste trop sombre, vérifier l'exposition et le chemin de capture avant tout changement PBR. La capture indique également une surface rectangulaire et un badge blanc : réglages Designer à traiter après éclairage.


### Éclairage V2 — échec visuel du premier correctif

Le propriétaire ne constate aucune amélioration avec le SHA 3278c29c, dont les deux validations Windows sont success. DefaultEngine.ini active Lumen GI et réflexions globalement. Hypothèse à vérifier : une capture ponctuelle d'un monde GamePreview vide ne bénéficie pas du même pipeline que l'atelier. V2 retire la configuration de SkyLight capturé et la remplace par AmbientCubemap directement dans le post-process, désactive GI et réflexions Lumen localement pour cette caméra seulement, conserve les deux sources et l'exposition. Aucun réglage global ni asset joueur modifié. Un test NullRHI vérifie la configuration exacte, pas sa luminosité. Un seul readback par présentation en Development (absent Shipping, jamais dans la boucle de rotation) écrit `[ItemExamination] StudioCaptureV2` avec RGB et alpha ; si le résultat reste noir, cette mesure distingue la capture de la composition UMG et confirme le chargement du nouveau binaire. Ne pas augmenter de nouveau les intensités sans preuve GPU. Supprimer ce diagnostic temporaire après recette.


### Éclairage V3 — essai avec état de rendu persistant

Au SHA `486d1de4`, V3 conserve un état de rendu entre les captures, amorce deux captures et ajoute une source frontale. Le test `Game.UI.Items.Inspection.StudioLightingGPU` est introduit pour mesurer l'épée longue N1 sur le vrai RHI. Le passage suivant invalide l'hypothèse d'un défaut lié à l'état de rendu persistant.

### ARMEMENT-INSPECTION02.5B.6 — Studio et composition GPU

Sur DX12 et Radeon RX 9070 XT, V3 rend 1 048 576 pixels noirs, alpha 255, au premier examen de l'épée longue N1. Les sorties couleur de base et normales restent noires même en changeant le format du Render Target et en forçant une recréation de l'état de rendu pendant la compilation. UE 5.5.4 écarte la primitive dans `UStaticMeshComponent::CreateSceneProxy` tant que `IsCompiling()` est vrai. L'atelier dessine sa scène continuellement et récupère naturellement le maillage après compilation. L'examen ponctuel doit attendre les ressources visuelles, y compris la préparation des PSO du composant, puis capturer à nouveau. Le widget programme une reprise sur le monde propriétaire et l'annule à la fermeture.

Un second défaut se trouve dans le WBP local. `Image_RenderTarget.ColorAndOpacity` vaut initialement `(0,026 ; 0,026 ; 0,026 ; 1)` en linéaire. Cette teinte atténue la texture même lorsque ses pixels sont éclairés. Dans le Designer, régler **Color and Opacity** de **Image_RenderTarget** sur blanc opaque `(1, 1, 1, 1)` et conserver le tint du brush blanc. Utiliser une zone d'image carrée pour respecter les proportions. Le C++ fournit la texture dynamique au widget.

Le monde `GamePreview` charge le HDR `DaylightAmbientCubemap` dans un Sky Light mobile filtré, comme le fait `FAdvancedPreviewScene` avec l'environnement de son profil. Ombres et reflets utilisent les matériaux PBR de l'objet. Deux sources directionnelles disposées autour de la caméra complètent l'environnement. L'exposition manuelle, la suppression du bloom et le plan proche de 0,1 cm sont propres à la capture. Aucun décor visible ne remplit le fond. `SCS_FinalToneCurveHDR` fournit le signal linéaire après courbe de tonalité à une cible `RTF_RGBA8_SRGB`. Slate échantillonne cette texture et applique la correction d'affichage. Le test exige un alpha à 255 sur toute l'image et des coins noirs. La capture est effectuée à la demande, sans historique temporel.

Pour rejouer la vérification sur GPU, exécuter `Scripts/ValidateUE.ps1 -EngineRoot D:/UE_5.5 -AutomationFilter Game.UI.Items.Inspection.StudioLightingGPU -UseRHI`. Le test conserve les seuils de lisibilité de V3, attend la première image effective et vérifie l'ouverture, la rotation, le zoom, la face opposée et le déplacement.

La recette DX12 du 28 novembre 2026 ouvre l'épée longue N1 depuis l'action d'inventaire dans `L_Dungeon` en PIE. Sur les pixels utiles, la moyenne du canal RVB maximal est de 89,12/255 dans la cible et de 89,64/255 dans le viewport après rééchantillonnage. Le noir mesuré est `(0, 0, 0)`. Les captures de l'examen, de la source et du zoom, ainsi que l'original du WBP, sont conservés localement dans `Saved/Automation/InspectionStudio/`. La propriété du WBP a été corrigée dans Unreal sur le fichier local. Ce WBP et l'affectation du pawn restent des changements locaux.

### ARMEMENT-INSPECTION02.5B.6B — Parité de rendu et simulation

La comparaison DX12 utilise le même objet physique résolu, la même orientation et la même distance normalisée dans les deux scènes. Les cinq meshes ont chacun un seul LOD, un MinLOD de 0 et un proxy raster sans Nanite. Les nombres ci-dessous sont ceux des ressources de LOD soumises aux deux moteurs de rendu, avant culling et clipping.

| Objet | Triangles LOD0 | Sections | Effet d'inspection canonique |
| --- | ---: | ---: | --- |
| Épée longue N1 | 30 821 | 1 | — |
| Égide sacrée N1 | 29 233 | 1 | — |
| Orbe arcanique N1 | 30 250 | 1 | — |
| Torche allumée | 988 | 1 | `NS_Flame_8_Torch`, quatre émetteurs CPU |
| Potion de soin | 73 729 | 3 | `NS_LiquideSparkle`, émetteur GPU, verre et liquide |

L'ancien cadrage étirait la texture carrée dans la zone rectangulaire du WBP. À cadrage égal, les comparaisons GPU montrent les mêmes silhouettes et ouvertures du modèle. Aucune disparition de triangles liée à un changement de LOD ou à Nanite n'a été reproduite sur ces cas. La capture produit désormais jusqu'à 2048 × 2048 pixels en carré. En UMG, elle suit le ratio de la surface du Designer et conserve le cadrage sur l'axe court, sans modifier le WBP. Les mipmaps de la cible, filtrées en trilinéaire, servent au rééchantillonnage Slate. Le mesh et l'ornement demandent le LOD0 disponible et les mips via leurs seules propriétés de composant. La sélection du proxy Nanite reste celle d'Unreal.

Le ticker du widget alimente un seul tick du monde privé par frame et transmet le delta de l'application. Le monde est retiré du tick normal de `UGameEngine`, ce qui couvre le mode autonome et Shipping. La première image attend toujours la préparation des assets. Le `SceneCapture2D` conserve l'historique d'antialiasing, sans flou de mouvement, et la projection garde le plan proche à 0,1 cm. L'exposition est ajustée pour le rendu temporel. Le ciel HDR filtré et les deux directions du studio sont conservés. Le bloom est actif quand l'objet présente un effet. Les événements souris changent uniquement l'orbite. La fermeture retire le ticker, les composants, le monde et sa cible.

Les Niagara Systems sont instanciés par `UGridItemVisualEffectsComponent`, avec son activation canonique et l'état réel de la torche. Le studio désactive la mise à l'échelle des effets sur ses propres Niagara Components, puisque son monde ne possède pas de joueur pour le culling à distance. Le warm-up reste celui de l'asset. Les deux systèmes mesurés ont un warm-up nul et passent de 0,15 à 0,65 s entre les prises fixes. Le catalogue ne définit aucun Niagara d'inspection au repos pour les bâtons ou les orbes.

En PIE dans le même donjon et avec l'inventaire affiché, `stat unit` donne une médiane GPU de 7,39 ms avant ouverture, 10,12 ms pendant l'examen de la torche et 5,99 ms après fermeture, sur 72 échantillons par phase. Ces mesures incluent tout le viewport. La cible UMG mesurée est de 2048 × 1227. Le contexte du monde de prévisualisation disparaît à la fermeture. Les captures comparatives et temporelles sont sous `Saved/Automation/InspectionParity/`. Les tests `Game.UI.Items.Inspection.StudioLightingGPU` et `Game.UI.Items.Inspection.StudioEffectsGPU` s'exécutent avec `-UseRHI`.


### Reprise après interruption de Codex — parité du studio

Le propriétaire a publié le travail local et les sept assets (WBP, pawn, ST_UI, mesh et textures de l'épée droite) au SHA `f89eb717`. Les résultats DX12 antérieurs sont des preuves locales de cette candidate, pas encore une validation du SHA final. Le rapport exporté du 28.11.2026 confirme ParityEvidence et StudioEffectsGPU success ; StudioLightingGPU échoue uniquement sur le seuil FOV <= 3 degrés (deux entrées de zoom bornées insuffisantes). Le correctif ajoute une troisième entrée sans modifier le moteur ni le seuil et vérifie la taille complète des pixels de détail. La résidence des mips de l'épée longue et de la torche reste partielle à la frame 40 : la demande de streaming n'est pas une preuve de résidence complète. L'agent Windows déclenche désormais un passage RHI ciblé des trois tests avant LocalAuto success pour les commits d'inspection. PIEEvidence et l'examen dans le package Shipping restent des portes séparées ; aucune validation artistique n'est présumée. Le WBP et les assets artistiques publiés sont préservés. Les traductions anglaises Game restent à contrôler.


### Recette automatique GPU : incident d'infrastructure

Le SHA `f1155fe7` a atteint le passage RHI de l'agent mais échoue avant rapport (issue #246, code UE 3, fatal/assertion). Les preuves Codex antérieures ne permettent pas d'attribuer ce crash à un défaut du studio. Le correctif de validation sépare les trois processus RHI et améliore le diagnostic filtré, sans modifier le code de rendu, les assets ou les assertions. Le jalon reste ouvert jusqu'au succès effectif des trois portes GPU et de la recette finale.


### Résidence complète des textures du studio (après 7c962a68)

Le relevé DX12 de la candidate précédente montrait des mipmaps encore partielles à la frame 40 malgré `bForceMipStreaming`. En `GamePreview`, le mesh et l'ornement utilisent désormais `SetTextureForceResidentFlag(true)` après leur affectation effective. La contrainte est limitée aux composants de l'objet examiné et retirée sur les deux composants avant la suppression de leurs meshes lors de Clear/Close. Le rendu reste continu pendant le chargement : l'objet peut apparaître immédiatement avec les mips disponibles et les captures suivantes gagnent en définition au fur et à mesure du streaming, sans bloquer l'interface. Les tests GPU attendent séparément la résidence de toutes les mipmaps 2D effectivement disponibles dans le build et échouent après 90 s si elles n'arrivent pas. Aucun réglage global de streaming, aucune modification des TextureGroups ou des assets PBR. La définition de référence est celle effectivement disponible dans le cook de la plateforme, pas nécessairement toutes les mipmaps source si le cook en retire. Cette correction doit être validée sur DX12 et dans le package Shipping ; la compilation seule ne prouve pas la résidence des mipmaps.


### Recette PIE automatisée — action Examiner depuis l'inventaire

Le test Game.UI.Items.Inspection.PIEEvidence est exécuté par une quatrième gate Windows indépendante UE5.5.4/InspectionPIE, après les trois contrôles GPU du studio. Il démarre L_Dungeon, crée si nécessaire un personnage humain/guerrier à partir des DataAssets de production, prépare les cinq objets de recette dans son inventaire, ouvre Examiner par l'action contextuelle sur la torche allumée, vérifie le vrai RenderTarget du WBP (ratio non carré et pixels visibles), demande une capture du viewport et contrôle la disparition du monde GamePreview après fermeture. Le scénario utilise un slot dédié dans le UserDir jetable fourni par ValidateUE.ps1 ; il le supprime après la fin de PIE. Le harness contrôle également qu'aucun .sav ne subsiste et que les sauvegardes du checkout réel sont inchangées. Cette gate démontre le parcours PIE avec RHI ; elle ne remplace pas la recette manuelle de présentation ni le cook/exécutable Shipping.

### Correctif de compilation de la recette PIE

Le commit `f7c64ec8` échoue en compilation Editor (issue #247, C2672, ligne 275 de `GridInspectionParityEvidence.cpp`). L'assertion `TestNotNull` reçoit désormais le pointeur natif via `PartyInventoryComponent.Get()` plutôt que le `TObjectPtr`. Aucun changement de comportement, de seuil, d'asset ou de sauvegarde. La validation Windows du correctif et les deux portes RHI restent obligatoires.


### ARMEMENT-INSPECTION02.5B.8A — cook Shipping

Les quatre statuts de `9da08eca` (SilentTask, LocalAuto, InspectionGPU et InspectionPIE) sont success. Le lot ajoute au script de packaging le contrôle de 18 ressources de recette dans le cook Windows, puis le passage ciblé InspectionCook dans l'agent. Le jeu packagé n'est pas lancé par ce contrôle : la recette runtime, la comparaison visuelle et la localisation fr/en restent distinctes. Aucun asset de production ni réglage moteur modifié. Les chemins vérifiés correspondent aux ressources versionnées du dépôt.

### ARMEMENT-INSPECTION02.5B.8B / 9A — recette utilisateur et préparation FR/EN

Le propriétaire valide le 29.11.2026 les sept critères Shipping sur `e6d4be739f4c9d54069334875fb369462d3688d2` : ouverture inventaire, parité visuelle atelier, netteté au zoom, rotation/zoom/pan, flamme de la torche, animation et transparence de la potion, fermeture et retour normal au jeu. Les cinq statuts Windows de ce SHA sont success (SilentTask, LocalAuto, InspectionGPU, InspectionPIE, InspectionCook).

Le script existant ApplyEnglishSmokeTranslations reçoit 63 traductions ciblées : douze libellés Examiner, libellés communs, niveau, coûts, caractéristiques, dégâts, résistances et attributs. Les 53 entrées précédentes sont inchangées et correspondaient aux traductions versionnées. Le commandlet de smoke contrôle en fr/en les douze libellés et cinq clés partagées après compilation des ressources. Le séparateur du conseil souris est conservé sans caractères non ASCII dans le script PowerShell. Aucune nouvelle clé, aucun changement de ST_UI ou WBP, aucune traduction des noms/descriptions métier inventée.

Les PO et locres du dépôt ne sont pas encore régénérés : exécuter localement le pipeline existant `Scripts/Localization/RunLocalizationSmoke.ps1 -EngineRoot D:/UE_5.5 -KeepGeneratedOutputs` après synchronisation, UE fermé et état Git vérifié. Examiner le diff natif, préserver les traductions existantes, valider les références réelles du Designer et les deux cultures en jeu avant publication des projections. La recette FR/EN reste ouverte. Aucun changement de l'agent ni de l'installation moteur.

### Correctif 02.5B.9A.1 — Gather après migration ARM-CLEAN06

Le journal utilisateur du 29.11.2026 confirme la syntaxe PowerShell, le build Editor, ST_UI inchangé et GatherText code 0. Le contrôle du manifeste bloque sur DA_Item_TestNote : depuis ARM-CLEAN06 la définition canonique est dans Items/Definitions et possède des redirections de compatibilité. L'interdiction historique du nom seul est remplacée par celle de l'ancien chemin Items/DA_Item_TestNote ; l'exclusion du sous-arbre Tests et les contrôles des deux Readables de test, des placeholders et des conflits restent inchangés. Le test Automation est aligné. La définition canonique reste collectable, sans modifier ni déplacer d'asset.

Le Gather révèle aussi deux sources divergentes pour GridItemActions / ConsumeNoUsefulEffect. Le refus d'exécution reprend exactement le texte déjà utilisé par le menu contextuel (« Les ressources du personnage sont déjà au maximum. »). Aucun changement de conditions, d'effet ou de quantité. Les PO publiés ne contiennent pas encore cette identité. Relancer le pipeline natif ; l'Export, l'Import, la compilation des locres et le smoke fr/en n'ont pas été atteints dans le journal initial. Les fichiers générés lors de l'échec sont à préserver jusqu'à nouvelle génération réussie ; aucun reset destructif.

### ARMEMENT-INSPECTION02.5B.9A.2 / 9A.3 — ressources natives et recette linguistique

Le pipeline natif relancé le 29.11.2026 termine toutes les étapes (Gather sans conflit, Export, Import, Compile, Runtime Culture Smoke) et produit 89 contrôles PASS, dont les douze libellés Examiner dans les deux cultures. Les huit projections sont publiées au SHA `ef88545e0cef7549ab60157d65c0a1454d196ea5`, SilentTask et LocalAuto success. La comparaison des PO confirme 1794 entrées par langue contre 1269, 116 traductions anglaises renseignées contre 53 et aucune perte de traduction personnalisée. Le propriétaire valide ensuite la recette PIE FR/EN 7/7. À sa demande, la traduction intégrale et toute campagne supplémentaire sont reportées ; préserver ST_UI, les traductions acquises et le workflow de localisation des nouveaux textes sans ouvrir de chantier de traduction générale.

### ARMEMENT-INSPECTION02.5B.9B — retrait du raccord historique

Le propriétaire a contrôlé les deux WBP d'inventaire et la recherche globale Blueprint, supprimé l'ancien événement et validé compilation, Examiner et Lire en PIE (5/5). Seul WBP_InventoryBag a été modifié et publié au SHA `a3ded2889b638fefc701784250f7807c77cd397c`, SilentTask et LocalAuto success.

Le nettoyage C++ retire PresentItemExamination, sa reconstruction textuelle de secours et le helper privé FindRegisteredSlotWidget sans autre appel. Examiner retourne directement le résultat de TryOpenItemExamination : un refus n'est plus annoncé comme un succès et n'entraîne pas de RefreshInventory. Aucun changement de l'identité physique, du widget authoré, de la capture, du repli par icône ou de PresentItemReading. GetTooltipText du slot reste exposé aux Blueprints et couvert par ses tests ; l'absence de consommateurs Blueprint n'est pas établie par le seul retrait de l'événement. Le test RouteIdentity contrôle aussi le retrait de l'événement réfléchi et la conservation de Lire. Le scénario PIEEvidence vérifie le refus sans classe assignée, restaure la classe puis exécute la recette existante. Aucun nouvel asset, texte joueur ou changement de ressources linguistiques. Validation Windows et gates de rendu à confirmer sur le SHA de ce lot avant clôture.

### ARMEMENT-INSPECTION02.5B.9C — clôture du périmètre Examiner

Le SHA final technique `ca1d844b537582c5dd2c55ffe4432d2704442365` reçoit SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. Le raccord historique est retiré et le refus d'ouverture sans classe de widget est couvert par PIEEvidence. L'agent confirme la compilation Editor et Shipping, la campagne Automation et les trois tests RHI (StudioLightingGPU, StudioEffectsGPU, ParityEvidence) ainsi que le parcours inventaire PIE sur RHI réel.

| Preuve | SHA de référence | Résultat |
| --- | --- | --- |
| Cook Shipping, 18 ressources | `e6d4be739f4c9d54069334875fb369462d3688d2` | InspectionCook success |
| Exécution Shipping par le propriétaire | `e6d4be739f4c9d54069334875fb369462d3688d2` | 7/7 |
| Ressources FR/EN et smoke | `ef88545e0cef7549ab60157d65c0a1454d196ea5` | 89 PASS dans le pipeline local, deux statuts Windows success |
| Recette FR/EN en PIE | `ef88545e0cef7549ab60157d65c0a1454d196ea5` | 7/7 propriétaire |
| Nettoyage WBP et lecture | `a3ded2889b638fefc701784250f7807c77cd397c` | 5/5 propriétaire, deux statuts Windows success |
| Nettoyage C++ et non-régression | `ca1d844b537582c5dd2c55ffe4432d2704442365` | quatre statuts Windows success |

La recette Shipping concerne son package identifié, et non un nouveau package du SHA final : le cook complet n'a pas été redéclenché après le nettoyage. Les contrôles de DPI sur toutes les résolutions prévues, de chaque catégorie d'objet et des transitions ne constituent pas une nouvelle recette exhaustive attestée par ces statuts. Le périmètre de base effectivement livré et accepté est clôturé ; les enrichissements métier (réactions et prérequis détaillés, traduction complète, éventuels parcours décor) restent différés, sans extension implicite du périmètre.

Le présentateur isolé, le repli par icône, les tests GPU/PIE, les outils de validation et les ressources linguistiques restent utiles. GetTooltipText est conservé comme API Blueprint non prouvée morte. Les deux Readables, les sauvegardes personnelles et le worktree permanent de validation sont préservés. Les preuves locales sous Saved/Automation, Saved/Localization et les packages de recette sont conservées à titre de reproductibilité ; aucun nettoyage de fichiers locaux non inspectés ni de l'installation moteur n'est effectué. Ce lot documentaire ne modifie ni code, ni assets, ni scripts, ni données de sauvegarde.

Reprendre la fiche [ARM014](ARM014_Epee_Droite.md) à son dernier état réel : les essais de rugosité ont été refusés pour visibilité insuffisante et retirés ; les contrastes de couleur restent des essais non approuvés et le socle d'ornement solide n'est pas une production définitive. La suite est la recette artistique et la reprise de la progression fine, sans réintroduire le pilote de rugosité rejeté ni écrire dans les catalogues partagés sans preuve. 02.6 reste soumis à autorisation explicite.

### ARMEMENT-INSPECTION-CLEAN01.1 — tests RHI et PIE sans instrumentation de diagnostic

Le nettoyage approuvé le 29.11.2026 part de `87da7677a60a37a9e9c13f5293c295aa372abfe7` (SilentTask et LocalAuto success). La comparaison des 29 commits depuis `34e4afdf` relève 33 fichiers sous Source, 2729 ajouts et 79 suppressions. Le premier lot retire du test ParityEvidence les inventaires Niagara, les traces LOD/matériaux/mips, les exports PNG à quatre instants et le mode ShowOnly utilisé pour isoler les effets pendant le diagnostic. Les cinq objets et les deux hôtes restent testés ; l'identité du mesh et la lecture d'une image non vide avec pixels visibles dans chaque hôte deviennent des assertions. Il ne s'agit pas d'une comparaison esthétique pixel à pixel. Les contrôles StudioLightingGPU et StudioEffectsGPU (éclairage, zoom extrême, mips, animation et nettoyage) restent inchangés. PIEEvidence conserve l'instance physique, le refus sans classe, le parcours d'ouverture, la cible rectangulaire et lisible, la fermeture, la libération du monde et l'isolation des sauvegardes ; il ne produit plus de captures PNG ni de mesure stat unit sans seuil. Les noms des quatre tests et les gates de l'agent sont conservés. Aucune modification de production, d'asset, de traduction ou de script de validation. Les anciennes preuves locales sont préservées. Validation Windows réelle requise sur le SHA publié.

### CLEAN01.2 différé / CLEAN01.3 — simplification ciblée du widget

Le lot CLEAN01.1 `b92fd756610eaf2328b882878ce6c404b4b15768` est validé par SilentTask, LocalAuto, InspectionGPU et InspectionPIE. Le contrôle des références C++ de GetTooltipText du slot ne relève plus que sa déclaration, sa définition et les tests ; les helpers de résumé textuel n'ont pas d'autre consommateur identifié. L'exposition Blueprint interdit cependant de conclure à l'absence de références natives à distance (assets LFS). CLEAN01.2 reste ouvert jusqu'à recherche native ciblée ; GetTooltipText du portrait HUD est distinct et hors périmètre. Avancer sur les lots indépendants sans supprimer cette API à l'aveugle.

CLEAN01.3 rassemble les deux boucles de lignes de faits/actions dans un seul lambda local, sans nouveau widget ni changement de données ou de textes. Le contrôle du Designer appartient uniquement à PresentItem ; il reste obligatoire et détaillé, mais n'est plus répété par l'inventaire. RequestClose laisse le propriétaire effectuer la fermeture synchrone déjà existante et nettoie lui-même seulement en l'absence d'abonné. En cas de refus d'ouverture, la présentation nettoie son échec puis le panneau est retiré ; les protections NativeDestruct, fermeture explicite, destruction du monde et de l'acteur demeurent. Aucun changement de rendu, de capture, de localisation, de sauvegarde ou d'asset. Les tests PIEEvidence et RuntimePreview existants restent la porte de non-régression ; pas de test artificiel de nombre de lignes ni de nouvelle infrastructure. Validation Windows requise.

### CLEAN01.4 — captures conditionnelles du studio runtime

CLEAN01.3 `ae213717e18b80ba785aa088c677c1193cf368e5` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. Le studio runtime conserve le ticker du WBP pour observer les dimensions du Designer et les entrées, mais ne tick plus le monde ni ne demande de capture lorsque l'image statique est stabilisée. Un mouvement, recadrage, zoom, pan ou redimensionnement réarme une séquence de douze captures (compromis initial pour l'antialiasing temporel). La séquence reste active tant que le ciel ou les mipmaps ne sont pas prêts ; la résolution, la résidence et le rendu existants ne sont pas réduits. Les effets configurés, les matériaux maîtres à pulse non nul et les shaders inconnus ou sans paramètre vérifiable restent continus : aucune hypothèse que l'absence de Niagara implique une surface immobile. Le contrat des deux masters de surface documente le pulse émissif ; aucune liste d'armes ni nouveau paramètre d'asset. La classification reste volontairement conservatrice, et devra être réévaluée si les masters reçoivent d'autres animations. Le test StudioLightingGPU vérifie l'arrêt du tick sur l'épée longue de production après stabilisation, puis sa reprise pour chaque mouvement, ainsi que les assertions d'image, de zoom et de mips existantes. StudioEffectsGPU reste inchangé. Pas de benchmark de gain GPU ni de recette visuelle de cette modification prétendus avant validation réelle. Aucun asset, texte joueur ou traduction modifié.

### CLEAN01.5 — énumération commune des caractéristiques d'équipement

CLEAN01.4 `245ca99490e5e8a638771e7bd3065adb0a8848d4` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. Les trois présentations d'équipement (tooltip individuel, comparaison globale, Examiner) partageaient dix-huit identifiants et l'énumération des champs de bonus/résistances. Le helper privé GridEquipmentTooltipStats centralise uniquement cette liste ; il n'introduit ni état, ni catalogue, ni classe métier. Le tooltip individuel conserve les FText NSLOCTEXT existants et son formatage, le comparateur global conserve ses clés ST_UI, sa sélection des deltas neutres et l'ordre de NumericDeltas ; Examiner garde son formatage signé et traite l'armure depuis la réserve physique, sans doublon nominal. Les clés et textes visibles ne changent pas, aucun Gather/traduction supplémentaire ni modification d'asset. Les tests existants couvrant les dix-huit IDs et les deltas sont conservés ; le scénario de ceinture synthétique vérifie aussi les dix-sept contributions non-armure dans Examiner. La couverture des réserves reste dans PlayerData. Validation Windows requise.

### CLEAN01.6 — retrait des essais spécifiques à ARM014

CLEAN01.5 `97c906e0ed91ab28aea9a48f2e28d234a2985d51` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. Le pilote de contraste couleur non approuvé est retiré de l'atelier et de sa session, avec son test dédié, ses dépendances et sa sélection initiale forcée. Le premier item du catalogue est sélectionné à l'ouverture, les recherches et sélections ARM014 restent possibles. Les tests génériques Catalogue, Selection, comparaison et contextes ainsi que les tests de finition et de présentation commune restent en place. Les valeurs d'essai historiques sont conservées dans ARM014_Epee_Droite.md, sans les réintroduire dans les données. Décision de périmètre : conserver le socle générique d'ornement optionnel prévu par les contrats visuels antérieurs, désactivé par défaut et sans nouvel asset ; ne pas engager une migration du schéma sérialisé ni étendre la fonctionnalité avant la décision artistique. Aucun changement runtime, mécanique, asset, sauvegarde ou traduction joueur. Validation Windows requise.

### CLEAN01.2A — précondition native de retrait du tooltip textuel

CLEAN01.6 `f070ead81518c31cf11db47d5beb708a5c0decf1` : SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. Le diff cumulé des cinq lots depuis `87da7677` compte 243 ajouts, 540 suppressions, soit -297 lignes dans 16 fichiers Source. Le dernier consommateur C++ de production identifié du GetTooltipText de UGridInventorySlotWidget est retiré depuis 02.5B.9B.2. Avant de retirer l'API BlueprintCallable, le test existant Grimrock.WorldObjects.MIG09.ItemLegacyBlueprintReferences est complété dans sa boucle de parcours natif des UK2Node_CallFunction de /Game ; il refuse un appel au getter du slot ou un appel homonyme non résolu/ambigu, mais préserve le getter distinct du portrait HUD. Aucun nouveau parcours, commandlet, script, asset ni changement de production. La preuve porte sur les appels de graphe natifs chargés par cette campagne ; elle ne constitue pas une inspection exhaustive de tout binding Designer ou appel dynamique par nom. La campagne Windows complète Grimrock doit réussir avant de supprimer l'API ; en cas d'appel résiduel examiner le graphe concerné sans supprimer de référence utile. Les contrôles de compatibilité des vrais WBP tooltip restent en place. Validation Windows requise.

### CLEAN01.2B / CLEAN01.2C — retrait du dernier tooltip textuel historique

Le contrôle CLEAN01.2A a identifié un appel dans WBP_InventorySlot / EventGraph (issue #248). La recette locale du propriétaire a confirmé que ses deux consommateurs n'avaient aucune entrée d'exécution ; il a supprimé les trois nœuds, compilé et sauvegardé le WBP et validé en PIE le survol d'une arme et d'un slot vide. Le commit natif `aa0511db903241f7c4bc9c91af3319328a01e00c` ne modifie que ce WBP ; SilentTask et LocalAuto success, incluant le parcours natif des références Blueprint de /Game. CLEAN01.2C retire GetTooltipText du slot, TooltipFormat, BuildUsageSummary, BuildStatSummary et BuildComparisonSummary. GetTooltipView, GetDisplayNameText, GetQuantityText, GetIconTexture, le formatage des lignes structurées et le getter homonyme du portrait HUD restent intacts. Le test de réflexion exige désormais l'absence de l'ancien getter ; les assertions sur le texte de repli sont retirées au profit des contrôles structurés déjà présents, et le scénario dague N9/N1 vérifie directement les formules de dés issues des données canoniques. Le contrôle Blueprint reste en place. Pas d'autre modification native, de traduction ni de sauvegarde ; les clés ST_UI de l'ancien repli restent en attente de leur nettoyage linguistique groupé, sans nouveau Gather. Validation Windows du SHA C++ requise avant clôture.

### CLEAN01.7 — clôture du nettoyage (29.11.2026)

Le dernier SHA technique `969d6596669ee52015a9acffebed24d06e40344c` reçoit SilentTask et LocalAuto success (compilation Editor et Shipping, campagne Grimrock). Les preuves consolidées par lot sont les suivantes :

| Lot | SHA | Validation |
| --- | --- | --- |
| CLEAN01.1 diagnostics | `b92fd756` | SilentTask, LocalAuto, InspectionGPU, InspectionPIE success |
| CLEAN01.3 simplification | `ae213717` | quatre statuts success |
| CLEAN01.4 captures conditionnelles | `245ca994` | quatre statuts success |
| CLEAN01.5 contributions communes | `97c906e0` | quatre statuts success |
| CLEAN01.6 retrait pilote couleur | `f070ead8` | quatre statuts success |
| CLEAN01.2A contrôle natif | `a98d7b71` | échec attendu de la précondition : référence inactive détectée, issue #248 |
| CLEAN01.2B correction native | `aa0511db` | recette PIE propriétaire, SilentTask et LocalAuto success |
| CLEAN01.2C retrait C++ | `969d6596669ee52015a9acffebed24d06e40344c` | SilentTask et LocalAuto success |

Bilan du diff direct depuis `87da7677` : huit commits, vingt fichiers C++ (276 ajouts, 712 suppressions, soit -436 lignes), un seul asset natif modifié (WBP_InventorySlot), aucun script ni ressource de localisation modifié. Répartition nette : runtime/UI -141, outils éditeur hors tests -150, tests -145. Les totaux cumulés par commit comptaient une ligne ajoutée puis retirée de plus ; le diff direct est la référence.

Le contrôle de référence natif demeure un test de non-régression. Les tests de rendu GPU/PIE sont validés sur les SHA qui les ont déclenchés, le dernier étant f070ead8 ; le dernier SHA C++ ne porte que les deux gates normales et ne constitue pas une nouvelle recette GPU/PIE ni un nouveau package Shipping. Aucun gain GPU chiffré sans mesure. Les clés ST_UI du repli historique sont conservées en attente du chantier linguistique groupé ; les champs d'ornement optionnels restent désactivés par défaut, sans extension ni migration. Les preuves locales, les deux Readables, les sauvegardes v27, le worktree permanent de validation et l'installation moteur sont préservés. Aucun nouveau fichier temporaire suivi ; les fichiers locaux privés n'ont pas été inspectés ni purgés à distance. Le périmètre technique CLEAN01 est clôturé, sans prétendre à l'absence absolue de toute dette dans le projet.

La reprise artistique se fait sur la fiche ARM014, sans réintroduire les pilotes codés en dur de rugosité/couleur et sans déduire un choix artistique de ce nettoyage. Les cibles visuelles et le besoin réel de masques ou ornements précèdent toute nouvelle extension du code. 02.6 reste soumis à autorisation explicite.

### ARMEMENT-INSPECTION02.5C — fond de donjon et réglages artistiques simplifiés

Le premier lot `331ccb40` (19 propriétés) a échoué à la compilation du test GridItemInspectionTests.cpp:383 / C2065 (issue #249). Le propriétaire demande de simplifier et propose le rendu d'une caméra fixe dans une salle d'armes éclairée par des torches. La version révisée remplace ce lot, sans le prolonger par une seconde architecture : cinq propriétés seulement dans WBP_ItemExamination > Class Defaults > Inspection > Preview Studio : Backdrop Material (None = noir), Key Light Intensity (4), Fill Light Intensity (2), Sky Light Intensity (6), Exposure Bias (-0,75). Les angles, couleurs, cubemap, cadrage, bloom et résolution historiques restent natifs. Le test utilise le matériau moteur opaque déjà employé dans les fixtures du projet, sans MD_Surface. Aucun asset ni propriété utilisateur native du premier lot n'a été publié.

Choix de première recette : photographier une petite salle d'armes réelle, puis utiliser cette image fixe dans un matériau opaque Unlit. Ce n'est pas une salle 3D chargée en temps réel dans Examiner ; la pièce existe en 3D lors de l'authoring de la photo. Une seule surface opaque, dans la capture existante, rend cette image disponible au pass de réfraction. Elle reste cadrée sur la caméra lorsque l'objet tourne, sans nouveau monde ni nouvelle capture et sans torches animées. La géométrie standard Engine/BasicShapes/Plane est référencée par AGridItemPreviewActor pour le cook ; aucune sélection de mesh, aucun MID, aucun paramètre de couleur imposé. L'image carrée est recadrée si le panneau est rectangulaire. L'éclairage des torches est intégré à l'image ; il ne modifie pas les reflets réels de l'objet. Ceux-ci continuent d'utiliser l'environnement HDR et les deux lumières du studio. Un diorama réellement animé n'est pas implémenté : à envisager uniquement si la première recette ne suffit pas.

Authoring natif après validation : dans une salle du donjon (ou carte de travail isolée), cadrer une caméra fixe carrée, éclairer avec les torches, capturer une image sans HUD ni objet examiné. Importer T_InspectionArmory (sRGB), créer M_InspectionArmory (Surface / Opaque / Unlit / Two Sided), relier RGB de la texture à Emissive Color. Affecter seulement Backdrop Material au WBP. Vérifier le sens de l'image, le cadrage, la luminosité et la réfraction dans le même écran sur une potion et une arme, puis revenir à None pour la comparaison. Pas de changement de matériau des objets ni de données de gameplay. Aucun texte joueur nouveau ; pas de Gather/traduction. Les tests RuntimePreview vérifient le fond par défaut absent, la géométrie privée et le matériau non muté, ainsi que l'exposition propre à chaque session. Les recettes GPU/PIE historiques restent inchangées pour le fond noir ; la recette native du nouveau fond est indispensable. Aucun asset natif de salle, de texture ni de matériau n'a été créé à distance.

### VISU-STUDIO01.1 — comparaison du rendu dans le vrai donjon

Recette propriétaire du 30.11.2026 : la photo de fond change le décor visible, pas les artefacts du verre. Le propriétaire confirme que les mêmes potions et flasques ont un rendu satisfaisant dans le donjon, avec géométrie verre/liquide séparée et matériaux déjà validés. Interdiction de modifier ces assets, leur réfraction, leur tri translucide ou les paramètres globaux du moteur pour corriger Examiner. Objectif approuvé : vraie salle authorée par le propriétaire dans le donjon, caméra fixe, rotation de l'objet, et un seul chemin de rendu final.

Première porte : prolonger la recette PIE existante (après fermeture de l'ancien Examiner) dans L_Dungeon, avec la vraie potion Item_Potion_Healing_01 N0 initialisée depuis le registre du monde PIE. Acteur transitoire sans collision, non inscrit comme pickup dans le runtime de grille, aucune sauvegarde après sa création. Comparer le viewport du joueur et une SceneCapture2D dans le même monde, à la pose/FOV de la caméra du joueur, même objet et éclairage, puis désactiver uniquement GI et réflexions sur cette capture. Le HUD, la chaîne d'exposition, la projection de viewport et les passes internes peuvent encore différer ; ce n'est pas une preuve de parité pixel à pixel. Trois BMP locaux sous Saved/Automation/InspectionParity/VISU-STUDIO01 du checkout exécutant le test (01_Viewport, 02_Capture_Lumen, 03_Capture_NoLumen). Après 40 frames par mode, readback et écriture vérifiés ; le succès du test prouve la disponibilité des images, pas la qualité du verre. La recette PIE conserve son isolation de sauvegarde et la fin de monde nettoie également les fixtures en cas d'échec.

Les gates automatiques s'appliquent au test existant Game.UI.Items.Inspection.PIEEvidence ; aucun script supplémentaire, aucun changement de rendu de production, aucun asset, aucune traduction. Après lecture des images, choisir la capture dans le vrai monde si elle reproduit le rendu accepté, sinon privilégier une vraie caméra du viewport avec interface UMG superposée. Ne pas ajouter un second système de studio ni supprimer le chemin existant avant validation de ce choix. La texture de fond 02.5C.1 reste provisoire jusque-là ; elle ne constitue pas la salle demandée.

### VISU-STUDIO01.2 — salle réelle, caméra native et point de présentation

Les trois BMP de 01.1 ont été transmis et examinés : les deux SceneCapture conservent les déformations du verre/liquide, avec et sans Lumen ; la vue normale est trop sombre pour certifier une parité artistique. Les quatre gates de `178b9ea0` sont success. Le propriétaire exige de préserver les assets validés en jeu. On retient comme candidate la caméra normale, sans Render Target, dans le vrai décor ; la preuve finale reste à faire dans une salle éclairée. Le test comparatif jetable (trois captures) est retiré du test PIE au profit de la vérification de la nouvelle route.

Authoring dans L_Dungeon : créer librement une salle réelle avec les outils du donjon, dans une zone réservée à la présentation. Placer dans la carte un CameraActor avec Actor Tags = InspectionStudioCamera (Auto Activate for Player désactivé), et un TargetPoint avec Actor Tags = InspectionStudioTarget. Exactement un de chaque, dans le même niveau chargé ; le point doit se trouver devant la caméra et représente le centre visuel de l'objet, pas son pivot. Régler la caméra, son FOV, les torches, le post-process dans le décor. Aucun Blueprint spécial requis pour les deux acteurs. Ne pas les créer comme objets interactifs de grille. Cette première étape ne branche pas encore WBP_ItemExamination : le prochain lot raccordera l'overlay et la navigation après validation du socle. La salle n'est pas créée à distance.

FGridItemRuntimePreview possède une route OpenDungeon explicite qui vérifie les deux acteurs, crée un AGridItemPreviewActor transitoire sans collision, réutilise la projection canonique et aligne son centre sur le TargetPoint. L'acteur n'est pas un pickup et ne possède pas d'identité physique ; aucun déplacement du pawn, aucune sauvegarde, aucune seconde capture ni tick du monde. La permission de présenter dans Game/PIE est privée, réservée à cette session ; ApplyPreview ordinaire continue à refuser les mondes de gameplay. LOD et streaming ordinaires conservés pour la nouvelle route. Fermeture restaure la vue précédente si la session possède toujours la caméra ; destruction idempotente. Le test PIE vérifie la configuration manquante, ouvre la route sur des ancres transitoires, vérifie le mesh canonique, la caméra active, le centre, le monde et l'absence de Render Target, lit le viewport et ferme. La preuve n'est pas une validation artistique. La route artificielle actuelle reste temporairement active pour le WBP jusqu'à migration native et recette, puis sera retirée ; pas de nouveau système parallèle pérenne. Aucune modification d'asset, de texte joueur ni de sauvegarde.

### VISU-STUDIO01.3 — raccordement de l'interface au viewport normal

Le socle 01.2 `103a8abf` a reçu les quatre gates success. Examiner tente désormais OpenDungeon à l'ouverture avec le même read model ; en l'absence de paire d'ancres valide, il conserve provisoirement l'ancienne route, uniquement durant la migration. Pas de nouvelle option dans les Class Defaults. Dans la route salle, Image_RenderTarget est Hidden (pas Collapsed, pour préserver la place du Designer), sans ressource ; l'icône et le message de repli sont masqués. Les commandes de navigation restent désactivées pour ce lot, jusqu'à 01.4. Le ticker existant contrôle la validité de la vue, sans capture ni tick du monde. Les widgets UMG de premier niveau déjà visibles et appartenant au même joueur (ou sans propriétaire) sont masqués durant la session et leur visibilité antérieure restaurée à la fermeture s'ils sont toujours présents et Hidden. Pas de création de widgets, pas de modification de style ni de texte ; la politique modale et la validation de source restent à l'inventaire. En cas de perte de la caméra, le panneau demande sa fermeture.

Authoring natif nécessaire avant recette artistique : dans WBP_ItemExamination, rendre transparent le fond qui couvre la zone 3D (et ses ancêtres), conserver les panneaux de données opaques si souhaité ; le viewport normal se voit derrière le WBP. Le cadrage est celui de la caméra sur tout le viewport, non une image limitée à l'ancien rectangle ; l'objet doit être cadré dans la zone libre du Designer. Ne pas modifier les matériaux des objets. Aucun asset natif modifié ici. Le test PIE neutralise les tags seulement dans sa copie de monde, conserve le test de l'ancienne route et ouvre ensuite la potion depuis l'inventaire avec ses ancres temporaires ; vérifie la caméra active, l'absence de Render Target et de GamePreview, l'objet non interactif, le masquage/restauration de l'inventaire et la fermeture. Le rendu du verre et l'absence d'un fond UMG opaque exigent une recette native. Aucun nouveau texte ni traduction. La route historique et son réglage de fond seront retirés après validation du nouveau parcours.

### VISU-STUDIO01.4 — navigation de l'objet dans la salle

Le lot 01.3 `23cfa9a7` a reçu les quatre gates success. Le mode salle active désormais les commandes existantes : glisser gauche = rotation quaternion autour du centre visuel (axes vertical et droite caméra), molette = déplacement physique sur le rayon caméra/point de présentation, glisser droit/milieu = translation dans le plan image, boutons face/profil/dos et recentrer = retour au point et orientation de référence. Le TargetPoint détermine la pose de départ. La caméra, son FOV, le décor et l'échelle de l'objet ne changent jamais. Le zoom est borné par la sphère de l'objet + marge proche de 15 cm (ou la distance de départ si celle-ci est inférieure), et par 1,5 fois la profondeur initiale ; le pan est borné à une demi-largeur de projection par axe. Il s'agit d'un premier cadrage physique, pas d'un zoom optique de détail à 2 degrés : prévoir un espace libre autour du point pour les grandes armes et régler la distance de départ dans la salle. Aucun test de collision avec le décor n'est ajouté. Les limites devront être appréciées en recette native.

Le WBP conserve Image_RenderTarget Hidden dans la route salle, et peut déclarer un Border transparent Preview_InputArea (Is Variable, Visible, dans la zone 3D) pour limiter les entrées ; sinon la géométrie du panneau complet est utilisée, les boutons conservent leurs événements. Les deltas de pan sont rapportés à la largeur du panneau complet, le FOV horizontal sert à l'échelle de déplacement ; la précision selon les contraintes d'aspect de la caméra reste à éprouver. Aucun style imposé ni nouveau texte. Le test PIE vérifie les boutons Profil/Recentrer du WBP, puis les mêmes méthodes de session que les événements souris (rotation, zoom, pan, échelle, transformation et FOV caméra fixes, reset et restauration). Aucun nouvel outil de test ni asset modifié. La suppression de l'ancien studio attend la recette native positive : elle doit inclure potion, flasque, arme longue, objet à VFX et la fermeture. Ne pas conserver deux routes finales.

### VISU-STUDIO01.4B — contenus authorés évolutifs, correctif de validation

Recette propriétaire 9/9 : la vue native corrige les défauts verre/liquide observés avec SceneCapture, navigation et retour inventaire acceptés. Le commit natif `a06cac2933ee41c107130a3d7dfd3fb24664b85a` contient WBP_ItemExamination, DA_GridLevel_00 et L_Dungeon. SilentTask success, LocalAuto failure (issue #250) : les neuf erreurs du rapport privé transmis le 30.11.2026 proviennent de deux entrées initiales de réceptacle ajoutées (niveau 00 : 17 vers 19 ; total 18 vers 20 ; références 95 vers 97 ; anciens pointeurs 0). Le préflight a parcouru 44 loose, 0 spawns, 20 contenus et 33 entrées palette, 45 ARM et 52 nonARM, sans erreur d'identité. Le correctif de tests est un lot de réparation du SHA natif rouge, avant toute suppression du studio.

Les neuf contrôles concernés ne fixent plus le nombre de contenus initiaux aux quantités de migration : huit fichiers de tests et le plan X.58 partagé par X.59 sont adaptés. Les totaux de références et les partitions sont comparés aux données parcourues ; X.58 compare la copie à la source actuelle et teste ajout/retrait valide, ID inconnu, quantité nulle, champs et ordre conservés. Les contrôles de schéma, identité, niveau, quantité, GUID/cellule, règles et absence de mutation existants sont maintenus. Les autres quantités historiques (loose, palette, spawns, règles et propriétaires de migration) ne sont pas généralisées dans ce correctif ciblé ; elles pourront demander un chantier séparé si leur contenu évolue. Aucun changement de code de production, asset ni sauvegarde ; les valeurs historiques restent documentées. Validation Windows intégrale requise avant VISU-STUDIO01.5. Les deux assets locaux non suivis M_InspectionArmory et T_InspectionArmory restent hors Git jusqu'au retrait de BackdropMaterial et au contrôle natif des références.

### VISU-STUDIO01.5 — retrait du studio artificiel

Après recette 9/9 et validations SilentTask/LocalAuto de `eec58a6541181fb98ac91a1b0623983887df3f45`, Examiner ne conserve que la présentation native dans L_Dungeon. Suppression de FGridItemStudioSettings, capture, Render Target, éclairages artificiels, cubemap et plan de fond, branche GamePreview dédiée et optimisation Niagara sans viewpoint. En absence de salle valide ou de mesh : données et icône existantes, commandes 3D désactivées, pas de changement de caméra. L'atelier EditorPreview et son orbit restent indépendants. Les anciens tests de capture sont retirés ; l'agent conserve InspectionGPU (WorkshopGPU, cinq objets et lecture du viewport de l'atelier) et InspectionPIE (vraies ancres publiées, fallback sans caméra, ouverture depuis inventaire, rendu viewport, navigation, fermeture). Les tests de projection, identité et lifecycle communs restent. Aucun asset ni texte joueur modifié. Image_RenderTarget reste une liaison optionnelle de spacer masqué, sans ressource, jusqu'au nettoyage Designer : remplacer sa place par un Spacer si nécessaire pour conserver exactement le layout, retirer l'ancien Image, compiler/enregistrer WBP, contrôler les références des deux assets locaux M_InspectionArmory/T_InspectionArmory et les supprimer sans Force Delete. Retirer ensuite la liaison optionnelle devenue inutile. Les archives ci-dessus décrivent les étapes historiques, non le contrat courant.

### VISU-STUDIO01.6 / EXAMINATION-UI01.1 — dernier résidu Render Target

Le propriétaire confirme la recette finale 7/7, le retrait natif de Image_RenderTarget et la suppression des assets locaux M_InspectionArmory et T_InspectionArmory. Le master `91ce77497dd6026651b4b6beb8ee94759a25a2e6` a reçu SilentTask, LocalAuto, InspectionPIE et InspectionGPU success. Le présent lot retire la liaison C++ optionnelle et ses écritures devenues inutiles ; le test PIE remplace l'ancien contrôle conditionnel du spacer par le contrôle de Preview_InputArea, tout en conservant le rendu du viewport, la caméra fixe, les commandes, la restauration et l'absence de GamePreview. L'atelier reste inchangé. Aucun asset, texte joueur ni donnée métier modifié. La clôture technique de VISU-STUDIO01 requiert les statuts Windows de ce lot.

EXAMINATION-UI01.1 reste ouvert : le repli icône/texte est encore fonctionnel en cas d'échec de présentation et n'est pas un résidu mort. Vérifier la couverture des meshes canoniques et la hiérarchie effective du WBP natif avant de retirer ce repli et de faire échouer proprement l'ouverture. Le texte statique Item.Examination.ControlsHint est lié au Designer ; son retrait et celui des projections de localisation associées doivent passer par Unreal. Ne pas retirer les bindings encore nécessaires avant le nettoyage natif. Les ToolTips et les données d'actions restent hors de ce lot.

### VISU-STUDIO01.6A — correction de la précondition Designer

Le SHA `7adcb4539e0b3100316789f36d5ee86ee3e324e8` a reçu SilentTask et InspectionGPU success, InspectionPIE et LocalAuto failure (issue #251). Le rapport Windows transmis le 01.12.2026 contient exactement une erreur : `Expected 'Native viewport input area' to be not null.` (GridInspectionParityEvidence.cpp:331). Preview_InputArea est encore optionnel dans le contrat C++ ; sa présence effective dans le Designer n'est pas démontrée. Le test exige désormais exactement un widget Examiner dans le viewport, sans anticiper le nouveau contrat natif. Les autres assertions PIE (caméra, rendu, acteur, commandes, fermeture et restauration) restent intactes. Aucun changement de production ou d'asset. La vérification de la zone de manipulation reste une exigence ouverte de EXAMINATION-UI01.1 ; elle ne doit pas être considérée validée par ce correctif. Les quatre gates Windows du SHA corrigé restent requises avant la clôture de VISU-STUDIO01 et le lot suivant.

### Clôture VISU-STUDIO01 / EXAMINATION-UI01.1A — couverture des représentations 3D

Le SHA correctif `3e2dbf817bce947b0a187a1114b817929a9dcb61` a reçu SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. VISU-STUDIO01 est clôturé : salle native unique, recette propriétaire 9/9 puis 7/7, aucun Render Target ni studio artificiel de production, atelier indépendant préservé. La précondition Designer Preview_InputArea reste ouverte dans EXAMINATION-UI01.1.

Le menu contextuel propose Examiner à tout objet physique valide ; il n'existe donc pas de sous-catalogue d'examen à maintenir. Le test existant Grimrock.Items.Inspection.Resolve, qui énumère les identités enregistrées dans le vrai DA_ItemSystem (22 ARM et 26 non-ARM à ce stade), vérifie désormais le chargement effectif du WorldMesh canonique et des bornes non nulles à chacun des niveaux ARM N1–N20 et au niveau non-ARM N0 ; il vérifie également le chargement de l'ornement lorsqu'il est configuré. Les erreurs indiquent l'identité et le niveau. Les 466 résolutions attendues ne concernent que les définitions effectivement enregistrées, pas les fiches de conception non matérialisées. Ce contrôle ne constitue pas une preuve artistique GPU pour chaque objet ; les recettes GPU et PIE existantes restent inchangées. Aucun nouvel outil, asset, modification de production ou texte joueur. Conserver le repli actuel jusqu'au résultat Windows et à l'inspection native du Designer. En cas d'absence de mesh, traiter la donnée concernée avant le retrait du repli, sans fabriquer un mesh de substitution. Validation du SHA exact requise.

### EXAMINATION-UI01.1B — refus propre et dette artistique approuvée

Le rapport Windows de `1f01b62515e513770d3ee6a1ea5915d3cdbb934a` (issue #252) contient 14 erreurs de chargement de WorldMesh, toutes N0. Les 440 résolutions ARM et 12 autres non-ARM passent. Les preuves [X.61](../../Architecture/ARM_CLEAN06_4X61_FOUR_LOOT_CUTOVER.md) et [X.63](../../Architecture/ARM_CLEAN06_4X63_ALCHEMY_JOINT_PROJECTION.md) confirment qu'il s'agit de contenu jamais authoré, non d'une perte de migration. Le propriétaire approuve le 01.12.2026 l'option A : différer ces visuels et poursuivre Examiner.

Dette artistique explicite (14 identités) : EmptyVial, GoblinKnife, Item_Antidote, Item_Bomb_Fire, Item_Bomb_Toxic, Item_DefensiveElixir_Fire, Item_DefensiveElixir_Ice, Item_DefensiveElixir_Lightning, Item_DefensiveElixir_Poison, Item_Flask_Acid, Item_Flask_CorrosiveCloud, Item_Panacea, Item_RatMeat, Item_RatTooth. À traiter dans un lot d'authoring natif distinct, dans les définitions canoniques existantes (WorldMesh et Icon), sans modifier leurs identités, actions ou permissions. Retirer les exceptions du test au fur et à mesure de la création des visuels. Le test Resolve n'exempte que l'absence de référence sur ces identités N0 ; toute référence non nulle reste soumise au chargement et aux bornes. Aucun fallback ni liste de cas particuliers en production.

PresentItem refuse désormais un objet sans WorldMesh ou une ouverture de salle échouée, sans afficher de panneau de repli, changer le mode d'entrée ou masquer l'inventaire. Le propriétaire modal existant retire le panneau sur false. OpenDungeon journalise la cause et l'identité (contexte, ancres, création d'acteur, chargement). Le test PIE existant exerce le refus sans caméra et, tant que la fiole vide reste non authorée, le refus sans mesh dans la vraie salle ; conserve la recette de potion et de navigation. HasDesignerContract ne requiert plus les deux widgets de repli. Leurs deux bindings restent uniquement pour les masquer dans le WBP actuel jusqu'à l'intervention native ; ils ne chargent plus d'icône et ne sont plus utilisés pour présenter un objet. Les supprimer dès que le Designer est nettoyé, avec le texte statique ControlsHint, après vérification de Preview_InputArea et des commandes. Pas de texte nouveau, pas d'écriture de ST_UI ni de traduction à ce stade ; le nettoyage des projections de localisation relève du lot natif suivant. Aucun changement des ToolTips, des catalogues, des sauvegardes réelles ou de l'atelier. Validation Windows requise avant authoring natif.

### EXAMINATION-UI01.1C/D — retrait des dernières liaisons et des textes obsolètes

Le SHA `06aabdba935894044bd27c2adeec591e69787e1b` est validé sur les quatre statuts Windows. Recette PIE du propriétaire : 7/7 (rotation, pan, zoom, commandes de vue, défilement, fermeture, retour inventaire). Le commit natif `c33a9c2fa197b4293448e07b2efd6927609ec37c` publie le WBP nettoyé ainsi que DA_GridLevel_00 et L_Dungeon, modifications utilisateur préservées ; SilentTask, LocalAuto, InspectionGPU et InspectionPIE success. La capture de la hiérarchie complète n'a pas été fournie ; le présent lot ajoute au PIE existant la vérification de l'absence des quatre anciens widgets par nom. Aucune inspection exhaustive des conteneurs natifs n'est prétendue. Le comportement souris accepté est préservé : Preview_InputArea reste optionnel et la géométrie du panneau est utilisée en son absence, sans nouveau widget ni modification de sensibilité.

Retrait de Image_FallbackIcon, Text_PreviewUnavailable, des deux masquages, de la déclaration et de l'include UImage. Suppression exclusive des deux clés Item.Examination.ControlsHint et Item.Examination.PreviewUnavailable dans UI.csv, du mapping de traduction EN et des quatre assertions FR/EN devenues caduques. Aucun texte nouveau, aucun changement des autres clés, de ToolTip, de données métier ou d'asset. Les descriptions historiques ci-dessus ne sont pas le contrat courant. Le nettoyage natif des projections linguistiques reste ouvert : après validation du présent SHA, fermer UE, synchroniser le checkout propre, exécuter Scripts/Localization/RunLocalizationSmoke.ps1 -EngineRoot D:/UE_5.5 -KeepGeneratedOutputs, vérifier le retrait des deux clés dans ST_UI et les ressources Game/fr/en, préserver les autres traductions, contrôler le diff et publier uniquement les projections réellement nécessaires. Pas de clôture de EXAMINATION-UI01.1 avant ces preuves ; pas de suppression binaire hors UE.

### Clôture EXAMINATION-UI01.1 / EXAMINATION-UI01.2A — projection canonique des actions

Le SHA de nettoyage C++ `29ad4cf7a6a26e64391042493a12a43233b738ad` a reçu les quatre statuts Windows success ; le test PIE confirme l'absence des quatre anciens widgets. Le propriétaire a exécuté le pipeline de localisation le 01.12.2026 (Culture Smoke : 0 erreur, 0 avertissement) ; les neuf projections natives publiées par `5563a4281f87dd1e6c2d0b118bf80385c749faae` ont reçu SilentTask et LocalAuto success. Comparaison des PO par contexte/source/traduction : 1794 -> 1792 entrées dans chaque culture, seules les deux clés retirées, aucune autre traduction modifiée. EXAMINATION-UI01.1 est techniquement clôturé ; hiérarchie complète non inspectée directement, manipulations acceptées 7/7, Preview_InputArea optionnel conservé, dette artistique des 14 identités différée conformément à la décision propriétaire.

EXAMINATION-UI01.2A sépare les données Actions des faits statistiques : le snapshot porte les FGridCombatActionDefinition existantes, sans nouveau modèle métier, sans copie persistée et sans accès à la progression du personnage. Pour les non-ARM détaillés, ResolveDetailedNonArmAction fournit la définition entière (nom, description, icône, PA, mana, consommation, portée, recharge, effets typés, conditions). Pour les attaques ARM compactes, la projection déjà utilisée par FGridEquippedAttackReadModel::TryResolve est extraite dans ProjectBoundAction et réutilisée avec la résolution de binding du vrai objet N. Le garde physique de TryResolve reste obligatoire pour les consommateurs d'exécution ; Examiner ne fabrique pas d'instance équipée ni d'autorisation. Les coûts sont ceux de l'objet au niveau réel, avant modificateurs de personnage/situation. Les actions compactes Use ne sont projetées que par le résolveur QuickItem existant ; aucune action active inventée pour une défense passive, une capacité non exécutable ou un objet sans binding. La palette historique DA_EquippedWeaponActionIcons est retirée depuis ARM-CLEAN06 ; l'icône d'attaque vient de FindEquippedActionIcon et du catalogue DA_WeaponVisualCatalogue.ActionIcons, la classification existante est réutilisée. Les actions détaillées conservent leur propre icône, sans substitution inventée.

Le Designer existant reste compatible : la ligne de statistiques sert provisoirement à afficher nom et coût de l'action (PA seuls si mana nul), par un adaptateur local de présentation, pas par un second tableau de données. Ce raccord sera remplacé en EXAMINATION-UI01.3 par un widget de ligne dédié, qui exposera les champs pertinents, sans création native de layout ni modification des ToolTips. Les effets/prérequis typés sont conservés mais pas encore affichés ; les noms/descriptions authorés restent les FText du domaine (pour l'attaque standard compacte, le runtime emploie le nom et la description de l'arme). Aucune nouvelle clé, aucun asset, ni modification de gameplay/sauvegarde ; réutilisation de Combat.Cost.ActionPoints et Combat.Cost.ActionPointsMana déjà matérialisées. Le test PlayerData compare la projection N5 à celle d'une source équipée de fixture, vérifie l'icône de catégorie, le bouclier passif sans action et la potion avec sa définition entière et ses vrais coûts/effets, puis l'absence d'action résiduelle. Validation Windows du SHA exact requise avant le lot suivant.

### EXAMINATION-UI01.3A — parent natif de ligne d'action et authoring

Le SHA `70bbbc25d6598e343d6d6dfbe27e0b3f0e94ddb0` a reçu SilentTask, LocalAuto, InspectionGPU, InspectionPIE success. Nouvelle classe UGridItemExaminationActionWidget : reçoit une FGridCombatActionDefinition déjà résolue, ne crée ni action ni règle métier. FGridItemExaminationActionText ne conserve que les textes transitoires. Nom, description et icône viennent de la définition ; coût PA/mana, consommation, ciblage, portée, rayon, recharge et ligne de vue viennent des champs exacts. Dégâts nominaux, restauration PV/mana, restauration d'armure plate inconditionnelle, statuts appliqués résolus par leur définition et résumé d'huile existant sont présentés lorsqu'applicables. Les autres profils complexes (retraits de statuts, conversions, variantes de propriétaire, prérequis RPG et scaling) restent dans la définition et la description authorée ; leur projection détaillée ne doit pas être prétendue exhaustive. Aucun ID technique ni capacité fictive. La résolution du ciblage est partagée avec la fiche Talent, sans changement de son comportement ; aucun ToolTip modifié.

Créer /Game/GrimrockPrototype/Blueprints/UI/Inventory/WBP_ItemExaminationAction, parent GridItemExaminationActionWidget. Tous les bindings Is Variable, types exacts : Image_ActionIcon (Image), Text_ActionName, Text_ActionDescription, Text_ActionCost, Text_ActionUsage, Text_ActionEffects, Text_ActionConditions (TextBlock). Une hiérarchie conseillée : VerticalBox racine ; HorizontalBox avec SizeBox contenant Image_ActionIcon et VerticalBox de Text_ActionName/Text_ActionCost ; puis les quatre textes Description, Usage, Effects, Conditions. Style/marges/tailles/retours à la ligne exclusivement Designer. Pas d'Event Graph ni texte statique ajouté, tous ces champs sont dynamiques. Les valeurs vides et icônes absentes sont masquées. Dans WBP_ItemExamination > Class Defaults > Inspection|Designer > ActionRowWidgetClass, affecter cette classe ; conserver StatRowWidgetClass et VerticalBox_Actions vide. Aucun changement du layout principal ni des commandes souris. Le raccord temporaire via la ligne de statistiques existe uniquement jusqu'à publication du WBP natif ; retirer immédiatement après la recette et validation Windows. Un widget dédié mal configuré échoue explicitement, sans repli silencieux.

Localisation : aucune nouvelle clé CSV ou modification native à ce stade. Les clés existantes Talent/Combat sont déjà dans ST_UI, mais plusieurs traductions EN étaient vides : compléter exclusivement les libellés réutilisés via ApplyEnglishSmokeTranslations, vérifier les assertions Culture Smoke ajoutées, exécuter le pipeline existant avant la recette native fr/en et publier les projections nécessaires. Préserver les autres traductions et les FText du domaine. Aucun audit global, asset, modification de gameplay, sauvegarde ou atelier. Le test PlayerData existant vérifie également les textes d'attaque et de potion ; la recette native de la nouvelle ligne reste ouverte.

### EXAMINATION-UI01.3B/C — raccord dédié définitif

Le propriétaire valide la recette PIE 7/7 et publie les deux WBP natifs ainsi que les projections linguistiques au SHA `dd06b74ba7b9e815df970bcc11d8db724b1e166d`. Les quatre statuts Windows sont success. Comparaison des PO par contexte, source et traduction : 24 libellés anglais auparavant vides complétés, aucun autre texte changé, aucune entrée ajoutée ou supprimée ; aucune modification sémantique FR. Les modifications locales de DA_GridLevel_00 et L_Dungeon signalées par le propriétaire ne font pas partie du commit et sont à préserver. Le présent lot rend ActionRowWidgetClass obligatoire dans HasDesignerContract et supprime l'adaptateur de ligne ToolTip pour Actions. Le test PIE du vrai inventaire vérifie le conteneur Actions, son unique ligne de potion de soin, son type dédié et les textes de coût et de restauration +20. Aucun changement natif, gameplay ou localisation dans ce lot. Validation Windows du SHA exact requise.

Extension demandée par le propriétaire le 01.12.2026 : appliquer la même séparation à VerticalBox_Stats dans EXAMINATION-UI01.4. Créer un présentateur UGridItemExaminationStatWidget et son WBP_ItemExaminationStat, sans héritage de widget ToolTip ni colonnes comparatives, conserver les identités et valeurs canoniques des caractéristiques et les icônes existantes si authorées, sans catalogue ni logique de calcul parallèle. Le Designer définit l'apparence (icône, libellé, valeur), le C++ instancie les lignes. Préserver StatRowWidgetClass actuel jusqu'à la publication du nouveau WBP et sa recette, puis retirer immédiatement le raccord obsolète et vérifier la parité de données et les vraies lignes PIE. Les dépendances de formatage pur peuvent être partagées avec les ToolTips ; aucun changement de présentation des ToolTips. Traiter les effets et prérequis d'action non encore projetés dans le lot .3D avant clôture complète.

### EXAMINATION-UI01.3D.1 — statuts, conditions et vocabulaire ciblé

Le SHA `2eda723244966cb416025686ec0f9e6b6291778e` a reçu les quatre statuts Windows success. Le rendu d'action est définitivement dédié. Le présent lot réutilise FormatDuration et les formats Status.Label existants pour afficher la durée authorée (override ou défaut) et le cumul des statuts, avec les conditions d'application déjà présentes. Les prérequis de talent résolvables sans ambiguïté sont nommés depuis la présentation canonique des classes/talents ; aucun état de personnage ni autorisation calculée. Les statuts requis non spécifiques à la source et la possibilité d'atteindre les alliés sont indiqués. La recette PlayerData vérifie le vrai élixir de feu N0 même sans mesh. Aucun changement de layout, de calcul de combat, de ToolTip ou d'asset.

Les libellés manquants pour les retraits, scaling par rang, dégâts d'armure sans spill et surfaces sont ajoutés à UI.csv et au mapping EN, sans lecture C++ des nouvelles clés avant matérialisation. Les cas non résolus restent décrits par le FText authoré ; la couverture des mécaniques n'est donc pas encore exhaustive. Le prochain lot natif regroupera la matérialisation des clés FR/EN avec WBP_ItemExaminationStat, après validation du parent C++ de Stats, pour éviter deux interventions distinctes. À ce moment seulement, raccorder les nouvelles clés aux profils exacts, traiter les prérequis non résolus, vérifier les actions d'alchimie réelles et retirer tout raccord temporaire. Smoke Culture EN étendu à trois clés nouvelles ; ne pas lancer la recette linguistique sur un ST_UI non synchronisé. Aucun audit global ni nouvelle autorité de texte. Validation du SHA exact requise avant le lot suivant.
