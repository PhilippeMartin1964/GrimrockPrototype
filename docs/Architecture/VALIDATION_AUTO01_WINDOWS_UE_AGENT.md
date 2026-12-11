# VALIDATION-AUTO01 — Validation locale automatisée UE 5.5.4

**État depuis CLEANUP06.** La validation permanente exécute Development Editor, Shipping et Grimrock dans le worktree dédié. Elle publie `UE5.5.4/SilentTask` et `UE5.5.4/LocalAuto` sur le SHA exact.

## Objectif et principes

Ce dispositif exécute, sans intervention manuelle quotidienne, la compilation Unreal Engine 5.5.4 et les tests Automation du projet. Le dépôt est public ; nous n'utilisons **pas** de runner GitHub Actions auto-hébergé sur votre ordinateur personnel.

L'exécuteur est une **tâche planifiée Windows**, sous votre compte habituel. Il contacte seulement `origin/master` et GitHub par les outils `git` et `gh`. Il n'accepte aucune instruction entrante provenant d'une pull request.

Les engagements sont les suivants :

- **Une seule branche de développement :** `master`.
- **Sources de jeu en C++ ;** Unreal et les assets constituent la présentation et les données de production.
- **Aucune modification de votre copie de développement** `D:\Development\GrimrockPrototype` par l'agent, hormis les références Git mises à jour par `fetch`.
- **Worktree de validation indépendant :** `D:\Development\GrimrockPrototype_UEValidation`.
- **Pas de commande destructive** `git reset --hard` ou `git clean` ; refus des worktrees contenant des modifications imprévues.
- **Résultats publiés sur GitHub :** statut `UE5.5.4/LocalAuto` pour chaque commit testé et issue en cas d'échec.
- **Confidentialité :** journaux complets conservés localement. Les issues du dépôt public ne reçoivent que des informations techniques extraites d'une liste blanche.

## Fonctionnement automatique

1. Le Planificateur de tâches déclenche `Scripts/UEValidationBootstrap.ps1` environ toutes les trois minutes, tant que l'ordinateur est allumé et que votre session est ouverte.
2. Le bootstrap vérifie le dépôt d'origine, exécute `git fetch --no-tags --no-write-fetch-head origin master`, extrait `UEValidationAgent.ps1` depuis **le SHA exact de `master`**, puis contrôle sa syntaxe avant de l'exécuter. Si `origin/master` avance entre les deux lectures, le cycle suivant charge le nouvel agent. Le bootstrap et l’agent relisent la référence `origin/master`. L’option `--no-write-fetch-head` réserve `FETCH_HEAD` aux opérations Git interactives du checkout utilisateur.
3. L'agent protège le worktree, récupère le commit demandé et initialise `ThirdParty/Lua54` par `git submodule update --init`.
4. Il vérifie la présence des sources Lua `onelua.c`, `lua.h`, `lauxlib.h` et `lualib.h`, puis récupère les assets Git LFS.
5. Il lance `Scripts/ValidateUE.ps1` dans un processus PowerShell distinct, **sans fenêtre persistante**, pour compiler Development Editor et Shipping, puis exécuter les tests `Grimrock`. Avant `success`, il vérifie le code retour, la phase `SUCCESS`, la propreté du worktree et la révision effectivement testée.
6. Il publie `pending`, puis `success` ou `failure` sur GitHub, avec un rapport limité en cas d'échec.
7. Un même commit déjà validé n'est pas relancé inutilement. Les erreurs d'infrastructure transitoires sont réessayées au prochain cycle.

**Important :** l'agent applique automatiquement les nouvelles versions de `UEValidationAgent.ps1`. La mise à jour du bootstrap lui-même ou des paramètres de la tâche peut exceptionnellement nécessiter une réinstallation.

## Prérequis

- Windows 11, Unreal Engine **5.5.4** sous `D:\UE_5.5`, outils C++ Visual Studio et Windows SDK adéquats.
- `git`, Git LFS et GitHub CLI (`gh`) accessibles depuis la session Windows exécutant la tâche.
- Authentification GitHub CLI avec les autorisations nécessaires aux statuts et aux issues.
- Espace disque suffisant pour les assets Git LFS, les binaires, les données intermédiaires et les rapports.
- Ordinateur allumé et session Windows ouverte ; pas de privilège SYSTEM.

