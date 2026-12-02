# ITEM-ARCHITECTURE-OPT01 — simplification des objets inventoriables

## Décision et périmètre

Reprise autorisée par le propriétaire le 02.12.2026 après analyse de InventoryItemsUML.svg. Base exacte `9ab4423c1ac078f5753df67425e42ab5c1bfef22` : SilentTask et LocalAuto success. Le chantier ARM014 reste suspendu au profit de cette optimisation ciblée. [UML actuel](InventoryItemsUML.svg) et [UML cible](InventoryItemsUML_Target.svg) restent distincts. La cible exprime les responsabilités et chemins de lecture souhaités, pas un nombre arbitraire de types ni une nouvelle autorité de données.

Conserver le contrat normatif ARM-CLEAN06, le registre DA_ItemSystem, l'identité ItemId / RuntimeObjectId, FGridItemInstance, FGridResolvedItem, les quatre catalogues, les réserves dépensées, les niveaux ARM N1–N20 / non ARM N0, la possession unique, les deux Readables, SaveGame v27, les redirections et les assets utilisateur. C++ comportement, Designer présentation. Aucun changement mécanique, de rendu ou de persistance par opportunisme.

## Lots et portes

| Lot | Objectif | Critère de sortie |
|---|---|---|
| OPT01.1 | Résoudre une fois par lecture | Réutiliser l'objet déjà résolu dans les projections ; commencer par inspection, puis contrôler les autres chemins réels par lots ciblés. Aucun cache global ni compteur permanent. |
| OPT01.2 | Projections minimales | Supprimer uniquement les types/adaptateurs sans responsabilité distincte après inventaire de leurs consommateurs ; préserver formatage UI et contrôles d'exécution. |
| OPT01.3 | Accès direct | Mesurer les recherches réellement coûteuses ; index transitoires seulement si justifiés, invalidation et actualisation de l'atelier couvertes. |
| OPT01.4 | Héritage | Étudier MaxStack commun et ActionBindings unique ; GenericStackable et Consumable supprimables seulement si classification, données et références natives sont préservées. |
| OPT01.5 | Actions et présentations | Étudier une forme authorée unique, sans recopier les valeurs mécaniques ARM dépendantes du niveau dans les actions ; préserver capacités, effets, réactions et contrôle de source physique. |
| OPT01.6 | Clôture | Parité fonctionnelle et artistique, schéma/persistance, tests Windows, diagramme réel actualisé, aucun résidu inutile. |

Les lots .1 à .3 n'autorisent aucune modification de schéma réfléchi ni d'asset natif. .4 et .5 demandent une décision explicite sur la conversion avant toute écriture, un inventaire des références/consommateurs, une preuve de parité sur copies isolées et une stratégie native de compatibilité. Ne pas ajouter des types transitoires ou maintenir deux architectures définitives. Pour chaque lot : commit atomique sur master, parent contrôlé, validations Windows exactes avant suite. Le cook et la recette utilisateur restent distincts de la compilation Shipping.

## OPT01.1A — inspection : preuve et première correction

Dans FGridItemInspectionReadModel::ResolvePhysical, le premier ResolvePhysicalItem construit Out.Item. L'appel Interaction::Resolve reconstruisait ce même objet, puis projetait actions de consommable et éligibilité au lancer alors que seule bCanRead était lue. ResolveArmorReserveForInstance appelait ensuite ResolveItem pour les objets protégés. Les trois appels à la résolution de définition sont donc présents sur le chemin d'une protection ; deux sans protection. Cela ne constitue pas une mesure CPU.

Le présent lot extrait le prédicat CanRead de FGridItemInteractionReadModel, réutilisé par Project et par inspection sur Out.Item. Il conserve exactement la règle override d'instance / corps non vide du ReadableContentAsset / bReadable / texte canonique. L'inspection réutilise le ProjectArmorReserve existant avec le même Out.Item, sans ajouter de résolveur ni de structure. Le garde identité/niveau et les réserves négatives restent refusés par ProjectArmorReserve ; les règles de réserve sont inchangées. ResolveDefault / ResolveExact ne changent pas. Aucun changement de permission d'exécuter une action, aucune suppression de l'API publique d'armure.

Résultat structurel pour ResolvePhysical : 1 résolution au lieu de 2 ou 3 ; aucune projection QuickItem ni préflight lancer pour déterminer la lecture. Ceci ne revendique pas une résolution unique pour toute l'UI ou tout le combat : les autres chemins sont à traiter ensuite. Le test existant Grimrock.Items.Inspection.Capabilities est renforcé : comparaison avec la lecture directe de réserve physique et magique, réserve invalide sans valeur résiduelle, texte d'instance et asset de lecture vide/non vide, identité invalide. Les tests d'inspection et PIE existants restent actifs. Validation Windows du SHA publié indispensable avant OPT01.1B.
