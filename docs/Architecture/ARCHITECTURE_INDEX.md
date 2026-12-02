# Index de l’architecture

[Vue du projet](PROJECT_SYNTHESIS.md) · [carte textuelle](Maps/GRIMROCK_PROJECT_MAP.md) · [carte Mermaid](Maps/GRIMROCK_PROJECT_MAP_MERMAID.md) · [dette technique](TECHNICAL_DEBT_REGISTER.md).

| Domaine | Référence |
| --- | --- |
| Modèle de données global | [DataModel.svg — entité-relation](DataModel.svg), [description et sources](DataModel.md) |
| Éditeur, niveaux et runtime | [Séparation Editor/Runtime](../Architecture_Runtime_Editor_Split.md), [LevelAsset](../Architecture_LevelAsset_Editor_Runtime.md) |
| Objets et armement | [Modèle détaillé des objets](DataModel.md#modèle-relationnel-détaillé-des-objets--architecture-active), [UML objets](InventoryItemsUML.svg), [règles normatives](ARM_CLEAN06_ITEM_SYSTEM_NORMATIVE.md), [édition](../Design/ARM_CLEAN06_ITEM_AUTHORING_CONTRACT.md), [bilan OPT01](ITEM_ARCHITECTURE_OPT01.md) |
| Groupe, combat, RPG et état durable | [Carte des responsabilités](Maps/GRIMROCK_PROJECT_MAP.md), [spécifications de design](../Design/README.md) |
| Présentation | [Architecture UI](../Design/UI_ARCHITECTURE_CURRENT.md), [contrat UMG](../UI_UMG_PRESENTATION_CONTRACT.md), [localisation](../UI_WBP_LOCALIZATION_WORKFLOW.md) |
| Outillage | [Validation Windows](VALIDATION_AUTO01_WINDOWS_UE_AGENT.md), [scripts](../SCRIPTS_REFERENCE.md) |
| Historique et preuves | [ARM-CLEAN06](../History/ARM_CLEAN06.md), [consolidation](../Technical/Consolidation.md) |

Le modèle ARM-CLEAN06 est implémenté. Les trois noms de classes réattribués et les redirections de CLEANUP04-D.16 font partie de la compatibilité courante. ITEM-ARCHITECTURE-OPT01 est clôturé. Les anciens diagrammes restent accessibles par les liens historiques du modèle réel, sans constituer une référence active.