### Installation initiale — déjà réalisée

```powershell
cd D:\Development\GrimrockPrototype
git status --short
git pull --ff-only origin master
.\Scripts\InstallUEValidationAgent.ps1 -EngineRoot D:\UE_5.5
```

L'installateur contrôle les prérequis, la syntaxe PowerShell et l'appartenance de la tâche, puis l'enregistre de manière idempotente. Il détecte les options réellement disponibles de `New-ScheduledTaskSettingsSet` et n'utilise plus les paramètres de batterie incorrects. Le bootstrap s'exécute en arrière-plan.

Cette procédure n'est **pas** à répéter lors de chaque nouveau commit.

### Consulter le dispositif

```powershell
Get-ScheduledTask -TaskName 'GrimrockPrototype-UEValidation' | Get-ScheduledTaskInfo
Get-Content "$env:LOCALAPPDATA\GrimrockPrototype\UEValidationAgent\Bootstrap.latest.log" -Tail 40
Get-Content "$env:LOCALAPPDATA\GrimrockPrototype\UEValidationAgent\Agent.latest.log" -Tail 70
```

Les fichiers des sessions sont dans `%LOCALAPPDATA%\GrimrockPrototype\UEValidationAgent\Runs`. Les journaux comprennent les erreurs du compilateur, de l'éditeur Unreal et des tests Automation. Le tableau de bord GitHub affiche `UE5.5.4/LocalAuto`, accompagné d'une issue `[UEValidation]` lorsqu'un commit échoue.

## VALIDATION-CLEANUP01 — Rétention des sessions

L'agent ne conserve que la session référencée par `state.json`. Après écriture atomique de cet état et sous le mutex existant, il supprime les anciens sous-répertoires de `Runs` dont le nom correspond exactement au format généré par l'agent. Le chemin conservé doit exister dans `Runs`. Les chemins inconnus, liens/jonctions, dépôts Git imbriqués et racines moteur, projet et worktree sont protégés. Un refus est journalisé et le nettoyage est retenté sur le chemin de commit déjà traité. Aucune archive ni copie de sécurité n'est créée.

Le worktree permanent reste sur D: ; l'état et la dernière session restent dans LOCALAPPDATA. Les données de récupération préexistantes, les sauvegardes joueur et les autres données hors `Runs` ne sont pas concernées. Les anciens scripts versionnés de `AgentVersions` sont également supprimés, sauf le script actif, les fichiers inconnus et les versions écrites depuis le début du cycle (concurrence éventuelle avec le bootstrap). Un agent invoqué manuellement depuis un chemin non versionné ne les supprime pas. Après une validation ayant vérifié le worktree et exécuté les tests de rétention, les sorties automatiques `Saved/Packaging/InspectionCook/<SHA>` sont supprimées définitivement si elles ne contiennent aucun fichier suivi ; les journaux du dernier run restent disponibles. Les packages manuels et les caches de compilation ne sont pas concernés.

`Scripts/TestUEValidationRetention.ps1` vérifie la fonction de production sur des données synthétiques jetables, avant la compilation de chaque nouveau SHA. La recette locale consiste à vérifier le test, le marqueur `[VALIDATION-CLEANUP01]` dans `Agent.latest.log` et le nombre de sessions dans `Runs`.

## Diagnostics et sécurité

En cas d'erreur de compilation, l'issue publique peut afficher **le nom de fichier source, le numéro de ligne et un code MSVC**. Pour Automation, seuls des noms de tests `Grimrock.*` contrôlés et des compteurs d'échecs sont autorisés. Le diagnostic de la compétence `Skill_Traps` utilise une liste blanche des identifiants de compétences et des catégories de contrôles.

Les chemins personnels, noms de répertoire utilisateur, extraits bruts de journaux, messages libres et secrets **ne sont pas publiés**. Les codes d'erreurs de préparation distinguent notamment `WORKTREE_REGISTRATION`, `WORKTREE_DIRTY`, `LFS`, `GITHUB_AUTH`, `GIT` et `OTHER`.

