# Référence des scripts PowerShell du prototype

Référence opérationnelle révisée pendant CLEANUP06. Les scripts versionnés se trouvent dans `Scripts/`. L’inventaire d’origine et le détail des retraits figurent dans la [consolidation](Technical/Consolidation.md).

## Sommaire

- [Choisir le bon script](#choisir-le-bon-script)
- [Préparer PowerShell et les chemins](#preparer-powershell-et-les-chemins)
- [CheckProjectDependencies.ps1](#checkprojectdependenciesps1)
- [ValidateUE.ps1](#validateueps1)
- [CapturePerfProfile01.ps1](#captureperfprofile01ps1)
- [ValidateUIRPGVisual.ps1](#validateuirpgvisualps1)
- [ValidatePackage.ps1](#validatepackageps1)
- [CheckCppFormat.ps1 et FormatCpp.ps1](#checkcppformatps1-et-formatcppps1)
- [Contrôles spécialisés et historique](#controles-specialises)
- [Résultats et codes de sortie](#resultats-et-codes-de-sortie)
- [Procédures usuelles](#procedures-usuelles)
- [Dépannage](#depannage)
- [Documentation associée et maintenance](#documentation-associee-et-maintenance)

<a id="choisir-le-bon-script"></a>
## Choisir le bon script

| Script | Utilisation | Écritures et portée |
| --- | --- | --- |
| `CheckProjectDependencies.ps1` | Vérifier la présence des plugins déclarés dans le `.uproject` | Lecture seule ; n’installe aucun plugin |
| `ValidateUE.ps1` | Compiler `GrimrockPrototypeEditor` en Win64 Development, puis exécuter un filtre Automation | Produits de compilation et rapports ; les effets propres aux tests sélectionnés dépendent de ces tests |
| `CapturePerfProfile01.ps1` | Capturer un profil CPU Unreal Insights en standalone Editor Development | Écrit un `.utrace` et un `.json` dans `Saved/Profiling/PERF-PROFILE01` ; aucun changement d'asset |
| `ValidateUIRPGVisual.ps1` | Valider la chaîne UI-RPG-VISUAL01.4, les Data Assets sérialisés et les WBP Talent | Lecture/compilation/tests uniquement ; ne réenregistre aucun `.uasset` |
| `ValidatePackage.ps1` | Produire le jeu Win64, en Shipping par défaut | Produits de build/cook/stage et archive complète du jeu |
| `CheckCppFormat.ps1` | Contrôler la conformité à `.clang-format` | Lecture seule des sources |
| `FormatCpp.ps1` | Appliquer `.clang-format` | Réécriture en place de tous les fichiers C++ admissibles, pas seulement des fichiers modifiés dans Git |
| `GenerateArmamentZoneMask.py` | Fabriquer un candidat RGB de zones à partir du modèle source UV0 de l'atelier et d'une recette explicite | Nouveau dossier sous Saved/DevTemp seulement ; aucun asset UE |

Ce dossier contient des outils de développement Windows. Il ne correspond pas aux scripts Lua de gameplay et n’a pas à être copié à côté de l’exécutable distribué.

<a id="preparer-powershell-et-les-chemins"></a>
## Préparer PowerShell et les chemins

Ouvrir **PowerShell** ou un terminal PowerShell dans Visual Studio, puis :

```powershell
Set-Location 'D:\Development\GrimrockPrototype'
git status --short
$env:UE_ROOT = 'D:\UE_5.5'
```

`UE_ROOT` désigne le dossier **contenant** `Engine`, donc `D:\UE_5.5`, pas `D:\UE_5.5\Engine`. Cette affectation vaut pour la session PowerShell courante et ses processus enfants. Vous pouvez aussi fournir `-EngineRoot 'D:\UE_5.5'` à chaque appel ; ce paramètre remplace la valeur de `UE_ROOT` pour cet appel.

Tous les scripts déduisent la racine du dépôt du dossier parent de leur propre emplacement (`$PSScriptRoot`). Ils ciblent `GrimrockPrototype.uproject` lorsque nécessaire ; aucun paramètre `-Project` n’est exposé. Les exemples supposent le terminal placé à la racine. Utiliser des chemins absolus entre apostrophes pour les emplacements contenant des espaces et pour `-ReportRoot`/`-ArchiveRoot`.

Prérequis selon l’opération :

- build, Automation et packaging : installation UE **5.5.4**, outils de compilation C++/Windows SDK compatibles avec cet environnement, sources et contenu du projet disponibles ;
- contrôle des dépendances : installation UE et `.uproject` disponibles ; pas de compilation effectuée ;
- formatage : **clang-format 19.1.5 standalone**, installé par défaut sous `C:\Program Files\LLVM\bin\clang-format.exe`, `.clang-format` du dépôt et les trois dossiers `Source/GrimrockPrototype`, `Source/GrimrockPrototypeEditor`, `Source/GrimrockLua` ; UE n’est pas nécessaire ;
- Git, Git LFS et GitHub CLI : nécessaires à la validation Windows automatique. L’agent sélectionne le SDK complet et utilise la toolchain MSVC 14.44.35207 configurée pour UE 5.5.4.

Les scripts ne vérifient pas eux-mêmes le numéro exact de version d’Unreal. Ils ne sélectionnent pas une version de Visual Studio pour UBT. Voir le [guide d’environnement](Design/DEVELOPMENT_ENVIRONMENT_SETUP.md) pour la toolchain validée. Depuis TOOLCHAIN01, la détection de **clang-format** est indépendante de Visual Studio et privilégie l'installation LLVM standalone 19.1.5.

Avant une compilation complète ou un packaging, fermer l’éditeur et les sessions de jeu utilisant les binaires concernés, et attendre la fin des autres compilations. Cela évite les verrouillages de DLL et les conflits avec Live Coding.

Les options `[switch]` s’écrivent simplement `-SkipBuild`, sans ajouter `true`. Dans les exemples multilignes, le caractère de continuation PowerShell est l’accent grave `` ` `` et doit être le **dernier caractère de la ligne**, sans espace après. Le guide fournit les commandes courantes.

<a id="checkprojectdependenciesps1"></a>
## CheckProjectDependencies.ps1

**But :** contrôler les plugins activés dans `GrimrockPrototype.uproject`, avant d’ouvrir ou de compiler le projet sur une machine.

| Paramètre | Type | Défaut | Explication |
| --- | --- | --- | --- |
| `-EngineRoot` | chaîne | `$env:UE_ROOT` | Racine d’une installation UE ; obligatoire en pratique si `UE_ROOT` est vide |

```powershell
.\Scripts\CheckProjectDependencies.ps1 -EngineRoot 'D:\UE_5.5'
```

Pour chaque plugin activé, le script cherche d’abord `Plugins\<Nom>\<Nom>.uplugin` dans le projet, puis cherche récursivement `<Nom>.uplugin` dans `<EngineRoot>\Engine\Plugins`. Un descripteur introuvable provoque une erreur bloquante. Le chemin trouvé est affiché avec `[OK]`.

Les plugins explicitement désactivés **et** optionnels sont seulement signalés comme installés localement ou absents. Au moment de l’audit, `ModelingToolsEditorMode` est activé et `meshy` est désactivé et optionnel. L’absence de Meshy est donc autorisée.

Le succès se termine par `[OK] Project dependency contract validated.` et `exit 0`. Aucun rapport fichier n’est créé par ce script.

**Limites :** ce contrôle prouve la présence du descripteur, pas la compatibilité de version, la compilation des modules, la validité des dépendances transitives ou l’intégrité des assets. Pour les plugins projet, seule la disposition exacte `Plugins\<Nom>\<Nom>.uplugin` est recherchée ; un plugin rangé dans un sous-dossier supplémentaire peut ne pas être trouvé. Ce contrôle n’est pas lancé automatiquement par `ValidateUE.ps1` ou `ValidatePackage.ps1`.

<a id="validateueps1"></a>
## ValidateUE.ps1

**But :** compiler l’éditeur et exécuter des tests Automation ciblés. Par défaut, les deux étapes sont prévues : le filtre est donc obligatoire.

| Paramètre | Type | Défaut | Explication |
| --- | --- | --- | --- |
| `-EngineRoot` | chaîne | `$env:UE_ROOT` | Racine UE |
| `-AutomationFilter` | chaîne | Aucun | Nom ou préfixe de tests ; obligatoire sauf avec `-SkipAutomation` |
| `-ReportRoot` | chaîne | `<Repo>\Saved\Automation\TD04` | Dossier parent des rapports ; un sous-dossier horodaté est ajouté |
| `-SkipBuild` | switch | Désactivé | Ne recompile pas ; utilise les binaires Editor déjà disponibles |
| `-SkipAutomation` | switch | Désactivé | Compile seulement. Aucun rapport Automation créé |
| `-BuildShipping` | switch | Désactivé | Compile également le runtime Shipping. Sans Cook/Stage/Package |
| `-UseRHI` | switch | Désactivé | Omet `-NullRHI` pour les tests nécessitant un rendu réel |
| `-ShowAutomationOutput` | switch | Désactivé | Affiche la sortie Unreal en direct au lieu de la rediriger dans `Automation.console.log` |

`-SkipBuild` et `-SkipAutomation` sont incompatibles ensemble. `-ReportRoot` reçoit le fichier `Validation.stage` dès le préflight. `-UseRHI` et `-ShowAutomationOutput` concernent Automation. La cible `GrimrockPrototypeEditor`, la plateforme `Win64` et la configuration `Development` sont fixes.

Le script exige le `.uproject`, `Engine\Build\BatchFiles\Build.bat` et `Engine\Binaries\Win64\UnrealEditor-Cmd.exe`, **même si une des deux étapes est ignorée**. Le contrôle du filtre intervient après la compilation : un appel sans filtre ni `-SkipAutomation` peut compiler avant de signaler l’oubli.

### Compiler uniquement

```powershell
.\Scripts\ValidateUE.ps1 -EngineRoot 'D:\UE_5.5' -SkipAutomation
```

Cette commande utilise `Build.bat GrimrockPrototypeEditor Win64 Development`, avec `-Project`, `-WaitMutex` et `-NoHotReloadFromIDE`. La sortie de compilation reste affichée dans le terminal.

### Compiler et tester

```powershell
.\Scripts\ValidateUE.ps1 `
    -EngineRoot 'D:\UE_5.5' `
    -AutomationFilter 'Grimrock.UI.Clean04'
```

Ce filtre existe dans la révision auditée ; choisissez ensuite le filtre correspondant à votre modification. Le script transmet la valeur à `Automation RunTest <filtre>;Quit`. Il ne choisit pas automatiquement les tests et ne maintient pas un catalogue de filtres. Les noms sont déclarés dans les tests C++ et consultables dans la fenêtre Automation d’Unreal.

### Relancer les tests sans recompiler

```powershell
.\Scripts\ValidateUE.ps1 `
    -EngineRoot 'D:\UE_5.5' `
    -SkipBuild `
    -AutomationFilter 'Grimrock.UI.Clean04' `
    -ReportRoot 'D:\Development\GrimrockPrototype\Saved\Automation\UI'
```

`-SkipBuild` n’est approprié que si les binaires correspondent au code que vous voulez tester. Un changement C++, un changement de branche ou une mise à jour du dépôt peut nécessiter une nouvelle compilation.

Pour diagnostiquer un lancement, ajouter `-ShowAutomationOutput` au même appel. Ajouter `-UseRHI` uniquement si la suite nécessite le rendu : par défaut, le script utilise `-NullRHI`. `-UseRHI` ne lance pas à lui seul une validation visuelle PIE.

### Rapports et interprétation

Sortie par défaut : `Saved\Automation\TD04\TD04-yyyyMMdd-HHmmss\`.

| Fichier | Utilisation |
| --- | --- |
| `index.json` | Rapport exporté par Unreal ; indispensable au verdict du script |
| `Automation.summary.txt` | Résumé compact à lire ou à transmettre, compteurs et diagnostics pertinents |
| `Automation.log` | Journal Unreal complet demandé avec `-abslog` |
| `Automation.console.log` | Sortie console redirigée par défaut ; non créée par cette redirection avec `-ShowAutomationOutput` |

Un `index.json` absent provoque un échec et un résumé de secours. Un rapport présent mais illisible peut interrompre le script avant la production du résumé normal.

| Champ du résumé | Sens et effet |
| --- | --- |
| `Succeeded` | Tests réussis sans avertissement |
| `Succeeded with warnings` | Tests réussis avec avertissements ; ne provoque pas à lui seul un échec |
| `Failed` | Tests échoués ; toute valeur supérieure à zéro fait échouer la validation |
| `Not run` | Tests non exécutés ; affiché mais ne fait pas à lui seul échouer le script |
| `Process exit code` | Code du processus Unreal, distinct du code de sortie du script PowerShell |

Le nombre exécuté est `Succeeded + Succeeded with warnings + Failed`. Le succès exige un rapport lisible, au moins un test exécuté, `Failed = 0` et un code du processus Unreal égal à `0`. Ainsi, un succès du script peut coexister avec `Not run > 0` : pour une validation complète de la sélection, vérifier aussi ce compteur. Les avertissements doivent être examinés, même s’ils sont attendus dans certains tests négatifs.

Le résumé extrait certaines lignes `LogAutomationController` en cas d’échec ou de succès avec avertissements. Il ne remplace pas le journal complet pour diagnostiquer un crash ou une erreur hors Automation.

<a id="validateuirpgvisualps1"></a>
## ValidateUIRPGVisual.ps1

**But :** exécuter la validation de clôture `UI-RPG-VISUAL01.4` avec une seule commande. Le script délègue à `ValidateUE.ps1` et ne modifie aucun Data Asset.

| Paramètre | Type | Défaut | Explication |
| --- | --- | --- | --- |
| `-EngineRoot` | chaîne | `$env:UE_ROOT` | Racine UE transmise à chaque appel de `ValidateUE.ps1` |

~~~powershell
.\Scripts\ValidateUIRPGVisual.ps1 -EngineRoot 'D:\UE_5.5'
~~~

La première étape compile l'Editor puis lance `Grimrock.UI.RPG.VISUAL01.FinalAudit`. Les étapes suivantes réutilisent ce build avec `-SkipBuild` :

~~~text
Grimrock.UI.RPG01.ProductionAssets
Grimrock.UI.RPG02.ProductionPresentation
Grimrock.UI.RPG03.NodeBinding
Grimrock.UI.RPG.CODEAUDIT01.BlueprintCompatibility
Grimrock.UI.RPG.DESC01
~~~

`FinalAudit` charge directement les `.uasset` de production : les six
`DA_Class_*`, les six `DA_ClassVisual_*` et
`DA_RPGTalentDetailGlyphSet`. Il contrôle la couverture exacte **6 classes /
18 branches / 90 Talents**, les références visuelles, la présence des textes
authorés nécessaires dans les classes et l'absence des propriétés de migration
supprimées.

Il s'agit d'une validation du **contenu sérialisé réel chargé par Unreal**, et
non d'un parsing du binaire `.uasset` depuis PowerShell.

<a id="validatepackageps1"></a>
## ValidatePackage.ps1

**But :** construire et préparer le jeu Windows autonome. Une compilation Editor réussie ne suffit pas à valider ce parcours.

| Paramètre | Type | Défaut | Explication |
| --- | --- | --- | --- |
| `-EngineRoot` | chaîne | `$env:UE_ROOT` | Racine UE contenant `Engine\Build\BatchFiles\RunUAT.bat` |
| `-ArchiveRoot` | chaîne | `<Repo>\Saved\Packaging\TD04` | Dossier parent de l’archive ; un sous-dossier de session est toujours ajouté |
| `-Configuration` | chaîne | `Shipping` | Valeurs acceptées uniquement : `Development` ou `Shipping` |

Package de référence :

```powershell
.\Scripts\ValidatePackage.ps1 -EngineRoot 'D:\UE_5.5'
```

Package Development pour diagnostic, avec destination explicite :

```powershell
.\Scripts\ValidatePackage.ps1 `
    -EngineRoot 'D:\UE_5.5' `
    -Configuration Development `
    -ArchiveRoot 'D:\Development\GrimrockPrototype\Saved\Packaging\Diagnostics'
```

**Prérequis AutomationTool :** `RunUAT.bat` doit être présent. Si `AutomationTool.dll` manque, le script affiche l’état des fichiers sources et de `BuildUAT.bat` à titre informatif, puis essaie le démarrage natif `RunUAT.bat BuildCookRun -Help` (sans cook ni packaging). L’absence de `BuildUAT.bat` ne constitue pas à elle seule un échec. Si le lancement natif échoue, le script affiche le code UAT, s’arrête avec le code 4 avant de créer l’archive et, pour une installation Launcher, recommande de vérifier UE 5.5.4. Si le lancement réussit, le packaging normal se poursuit. Ce contrôle peut régénérer des fichiers d’AutomationTool via le mécanisme natif du moteur ; il ne répare pas une installation réellement incomplète.

Le script appelle `RunUAT.bat BuildCookRun` pour la cible **GrimrockPrototype**, plateforme **Win64**, avec `-build -cook -stage -package -pak -archive`. Il ne propose ni `-SkipBuild`, ni filtre Automation, ni sélection de maps. Les maps et références à cuire dépendent de la configuration du projet ; il ne force pas `-allmaps`.

L’archive se trouve dans `<ArchiveRoot>\TD04-<Configuration>-yyyyMMdd-HHmmss\`. Par défaut, pour Shipping : `Saved\Packaging\TD04\TD04-Shipping-yyyyMMdd-HHmmss\`.

Après un code UAT égal à zéro, le script cherche récursivement `GrimrockPrototype.exe` puis au moins un `.pak`. Il affiche le premier exécutable trouvé, le nombre de `.pak`, le nombre de fichiers, leur taille totale en octets et le dossier d’archive. Il n’impose pas de seuil de taille supplémentaire. La sortie finale de succès est `[OK] Cook / package validated.`

Distribuer **l’ensemble du dossier de jeu produit**, avec ses sous-dossiers et fichiers de données ; l’exécutable seul ne suffit pas. Le chemin exact de l’exécutable est celui du résumé, pas un chemin relatif supposé.

Le script ne lance pas le jeu packagé, n’exécute pas de tests Automation, ne crée pas d’installateur, ne signe pas l’exécutable et ne publie rien. Tester ensuite le menu, une nouvelle partie et le chargement du donjon dans le jeu produit. Aucun `Package.summary.txt` ni journal personnalisé horodaté n’est créé par ce wrapper : consulter la console et les chemins de logs indiqués par UAT.

<a id="checkcppformatps1-et-formatcppps1"></a>
## CheckCppFormat.ps1 et FormatCpp.ps1

Les deux scripts emploient la même configuration `.clang-format`, la même version attendue **19.1.5** et le même périmètre. `CheckCppFormat.ps1` vérifie ; `FormatCpp.ps1` modifie les fichiers.

### Paramètre commun et recherche de l’outil

| Script | Paramètre | Type | Défaut | Explication |
| --- | --- | --- | --- | --- |
| `CheckCppFormat.ps1` | `-ClangFormatPath` | chaîne | Recherche automatique | Chemin complet de `clang-format.exe`, pas de son dossier |
| `FormatCpp.ps1` | `-ClangFormatPath` | chaîne | Recherche automatique | Même résolution et même contrôle de version |

Ordre de recherche :

1. Chemin fourni par `-ClangFormatPath`, s’il est renseigné.
2. Installation standalone `C:\Program Files\LLVM\bin\clang-format.exe`.
3. Première application `clang-format` trouvée dans le `PATH`.

Le premier exécutable trouvé est ensuite interrogé avec `--version`. Le texte doit commencer par `clang-format version 19.1.5` (comparaison sans distinction de casse). Une version différente provoque une erreur ; le script ne poursuit pas la recherche d’un second exécutable compatible.

**Avec Visual Studio 2026 :** ne pas utiliser implicitement le `clang-format` livré avec l'IDE si sa version diffère. L'environnement validé fournit clang-format **22.1.3** avec VS2026, tandis que Grimrock C++ Style v1 reste figé sur **19.1.5** standalone.

### Périmètre exact

- Dossiers parcourus récursivement : `Source/GrimrockPrototype`, `Source/GrimrockPrototypeEditor`, `Source/GrimrockLua` ; l’absence d’un de ces dossiers fait échouer le script.
- Extensions admises : `.h`, `.cpp`, `.inl`.
- Fichiers `*.generated.h` exclus.
- Répertoires `ThirdParty`, `Intermediate`, `Binaries`, `Saved`, `DerivedDataCache` exclus.
- Les `.inl` sont présentés au formatter comme des fichiers C++ via `--assume-filename=<fichier>.cpp`.

Les fichiers `.Build.cs`, `.Target.cs`, les assets et les sources hors de ces trois modules ne font pas partie du périmètre. Il n’existe pas d’option de sélection par fichier, par diff Git ou de mode `-WhatIf`.

### Contrôler sans modifier

```powershell
.\Scripts\CheckCppFormat.ps1
```

Le script appelle `clang-format --dry-run --Werror --style=file`, vérifie tous les fichiers et affiche `[FORMAT] <chemin>` pour chaque retour non nul. Il masque volontairement les diagnostics natifs du formatter pour conserver une sortie concise. Le code explicite est `0` si tout est conforme et `1` si au moins un fichier est signalé. Un retour non nul du formatter peut aussi traduire une erreur de configuration ; ne pas supposer systématiquement un simple problème d’indentation.

Exemple avec l'installation standalone de référence :

```powershell
.\Scripts\CheckCppFormat.ps1 -ClangFormatPath 'C:\Program Files\LLVM\bin\clang-format.exe'
```

Après TOOLCHAIN01, l'appel sans argument doit sélectionner automatiquement ce même exécutable.

### Appliquer le format

```powershell
git status --short
.\Scripts\FormatCpp.ps1
git diff --stat
git diff --check
.\Scripts\CheckCppFormat.ps1
```

`FormatCpp.ps1` lance le formatter avec `-i --style=file --Werror` sur **tout le périmètre**. Il s’arrête au premier échec ; des fichiers précédents peuvent déjà avoir été réécrits. Examiner le diff avant de conserver les changements, particulièrement si des travaux étaient déjà en cours. Le script ne sauvegarde pas une copie des sources, ne crée pas de commit et ne compile pas le projet.

Son message final est `Formatage C++ termine.` ; contrairement au contrôleur, il n’a pas d’instruction finale `exit 0`. Une exécution normale dans un processus PowerShell dédié se termine avec succès. Les deux scripts ne génèrent pas de rapport fichier.

<a id="armament-zone-mask"></a>
## GenerateArmamentZoneMask.py — Masques UV0 de zones

Outil facultatif de fabrication hors Unreal (ARMEMENT-PRODUCTION01.4). L'atelier produit le fichier `Workshop_<...>_UV0.json` en même temps que le rapport. Le script lit uniquement le JSON et une recette de zones explicitement authorée ; il ne lance pas l'éditeur, n'importe pas de texture et n'écrit aucun asset. Voir le [contrat et l'exemple de recette](Design/Armement/ARMEMENT_PRODUCTION01_SPECIFICATION.md#production-geometry-pbr).

Depuis la racine du projet, utiliser un Python disposant de NumPy ; la version fournie avec Blender 4.5 sur le poste convient (vérifier le chemin si Blender a été installé ailleurs) :

```powershell
$Python = 'C:\Program Files\Blender Foundation\Blender 4.5\4.5\python\bin\python.exe'
& $Python -B Scripts/GenerateArmamentZoneMask.py `
    --source 'Saved/DevTemp/Inspection/Workshop_EXEMPLE_UV0.json' `
    --recipe 'Saved/DevTemp/ma_recette.json' `
    --out 'Saved/DevTemp/MaskCandidates/Essai01'
```

Remplacer le nom de fichier exemple et créer sa recette JSON à partir de la géométrie exportée. Le dossier de sortie doit être **nouveau** et sous Saved/DevTemp ; le script refuse tout remplacement. Sur succès (code 0), il produit `ProgressionMask_Candidate.png` et `mask_report.json`. Sur conflit mesuré (code 2), il conserve uniquement le diagnostic, sans PNG ; sur entrée invalide ou collision de chemin (code 2), aucune sortie valide n'est revendiquée. Ne pas considérer le PNG comme un asset approuvé : contrôler les zones, la compression linéaire, les mips et le rendu dans l'atelier avant toute écriture native.

Tests synthétiques sans asset :

```powershell
& $Python -B Scripts/Tests/TestArmamentZoneMask.py -v
```

<a id="controles-specialises"></a>
## Contrôles spécialisés et historique

| Besoin | Script et contrat |
| --- | --- |
| Vérifier le préflight | `TestProjectValidationGuards.ps1 -SelfTest`. Lecture des sources et des deux matériaux d’huile. Contrôle les refus du registre historique, des bypass Automation et des entrées cook ou assets manquants. `ValidateUE.ps1` applique ces gardes, puis vérifie l’isolation des sauvegardes et le résultat Automation. |
| Vérifier la baseline numérique indépendante | `TestARM_CLEAN06_HistoricalBaseline.ps1 -ManifestPath <manifeste> -ReceiptPath <reçu> -SelfTest` contrôle provenance, SHA-256 et couverture. Ajouter `-NativeAuditPath <rapport>` pour comparer les 1 640 profils, dont 260 passifs, à l’export actuel. |
| Nettoyer les produits régénérables | `CleanProject.ps1` affiche l’aperçu. `-Apply` applique la liste blanche choisie. `-ValidationArtifacts`, `-BuildArtifacts`, `-DerivedDataCache` et `-IncludeTmp` élargissent le périmètre. |
| Vérifier le RPG et les WBP | `ValidateRPG03.ps1` et `ValidateUIRPGVisual.ps1` appellent `ValidateUE.ps1` avec des filtres ciblés. |
| Authoring RPG et UI | Les wrappers `AuthorRPG*.ps1`, `AuthorUIRPG*.ps1` et `FixRPGRangerFavoredEnemyTitles.ps1` lancent les commandlets déclarés dans leur source et peuvent écrire les assets correspondants. |
| Localisation | Commande de livraison : `.\Scripts\Localization\ApplyEnglishSmokeTranslations.ps1 -EngineRoot D:\UE_5.5` (UE fermé). Sans chemin PO/CSV, elle exécute ST_UI → Gather → Export → traduction → Import → Compile → smoke FR/EN et conserve les sorties. `RunLocalizationSmoke.ps1` sans `-KeepGeneratedOutputs` est un contrôle ; `TestLocalizationScripts.ps1` vérifie syntaxe et régression PO. Le mode helper `-PoPath` + `-CsvPath` ne traite que les exports déjà frais. [Workflow](UI_WBP_LOCALIZATION_WORKFLOW.md) |
| Validation Windows | `InstallUEValidationAgent.ps1` installe la tâche, `UninstallUEValidationAgent.ps1` la désinstalle en conservant les preuves locales. `UEValidationBootstrap.ps1`, `UEValidationAgent.ps1`, `UEValidationSilentTask.ps1` et `UEValidationSelectSDK.ps1` constituent la chaîne automatique. [Guide de l’agent](Architecture/VALIDATION_AUTO01_WINDOWS_UE_AGENT.md) |
| Outils Editor à lancer explicitement | `RunEffectsOrgTorchStandalone.ps1` appelle `MigrateEffectsOrgTorch.ps1` dans son worktree dédié. `CheckEffectsOrgMigrationScripts.ps1` contrôle leur syntaxe et reste référencé par Automation. |

Pour exporter les profils actifs, lancer le commandlet `GridArmClean065RetirementAudit` avec `-ReadOnly -WeaponProfiles -Copies=<dossier AuditCopies> -Output=<nouveau rapport JSON>`. Utiliser un `-UserDir` isolé et des chemins de copies et de rapport hors projet. L’export actuel alimente le terme comparé du lecteur de baseline. L’oracle reste le manifeste historique vérifié.

Les anciennes procédures, dont WORLDOBJ-MIG08, l’import ARMEMENT01.4, les canaries et installations de sauvegardes ARM-CLEAN06, se retrouvent dans Git au commit `29e89de112b6de8796c7ad0a8861437dc76be600`. Les commandes des rapports historiques décrivent la révision de leur jalon.

<a id="resultats-et-codes-de-sortie"></a>
## Résultats et codes de sortie

Tous les scripts utilisent `$ErrorActionPreference = 'Stop'` et `Set-StrictMode -Version Latest`. Une erreur bloquante doit interrompre la validation ; ne pas poursuivre simplement parce qu’un ancien log comportait `[OK]`.

| Script | Succès | Échec |
| --- | --- | --- |
| `CheckProjectDependencies.ps1` | `exit 0` explicite | Exception en cas de prérequis ou de plugin manquant |
| `CheckCppFormat.ps1` | `exit 0` explicite | `exit 1` si des fichiers sont signalés ; exception si outil/version/périmètre invalide |
| `FormatCpp.ps1` | Fin normale après le message de réussite | Exception sur erreur de résolution, de version ou de formatage |
| `ValidateUE.ps1` | `exit 0` explicite | Exception sur prérequis, compilation, rapport ou résultat Automation invalide |
| `ValidatePackage.ps1` | `exit 0` explicite | Exception sur prérequis, UAT ou artefacts attendus absents |

**Particularité des codes détaillés :** `ValidateUE.ps1` contient `exit 2` (aucun test), `exit 3` (tests échoués), `exit 4` (processus Unreal non nul). `ValidatePackage.ps1` contient `exit 2` (exécutable absent) et `exit 3` (`.pak` absent). Mais chaque instruction est précédée de `Write-Error`, qui est bloquant avec la préférence `Stop`. Ces valeurs ne constituent donc pas un contrat fiable pour un programme appelant. Se baser sur succès/échec, le message et les rapports. L’agent utilise le code global, `Validation.stage` et, pour Automation, le code natif enregistré dans `Automation.exitcode`.

Pour obtenir le code **du processus PowerShell complet**, lancer un script dans un processus distinct depuis PowerShell, puis relever immédiatement `$LASTEXITCODE` :

```powershell
powershell.exe -NoProfile -File '.\Scripts\ValidateUE.ps1' -EngineRoot 'D:\UE_5.5' -SkipAutomation
$validationExitCode = $LASTEXITCODE
Write-Host "Code de validation : $validationExitCode"
```

Cette séparation est utile pour une future orchestration : dans une session interactive, `$LASTEXITCODE` peut représenter le dernier programme natif appelé, notamment après une exception PowerShell. Un orchestrateur doit arrêter la chaîne au premier échec et ne pas assimiler le code du processus Unreal affiché dans un résumé au code global du script.

<a id="procedures-usuelles"></a>
## Procédures usuelles

### Après récupération d’une mise à jour C++

Exécuter ces étapes **une par une**, en vérifiant le résultat avant de passer à la suivante :

1. `git status --short` : identifier les modifications locales à préserver.
2. `CheckProjectDependencies.ps1 -EngineRoot 'D:\UE_5.5'` si l’environnement ou les plugins ont changé.
3. `ValidateUE.ps1 -EngineRoot 'D:\UE_5.5' -AutomationFilter '<filtre du jalon>'` via le chemin `.\Scripts\` ; remplacer le texte entre chevrons par le filtre réel.
4. Tester dans l’éditeur le comportement concerné si la modification touche l’interface, un Blueprint ou des assets.

Pour simplement recompiler avant d’ouvrir l’éditeur, employer `-SkipAutomation`. Pour réexécuter le même test après un build déjà validé et inchangé, employer `-SkipBuild`.

### Avant de livrer une version jouable

1. Valider la compilation Editor et les tests du périmètre modifié.
2. Lancer `ValidatePackage.ps1 -EngineRoot 'D:\UE_5.5'` via `.\Scripts\`.
3. Relever le dossier et l’exécutable du résumé.
4. Lancer le jeu produit et contrôler les parcours concernés.

Le contrôle de format est utile lorsque les sources C++ changent. Le reformatage global et l’ancienne migration ne sont pas des étapes systématiques de validation.

### Conservation des sorties

Les rapports et packages par défaut sont sous `Saved/`, ignoré par Git. Conserver le résumé et les logs utiles avant de nettoyer ce dossier. Les scripts ne suppriment pas les anciennes sessions. Les noms de session n’ont qu’une précision d’une seconde : éviter deux lancements simultanés du même outil vers la même racine de sortie. Une destination personnalisée peut se trouver hors des dossiers ignorés ; ne pas ajouter accidentellement les rapports ou archives au dépôt.

<a id="depannage"></a>
## Dépannage

| Symptôme | Vérification et action |
| --- | --- |
| Le `.ps1` est introuvable | Vérifier `Set-Location`, utiliser `.\Scripts\Nom.ps1`, et vérifier que la copie locale est à jour |
| PowerShell bloque l’exécution des scripts | Consulter `Get-ExecutionPolicy -List`. Sur votre poste, si la politique locale le permet, définir `Set-ExecutionPolicy -Scope Process -ExecutionPolicy RemoteSigned` pour cette session ; une politique d’organisation garde priorité |
| `Racine Unreal Engine non renseignee` | Fournir `-EngineRoot` ou définir `$env:UE_ROOT` dans le terminal utilisé |
| `Build.bat`, `RunUAT.bat` ou `UnrealEditor-Cmd.exe` introuvable | Vérifier la racine UE et le sous-dossier `Engine` ; `ValidateUE` exige ses deux exécutables même avec une étape ignorée |
| `Plugin active introuvable` | Vérifier le nom et l’emplacement du `.uplugin` ; installer/rétablir la dépendance voulue avant de compiler |
| Build refusé avec Live Coding, DLL verrouillée ou autre build actif | Fermer l’éditeur et les processus concernés, puis relancer ; consulter la première erreur de compilation |
| Erreur d’accès ou de rotation du journal UBT | Lire le chemin exact dans l’erreur, vérifier les permissions et les processus qui utilisent le journal ; ce n’est pas nécessairement une erreur C++ |
| `AutomationFilter est obligatoire` | Fournir le filtre réel, ou `-SkipAutomation` si vous voulez seulement compiler |
| Aucun test exécuté | Vérifier le nom du test dans le code/la fenêtre Automation et recompiler si les binaires sont anciens ; ce résultat n’est pas une validation |
| `index.json` absent | Lire `Automation.summary.txt`, `Automation.log` et la sortie console ; rechercher un démarrage raté ou un crash avant l’export |
| Terminal silencieux pendant Automation | Mode concis normal : lire les logs ou relancer avec `-ShowAutomationOutput` pour voir la sortie en direct |
| Test dépendant du rendu en échec sous NullRHI | Utiliser `-UseRHI` si ce besoin est confirmé par le test ; vérifier que l’environnement graphique est disponible |
| Tests réussis avec warnings ou tests non exécutés | Examiner les diagnostics et le compteur `Not run` ; le succès global ne garantit pas leur absence |
| `AutomationTool.dll` absent et démarrage natif UAT en échec | Lire la première erreur du test `BuildCookRun -Help` ; pour une installation Epic Games Launcher, vérifier UE 5.5.4 puis relancer. Ne pas copier de DLL d’une autre version du moteur |
| Package échoué alors que l’Editor compile | Lire la première erreur UAT/cook ; vérifier les références et la configuration de packaging du projet |
| Exécutable ou `.pak` absent | Vérifier l’archive affichée et les logs UAT ; le script exige ces deux types d’artefacts |
| `clang-format` introuvable ou version incompatible | Fournir explicitement `-ClangFormatPath` vers une version 19.1.5 ; VS 2026 n’est pas détecté par la recherche dédiée VS 2022 |
| `[FORMAT]` sans diagnostic détaillé | Interroger le même outil sur un fichier : `& 'C:\chemin\clang-format.exe' --dry-run --Werror --style=file 'Source\GrimrockPrototype\GrimrockPrototype.cpp'`, en remplaçant le chemin de l’outil |
| Nombreux fichiers changés après `FormatCpp.ps1` | Le script couvre les trois modules complets ; examiner le diff et préserver les modifications utilisateur existantes |
| `GridWorldObjectMIG08` introuvable | Ancien commandlet absent du code courant ; ne pas contourner ce constat en utilisant des binaires anciens ou en lançant `-Apply` |


<a id="captureperfprofile01ps1"></a>
## CapturePerfProfile01.ps1 — Profilage Unreal Insights (PERF-PROFILE01)

**Rôle :** lancer `UnrealEditor.exe -game` avec les canaux
`cpu,frame,bookmark,log`, diriger la sortie vers un `.utrace` local et
produire un JSON de métadonnées après fermeture du jeu.

| Paramètre | Type | Défaut | Fonction |
| --- | --- | --- | --- |
| `-EngineRoot` | string, obligatoire | aucun | Racine UE 5.5.4 contenant `Engine` |
| `-Scenario` | choix | `Baseline` | `Baseline`, `EventFeed`, `Movement`, `Progression` ou `PortraitHUD` |
| `-OutputRoot` | string | `Saved/Profiling/PERF-PROFILE01` | Dossier cible des traces et du JSON |
| `-PreflightOnly` | switch | désactivé | Valide la commande sans démarrer Unreal ni écrire de trace |

**Exemples :**

    .\Scripts\CapturePerfProfile01.ps1 -EngineRoot 'D:\UE_5.5' -PreflightOnly
    .\Scripts\CapturePerfProfile01.ps1 -EngineRoot 'D:\UE_5.5' -Scenario EventFeed

Avant l'exécution, compiler le projet via `ValidateUE.ps1`. Pour délimiter
l'intervalle de gameplay, utiliser les bookmarks dans la console du jeu,
puis fermer le jeu pour finaliser la capture. Le script attend sa fermeture.
Une trace existante avec le même nom ne sera pas écrasée.

**Succès :** un fichier `.utrace` non vide et un fichier de métadonnées `.json`
sont présents. La **validité des timers CPU** reste à vérifier en ouvrant
la trace dans Unreal Insights : une capture seule ne constitue pas un
benchmark. Les fichiers sous `Saved/` restent hors Git.

**Guide des scénarios et analyse :**
[PERF-PROFILE01 — Unreal Insights](Design/PERF_PROFILE01_UNREAL_INSIGHTS_CAPTURE.md).

<a id="documentation-associee-et-maintenance"></a>
## Documentation associée et maintenance

Les documents ci-dessous expliquent les décisions et validations de leurs jalons. Pour les paramètres et précautions d’utilisation courante des scripts, commencer par la présente référence et les `.ps1` concernés.

| Domaine | Documentation complémentaire |
| --- | --- |
| Installation et plugins | [Environnement de développement](Design/DEVELOPMENT_ENVIRONMENT_SETUP.md), [TD07.1 — Dépendances](Design/TD07_1_BUILD_DEPENDENCY_REPRODUCIBILITY.md) |
| Editor et Automation | [TD04.2 — Validation locale](Design/TD04_2_LOCAL_UE_VALIDATION_HARNESS.md), [Fondation des tests](Architecture/TEST_AUTOMATION_FOUNDATION.md) |
| Packaging | [TD04.3 — Cook/package](Design/TD04_3_COOK_PACKAGE_VALIDATION.md) |
| Formatage | [STYLE01 — Baseline C++](Design/STYLE01_CPP_FORMATTING_BASELINE.md) |
| Migration historique | [WORLDOBJ-MIG08](Architecture/WORLDOBJ_MIG08_ASSET_MIGRATION.md) |

D’autres documents citent des scripts ponctuels d’audit ou de réparation, par exemple `RepairItemThrowShurikenAuthority.ps1` ou `ValidateTD078StopCondition.ps1`. Ils sont absents du dossier `Scripts/` audité : ces mentions historiques ne doivent pas être interprétées comme un catalogue d’outils encore disponibles.

À chaque ajout, suppression ou modification d’un script, mettre à jour son statut, ses paramètres et valeurs par défaut, ses prérequis, ses effets sur les fichiers, ses critères de succès, ses exemples et les index. Vérifier aussi que les commandlets et filtres cités existent toujours. Ne pas annoncer une validation UE, un packaging ou une migration uniquement sur la base d’une lecture du code.

**Vérification de cette documentation :** comparaison statique avec les scripts inspectés lors de l'audit initial et recherche de leurs dépendances dans la révision auditée. Aucune exécution PowerShell/UE5.5.4, compilation, migration ou génération de package n’a été effectuée pour cet audit documentaire.


### Contrôle du cook Examiner

Après BuildCookRun, ValidatePackage.ps1 vérifie également 18 ressources natives non vides dans Saved/Cooked/Windows/GrimrockPrototype/Content : le WBP d'examen, sa ligne dynamique, le Pawn, ST_UI, DA_ItemSystem, les cinq définitions de recette, les trois meshes d'armes, les trois textures PBR de l'épée longue et les deux Niagara Systems CPU/GPU. Ce contrôle porte sur la sortie du cook, pas sur les fichiers source. Il ne prouve pas à lui seul le chargement runtime depuis le conteneur. Le jeu n'est pas lancé.
