# ARMEMENT-EDITOR01 — Parité artistique des armements dans l’éditeur de donjon

Date : 31.12.2026 — UE 5.5.4, master. Pilote ARM014, base ARM014.09 / ARMEMENT-AURA01.3.

## 1. Diagnostic

Le lecteur canonique des placements libres existait déjà (ARM-CLEAN06.3Z). Il projetait l’identité, le niveau, le Static Mesh et son transform local, mais pas la finition effectivement résolue ni les effets visuels. Le rendu 3D de l’éditeur utilisait donc seulement les matériaux du mesh. Les transitions de finition et l’aura du catalogue n’atteignaient pas ce contexte.

## 2. Solution

- Le lecteur `FGridEditorLooseItemPreviewReadModel` projette aussi `WeaponFinish` et `VisualEffects` de `FGridResolvedItem`. Une seule autorité : le registre natif configuré dans `DA_ItemSystem`.
- `AGridEditorPreviewObjectActor::InitializeItemPreview` emploie `FGridItemMeshPresentation` et `UGridItemVisualEffectsComponent`, comme le pickup en jeu. Chaque acteur garde ses propres MID transitoires. N1 conserve exactement le matériau natif `MI_StraightSword` ; N2–N5 emploient les six canaux de finition existants.
- Les effets « Always » configurés sont présentés sur les objets libres. Les effets exigeant un état de lumière active restent inactifs : le placement d’édition n’est pas un objet de jeu allumé. L’aura de prestige est attachée directement au mesh avec le transform et la force canoniques. Simulation solo limitée aux mondes Editor et EditorPreview ; PIE et jeu conservent la simulation groupée.
- La case **Show item effects** du panneau TOOLS de l’éditeur de donjon masque uniquement les Niagara des objets. Elle est cochée par défaut, reste valable durant les reconstructions de l’aperçu et n’est pas sérialisée dans les assets de donjon. Texte local Slate (NSLOCTEXT), hors WBP/ST_UI.
- Sélection, survol, collision, placement, transform, identités et processus de reconstruction restent ceux de l’éditeur existant. Les anciens effets sont détruits lors du remplacement et de la suppression de l'aperçu. Les acteurs restent transitoires, réservés à l’éditeur et cachés en jeu.

Aucun nouveau matériau, mesh, texture, système Niagara ou catalogue ; aucun changement des valeurs artistiques, des autres ARM, de la rareté, des pierres, des enchantements, du combat, des sauvegardes, des sons, des impacts, ni des conventions spatiales. Les autres effets déjà configurés deviennent visibles uniquement lorsqu’ils satisfont leur politique d’activation précitée. Pas de scintillement/système de lumière de gameplay ajouté à l’éditeur.

## 3. Recette automatique et manuelle

Tests ciblés : compilation Development Editor, `Grimrock.Editor.Items.ArmamentPreview`, lecteurs canoniques ARM-CLEAN06.3/4X25, ARMEMENT01.6.World et inspection ; la recette vérifie les cinq niveaux, le matériau natif N1, les six paramètres, le transform, le nombre d’effets, les MID indépendants, le masque sans modification des matériaux, sélection, reconstruction, retour N1 et suppression. Le test RHI `Game.UI.Items.Inspection.EditorPlacementGPU` entraîne le monde de type Editor sur des frames moteur distinctes et vérifie l’émission du Niagara de production. Ce test est ajouté au garde-fou Windows InspectionGPU.

Résultats locaux du 31.12.2026 : compilation Development Editor réussie ; 12 tests ciblés réussis sans avertissement ni échec (`Saved/Automation/TD04/TD04-20261231-091555`). RHI réel : 1/1 réussi, 31 particules émises en 2,00 s de simulation Editor (`TD04-20261231-091719`). Le premier banc RHI synchrone était erroné : il répétait le même compteur de frame moteur, et a été corrigé pour utiliser des frames distinctes. Les cinq fichiers natifs modifiés par le propriétaire gardent exactement leurs empreintes SHA-256 ; les trois suppressions locales de pièges sont également conservées.

### Réception manuelle du propriétaire — 31.12.2026

Recette ARMEMENT-EDITOR01 : **8/8 — acceptée**. Critères transmis par le propriétaire :

- [x] Placer ARM014 au niveau N1 et vérifier son apparence texturée.
- [x] Faire progresser ARM014 de N1 à N5 depuis l'inspecteur d'objet.
- [x] Vérifier la progression des finitions et de l'aura.
- [x] Désactiver puis réactiver Show item effects à N5.
- [x] Revenir à N1 et vérifier la disparition complète de l'aura.
- [x] Déplacer, sélectionner, orienter puis supprimer l'épée.
- [x] Vérifier un autre armement.
- [x] Lancer PIE et vérifier la cohérence de la présentation en jeu.

La réception manuelle porte sur les huit critères ci-dessus ; elle ne constitue pas une nouvelle recette artistique de chacun des autres ARM ni un contrôle manuel distinct d'un objet non ARM. La couverture automatique de la parité et du cycle de vie des aperçus demeure acquise.

Le commit d'implémentation `5c3b015578e7f6609e322b715e448d4d23b4e1c3` a obtenu les quatre statuts Windows SUCCESS (SilentTask, LocalAuto, InspectionGPU, InspectionPIE). Suite Grimrock : 2 067 réussis sans avertissement, 49 réussis avec avertissements, 0 échec, 0 non exécuté. RHI atelier, prestige et placement Editor : 3/3 sans avertissement ; PIE : 1/1 avec avertissement.

Utiliser la vue Perspective en mode Lit et le viewport Realtime actif pour observer l’animation. Le test RHI vérifie la simulation dans un vrai monde de type Editor isolé ; il ne vaut pas acceptation visuelle dans la carte de travail du propriétaire.

**État : validé et clos — recette manuelle 8/8.** La recette ARM014.09 et celle de l’atelier ARMEMENT-AURA01.2 demeurent acquises. Les modifications locales du propriétaire sont hors périmètre.