L'agent refuse un checkout si le worktree n'appartient pas au bon dépôt ou présente des changements inattendus. Un échec d'authentification ou de réseau n'autorise pas à supprimer les données pour réessayer.

**Attention :** le bootstrap exécute les fichiers PowerShell présents sur `master`. Les droits d'écriture de cette branche doivent donc rester strictement protégés. Aucune PR non fiable ne doit être exécutée.

## Authoring et diagnostics

Les échecs produisent un diagnostic. Les anciennes écritures automatiques de `DA_Skill_Traps.uasset` et des matériaux d’huile ont été retirées. Les commandlets `RPGSkillCatalogAuthoring -SkillId=Skill_Traps` et `GridOilSurfaceMaterialAuthoring` restent disponibles pour un authoring explicite dans un environnement isolé. Inspecter le diff binaire et valider les cibles concernées avant toute publication d’assets. L’historique ci-dessous décrit les interventions déjà réalisées.

## Historique des correctifs du 4 novembre 2026

| Jalon | Problème résolu |
|---|---|
| VALIDATION-AUTO01.1 | Paramètres de batterie incorrects ; installation idempotente, contrôle syntaxique et journalisation. |
| VALIDATION-AUTO01.2 | Suppression des deux fenêtres PowerShell persistantes. |
| VALIDATION-AUTO01.3 | Publication de diagnostics techniques filtrés, sans fuite des journaux. |
| VALIDATION-AUTO01.4 | Normalisation des chemins Git Windows et bootstrap de mise à jour automatique. |
| VALIDATION-AUTO01.5 | Initialisation automatique du sous-module Lua 5.4.8 avant compilation. |
| VALIDATION-AUTO01.6 / .6A | Réalignement de deux tests historiques et correction du script de diagnostic des compétences. |
| VALIDATION-AUTO01.7 | Réparation ciblée du DataAsset `Skill_Traps`, puis retour à une validation UE complète réussie. |
| ARMEMENT01.17.1.4 | Projection de l'huile et génération des deux matériaux Unreal ; **validation UE/Automation réussie** sur `26e4741e` ; acceptation visuelle RHI encore ouverte. |

## Limites de la validation

Une compilation et des tests Automation réussis prouvent le respect des assertions exécutées, **pas** l'apparence finale d'un effet graphique. Le test visuel de l'huile nécessite soit une capture automatisée avec RHI, soit une recette PIE représentative. La vue 3D, l'éclairage des torches, les reliefs du sol et les lisières doivent encore être examinés avant de déclarer l'apparence artistique définitive.

L'agent ne doit ni lancer automatiquement une traduction anglaise ni réécrire des matériaux existants sans jalon explicite.

## Arrêt et désinstallation

```powershell
Disable-ScheduledTask -TaskName 'GrimrockPrototype-UEValidation'
.\Scripts\UninstallUEValidationAgent.ps1
```

Les journaux et données de travail ne sont pas effacés automatiquement.

## Références

- [Configuration des runners GitHub](https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners).
- [Sécurisation de GitHub Actions](https://docs.github.com/en/actions/reference/security/secure-use).
- `Scripts/ValidateUE.ps1` et `Scripts/README.md` — référence opérationnelle du projet.


## Résultat de validation du rendu d'huile — 4 novembre 2026

Le commit `26e4741e19c5b6cee0e42b65282758ed75b9aed2` affiche **`Build + Automation OK (Grimrock)`**, après la génération et le push Git LFS automatiques des deux matériaux Unreal natifs. Tous les cinq tests ARMEMENT01.17.1.4 sont inclus dans cette validation complète, sans aucun autre asset modifié.

Le résultat ne constitue **pas** une acceptation de l'apparence réelle dans une scène PIE avec RHI. Les tests utilisent `-NullRHI` : une capture de l'huile sous éclairage est encore nécessaire pour la validation artistique, qui doit être automatisée conformément aux règles du projet.


## Worktree de validation modifié

L’agent refuse tout worktree de validation modifié, y compris les anciens lots d’huile, de catalyseurs ou d’upgrade Visual Studio. Pour diagnostiquer `WORKTREE_DIRTY`, inspecter `git status --short` dans le worktree dédié. Conserver une sauvegarde vérifiée des fichiers utiles avant toute restauration ciblée. Les anciennes copies du dossier `Recovery` restent disponibles.

## VALIDATION-AUTO01.11 — Exécution Windows sans fenêtre console (5 novembre 2026)

La tâche planifiée `GrimrockPrototype-UEValidation` ne doit plus lancer directement
`powershell.exe` : `-WindowStyle Hidden` peut faire apparaître brièvement une console.
Son action est remplacée par `%SystemRoot%\System32\wscript.exe //B //Nologo`,
qui exécute `UEValidationSilentLauncher.vbs` **sans fenêtre** depuis
`%LOCALAPPDATA%\GrimrockPrototype\UEValidationAgent`.

Le lanceur passe l'ancien appel PowerShell **inchangé** à
`WScript.Shell.Run(Command, 0, True)` : `0` masque la fenêtre et `True`
attend la fin du bootstrap/compilation/tests. Cela conserve
`MultipleInstances=IgnoreNew` et propage le code de retour à la tâche.

**Migration automatique :** au prochain déclenchement de l'ancien
PowerShell, le bootstrap stable récupère sur `master` la version de l'agent
associée au SHA courant. L'agent extrait également
`Scripts/UEValidationSilentTask.ps1` de **ce même SHA**, vérifie sa
syntaxe PowerShell, puis :

1. identifie la tâche **racine exacte** et son action PowerShell existante ;
2. vérifie qu'elle lance bien le bootstrap de ce dépôt ;
3. crée le lanceur dans son propre répertoire local et exécute un
   `--self-test` WSH/PowerShell **avant** de changer l'action ;
4. remplace **uniquement l'action** via `Set-ScheduledTask -Action`, sans
   toucher au déclencheur de trois minutes, au compte, aux autres paramètres
   ni au checkout de développement ; relit et vérifie la nouvelle action ;
5. tente de rétablir l'ancienne action en cas d'échec de la migration ;
6. publie le statut GitHub indépendant `UE5.5.4/SilentTask` sur le SHA
   traité : `success` = action `wscript` installée et relue ;
   `failure` = migration non confirmée. Les journaux restent privés.

La migration ne demande **ni `git pull` ni réinstallation manuelle**.
Lors d'une future installation explicite, `InstallUEValidationAgent.ps1`
utilise directement le même helper ; `-CheckOnly` ne crée aucun lanceur.
Si Windows Script Host est désactivé par stratégie, le self-test bloque
la migration sans supprimer l'ancienne action.

**Limite de la preuve :** un `UE5.5.4/SilentTask=success` confirme l'action
du Planificateur et son auto-test, pas une observation visuelle du bureau.
L'instance déjà en cours lors du changement peut continuer avec l'ancien
contexte. `UE5.5.4/LocalAuto` prouve séparément compilation + Automation.


## VALIDATION-AUTO01.12 — Diagnostics déterministes des échecs UE (5 novembre 2026)

Le commit `b24e80d8` de `ARMEMENT01.17.3C` a publié une issue de
validation (code 1) **sans erreur C++ ni test identifié**. Cela ne
prouve ni que les tests ont échoué ni que l’éditeur Unreal a démarré :
les anciens diagnostics ne couvraient pas le linker, les phases
pré-rapport ou les retours non nuls sans index Automation.

Le harness `ValidateUE.ps1` consigne désormais dans le seul dossier
privé de session `Automation/Validation.stage` une phase appartenant à
une liste blanche : `PREFLIGHT`, `BUILD_STARTED`, `BUILD_OK`,
`AUTOMATION_STARTED`, `AUTOMATION_PROCESS_EXITED`,
`AUTOMATION_REPORT_MISSING`, `AUTOMATION_REPORT_READING`,
`AUTOMATION_REPORT_OK`, `AUTOMATION_NO_TESTS`,
`AUTOMATION_TESTS_FAILED`, `AUTOMATION_EXIT_NONZERO` ou `SUCCESS`.

L’agent reporte exclusivement cette étiquette dans l’issue GitHub
et reconnaît les codes linker `LNKxxxx`, les diagnostics C++ habituels,
la catégorie `UHT_ERROR` et la catégorie `CRASH_OR_UNHANDLED_EXCEPTION`.
Les journaux natifs, messages complets, chemins privés et traces mémoire
ne quittent **jamais** le PC. Aucune application Unreal ni fenêtre
supplémentaire n’est lancée.

Une tentative de publication `failure` peut auparavant laisser le
statut `LocalAuto` bloqué sur `pending` malgré une issue enregistrée.
L’agent réalise désormais au maximum deux nouvelles tentatives de
publication du **même statut**, après l’issue, sans réexécuter la suite.

C’est une étape instrumentale : elle n’assimile pas le code 1 à un échec
métiers, ne désactive aucun test et n’affecte aucun asset artistique.
Le nouvel état doit être relu sur le SHA exact après exécution automatique.


Le marqueur `BUILD_FAILED` est explicite lorsque Build.bat retourne un
code non nul. Le processus `UnrealEditor-Cmd` enregistre également
son code de sortie entier dans `Automation.exitcode`, conservé en local ;
l'issue ne peut publier que la valeur numérique validée. Le statut
`UE5.5.4/LocalAuto` distingue maintenant `BUILD` et `AUTOMATION`
plutôt que de qualifier indistinctement toutes les erreurs de « TESTS ».


### Rapport Automation absent : suivi contrôlé dans les logs

Lorsque `UnrealEditor-Cmd.exe` termine sans `index.json`, l'agent
recherche dans le journal privé les marqueurs officiels `Test Started`,
`Test Completed` et `TEST COMPLETE. EXIT CODE`. Il publie, si
présents, **uniquement** le dernier chemin de test correspondant à
`Grimrock.[A-Za-z0-9_.]`, un état borné (SUCCESS/FAILED/ERROR/PASSED/ABORTED)
et le code numérique de fin de suite. Il signale aussi les catégories
`FATAL_OR_ASSERTION` et `ENSURE_CONDITION_FAILED`, mais jamais les
lignes réelles, traces, messages d'exception ou chemins personnels.
Cette collecte distingue un crash pendant un test d'un arrêt avant les
tests. Elle ne réinterprète pas arbitrairement un retour 3 comme un
échec de test.

Documentation officielle : https://dev.epicgames.com/documentation/unreal-engine/review-test-results-in-unreal-engine


## Validation RHI ciblée — studio d'examen

Les commits modifiant les sources du studio, ses tests, le composant VFX commun, WBP_ItemExamination ou le parcours d'inventaire/initialisation utilisé par PIEEvidence (GridInventoryWidget, GrimrockPartyPawn, GridPartyInventoryComponent, L_Dungeon et ses deux DataAssets de fixture) déclenchent, après Editor + Shipping + Grimrock, un second passage du harness existant avec `-SkipBuild -UseRHI`. Le filtre est une liste fixe de trois tests (`ParityEvidence`, `StudioEffectsGPU`, `StudioLightingGPU`) ; aucune commande externe n'est interprétée. L'agent publie `UE5.5.4/InspectionGPU` sur le SHA exact, avec vérification du succès des trois tests, du HEAD et de la propreté du worktree. `LocalAuto` ne devient success pour ces commits qu'après ce passage. Captures et journaux restent privés dans le UserDir isolé ; seuls les noms autorisés des tests et diagnostics filtrés remontent. Le lancement RHI peut solliciter le GPU et ouvrir le viewport de test. Un quatrième passage indépendant, Game.UI.Items.Inspection.PIEEvidence, ouvre L_Dungeon en PIE, finalise un personnage à partir des DataAssets de production, ajoute les objets de recette, ouvre Examiner par l'action contextuelle de l'inventaire, lit la cible UMG et vérifie la libération du monde de prévisualisation. Son statut distinct UE5.5.4/InspectionPIE ne passe à success qu'après le rapport Automation exact. Le test utilise le -UserDir isolé et un slot dédié ; il supprime ce slot après FEndPlayMapCommand. ValidateUE.ps1 vérifie ensuite l'absence de sauvegarde résiduelle et l'empreinte inchangée des sauvegardes réelles. Les journaux et captures restent privés. Aucun changement du Planificateur, des sauvegardes utilisateur ou des paramètres moteur. Le cook et la recette Shipping restent distincts.


### Isolation des processus RHI (incident f1155fe7)

L'issue #246 signale un arrêt fatal d'UnrealEditor-Cmd (sortie 3, rapport Automation absent) après le passage normal Editor + Shipping + Grimrock. Le diagnostic initial ne désignait aucun test RHI. Chaque test d'inspection s'exécute désormais dans un processus et un UserDir distincts, avec le nom du test dans la phase et le statut GPU. L'ordre commence par StudioLightingGPU, puis StudioEffectsGPU, puis ParityEvidence (viewport de comparaison). Les trois réussites demeurent obligatoires ; aucun seuil ni test n'est supprimé. L'agent peut aussi reconnaître les trois chemins de test GPU dans les traces et publier des catégories de crash fixes et des sites source strictement bornés. Aucun journal brut, dump, chemin utilisateur ou trace de pile ne quitte le PC. Le filtre de déclenchement inclut le script de l'agent lui-même pour que cette correction soit effectivement testée. Cette isolation est une mesure de diagnostic et de robustesse, pas une preuve de correction du crash initial.


### Gate indépendante PIE — Examiner depuis l'inventaire

La gate UE5.5.4/InspectionPIE exécute Game.UI.Items.Inspection.PIEEvidence dans un nouveau processus RHI après les trois tests InspectionGPU. Elle vérifie le chemin réellement utilisé par le joueur : L_Dungeon, personnage finalisé avec DA_Race_Human et DA_Class_Warrior, objets injectés dans son inventaire, action Examine, widget UGridItemExaminationWidget, cible rectangulaire avec pixels non noirs, capture écran et destruction du monde GamePreview à la fermeture. Le test écrit uniquement dans un slot GrimrockInspectionPIEFixture sous le UserDir propre au processus. Après FEndPlayMapCommand, GridAutomationSaveIsolation::DeleteOwnedSlot supprime ce slot ; le harness refuse toute sauvegarde .sav résiduelle et compare l'inventaire SHA-256 des sauvegardes du checkout utilisateur avant/après. LocalAuto reste en attente tant que cette gate n'a pas fourni son rapport de succès sur le SHA exact.


### Contrôle cook / package Shipping de l'examen

Un commit modifiant Scripts/ValidatePackage.ps1 déclenche un BuildCookRun Shipping après les autres portes applicables. Le script est celui du worktree de validation, l'archive est sous Saved/Packaging/InspectionCook/<SHA> et les journaux restent privés dans le RunDir. Le statut UE5.5.4/InspectionCook exige le code de sortie 0, les marqueurs des 18 ressources Examiner cuites et de tous les packages du registre des objets, le marqueur package final, le SHA exact et un worktree Git propre. LocalAuto n'est success qu'après ce contrôle. Les noms de ressources manquantes ne remontent que s'ils appartiennent à la liste fixe du test. Le coût en temps et espace disque justifie ce déclenchement ciblé et non un packaging sur chaque commit. Aucun lancement du jeu, aucune modification du checkout utilisateur ni des sauvegardes. Depuis VALIDATION-CLEANUP01, les sorties de packaging automatique sont temporaires et supprimées après la validation ; seuls les journaux du dernier run sont conservés. Les packages de recette manuelle sont hors de ce périmètre.

**VISU-STUDIO01.5 :** les trois anciens tests GPU du studio artificiel sont remplacés par `Game.UI.Items.Inspection.WorkshopGPU` (viewport de l'atelier, cinq objets). Le statut InspectionGPU reste obligatoire sur les changements concernés ; InspectionPIE vérifie désormais la salle native publiée et le retour au jeu, plus le repli icône sans caméra (historique, remplacé par le refus propre dans EXAMINATION-UI01.1B). Les anciens noms des tests dans les comptes rendus historiques ne sont plus exécutables. Les gates exact SHA, le worktree isolé, la compilation Shipping et la preuve de succès de chaque rapport sont inchangés.
