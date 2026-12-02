[CmdletBinding()]
param(
    [string]$PoPath,
    [string]$CsvPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ProjectRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path

if ([string]::IsNullOrWhiteSpace($PoPath)) {
    $PoPath = Join-Path $ProjectRoot "Content\Localization\Game\en\Game.po"
}

if ([string]::IsNullOrWhiteSpace($CsvPath)) {
    $CsvPath = Join-Path $ProjectRoot "Localization\Source\UI.csv"
}

if (-not (Test-Path -LiteralPath $PoPath -PathType Leaf)) {
    throw ("English PO file not found: {0}" -f $PoPath)
}

if (-not (Test-Path -LiteralPath $CsvPath -PathType Leaf)) {
    throw ("UI localization CSV not found: {0}" -f $CsvPath)
}

function ConvertTo-PoQuoted {
    param([Parameter(Mandatory = $true)][string]$Value)

    return $Value.Replace("\", "\\").Replace('"', '\"').Replace([string][char]13, "\r").Replace([string][char]10, "\n")
}

# Keep this script ASCII-only for Windows PowerShell 5.1 compatibility.
# French source text is read from UI.csv as UTF-8 using stable keys.
$TranslationsByKey = [ordered]@{
    "CharacterCreation.Attribute.Dexterity" = "Dexterity"
    "CharacterCreation.Gender.Female" = "Female"
    "CharacterCreation.Gender.Male" = "Male"
    "CharacterCreation.Identity.Title" = "Character Identity"
    "CharacterCreation.Wizard.Step.Summary" = "Summary"
    "CharacterCreation.Summary.State.Ready.Create" = "Ready to create character."
    "Status.Control.BlockTranslation" = "Grid movement is blocked."
    "Status.Duration.Rounds" = "{Count} {Count}|plural(one=round,other=rounds)"
    "Status.Duration.Turns" = "{Count} {Count}|plural(one=turn,other=turns)"
    "Status.Tooltip.Duration" = "Duration: {Duration}"
    "Status.Tooltip.PeriodicDamage" = "Periodic damage active."
    "Interaction.Button.Push" = "Push button"
    "Interaction.Door.Open" = "Open door"
    "Interaction.Item.Take" = "Take"
    "Interaction.Lock.Locked" = "The lock is locked."
    "Interaction.Readable.Read" = "Read"
    "Interaction.Receptacle.PlaceItem" = "Place item"
    "Combat.Action.Unavailable.StatusBlocksSpells" = "A status effect prevents spell use."
    "Combat.EndTurn.EnemyTurn" = "Enemy turn"
    "Combat.Hotbar.EmptyTooltip" = "Drop an inventory item, spell, or ability here."
    "Combat.Hotbar.Tooltip.Cost" = "Cost: {Cost}"
    "Combat.Initiative.Round" = "ROUND {Round}"
    "Combat.Resource.ActionPoints" = "AP {Current} / {Maximum}"
    "Combat.State.Active" = "ACTIVE"
    "Combat.Targeting.Invalid.OutOfRange" = "This cell is out of range."
    "Inventory.Bag.Weight" = "Weight: {Current} / {Maximum}"
    "Progression.Skill.AllocationFailed" = "Skill allocation failed."
    "Progression.Skill.CancellationFailed" = "Skill allocation cancellation failed."
    "SaveLoad.Slot.Available" = "Available"
    "SaveLoad.Slot.Numbered" = "Save {Index}"
    "SaveLoad.Slot.Primary" = "Primary save"
    "SaveLoad.Slot.Unavailable" = "Unavailable"
    "Spellbook.Fallback.DefinitionUnavailable" = "Spell definition unavailable."
    "Spellbook.School.Fire" = "Fire"
    "Recruitment.Activation.CandidateNotFound" = "This companion is no longer available in the reserve."
    "Recruitment.Activation.InvalidCandidate" = "This companion cannot be recruited because its data is invalid."
    "Recruitment.Activation.PartyFull" = "The party is full. This companion remains available in the reserve."
    "Recruitment.Registration.IdentityCollision" = "This companion conflicts with a character already registered."
    "Recruitment.Registration.InvalidDefinition" = "This companion's data is invalid."
    "Recruitment.Registration.InvalidInventory" = "The party is not available to prepare this companion."
    "Combat.Targeting.SelectDungeonCell" = "Select a dungeon cell."
    "Interaction.Throw.Failed" = "Throw failed."
    "Interaction.Throw.NoActiveLevel" = "No active level."
    "Interaction.Throw.NoTargetUnderCursor" = "No throw target under the cursor."
    "Interaction.Throw.TooHeavy" = "Too heavy: {Weight} kg (maximum {MaximumWeight} kg with Strength {Strength})."
    "Progression.LevelUp.CharacterFallback" = "Character {Index}"
    "Navigation.Tooltip.Escape" = "Menu / Back"
    "Navigation.Tooltip.Inventory" = "Inventory"
    "Navigation.Tooltip.Skills" = "Skills and Talents"
    "Navigation.Tooltip.Crafting" = "Crafting"
    "Navigation.Tooltip.Map" = "Map"
    "Navigation.Tooltip.Journal" = "Journal"
    "Navigation.Tooltip.Help" = "Help / Codex"

    # ARMEMENT-INSPECTION02.5B.9A: examination labels and reused runtime facts.
    # EXAMINATION-UI01.3A: shared action-row vocabulary only.
    "Combat.Cost.ActionPoints" = "{ActionPoints} AP"
    "Talent.Detail.Target" = "Target:"
    "Talent.Detail.ItemCost" = "Items consumed:"
    "Talent.Detail.AreaRadiusCells" = "Radius:"
    "Talent.Detail.CooldownRounds" = "Cooldown:"
    "Talent.Detail.ResolutionCount" = "Resolutions:"
    "Talent.Detail.LineOfSight" = "Line of sight:"
    "Talent.Value.Required" = "Required"
    "Talent.Detail.ManaCost" = "Mana:"
    "Combat.Tooltip.Label.Health" = "Health:"
    "Combat.Tooltip.Label.Damage" = "Damage:"
    "Talent.Detail.Status" = "Status:"
    "Talent.Detail.Status.PhysicalArmorDepleted" = "If physical armor is depleted after damage"
    "Talent.Detail.Status.MagicalArmorDepleted" = "If magical armor is depleted after damage"
    "Talent.Detail.Status.AfterSuccessfulHit" = "After a successful hit"
    "Talent.Target.Self" = "Self"
    "Talent.Target.Ally" = "Self or a living ally"
    "Talent.Target.FirstAxialTarget" = "First target in line"
    "Talent.Target.Cell" = "One tile"
    "Talent.Target.Area" = "An area"
    "Talent.Target.Hostile" = "One enemy"
    "Talent.Target.Party" = "All living party members"
    "Talent.Target.FrontRowParty" = "Living front-row party members"
    "Talent.Target.AllyOrHostile" = "An ally or an enemy"
    # EXAMINATION-UI01.3D: targeted examination mechanics; materialize before native authoring.
    "Talent.Detail.Prerequisite" = "Prerequisite:"
    "Talent.Context.TargetStatus" = "Required target status:"
    "Talent.Detail.Area" = "Area:"
    "Talent.Value.AreaCanAffectAllies" = "May also affect allies"
    "Status.Label.Timed" = "{Name} | {Duration}"
    "Status.Label.StackedTimed" = "{Name} x{Stacks} | {Duration}"
    "Status.Duration.Permanent" = "Permanent"
    "Item.Examination.Action.RemoveStatus" = "Removes up to {Count} status effect(s) from: {Names}"
    "Item.Examination.Action.RemoveDebuffs" = "Removes up to {Count} negative effect(s)"
    "Item.Examination.Action.ScalePerRank" = "{Base} + {Scale} x {Skill} rank"
    "Item.Examination.Action.DamagePerRank" = "+{Scale} damage per {Skill} rank"
    "Item.Examination.Action.ArmorDamage" = "Damage to {Armor} armor: {Amount} (no health spill)"
    "Item.Examination.Action.Surface" = "Surface: {Surface}"
    "Item.Examination.Action.SurfacePeriodicDamage" = "{Amount} {DamageType} damage per round"
    "Item.Examination.Action.SurfaceTraversal" = "Additional movement cost: {Amount}"
    "Item.Examination.Action.SurfaceInteraction" = "Triggers a compatible reaction with the existing surface"
    "Item.Examination.Action.RequirementUnknown" = "Additional action-specific requirement"
    "Item.Examination.Action.Surface.Fire" = "Fire"
    "Item.Examination.Action.Surface.PoisonCloud" = "Poison cloud"
    "Item.Examination.Action.Surface.Oil" = "Oil"
    "Item.Examination.Action.Surface.Ice" = "Ice"
    "Item.Examination.Action.Surface.Poison" = "Poison"
    "Item.Examination.GeneralInformation" = "General information"
    "Item.Examination.TypeLabel" = "Type:"
    "Item.Examination.WeightLabel" = "Unit weight (kg):"
    "Item.Examination.QuantityLabel" = "Quantity:"
    "Item.Examination.TotalWeightLabel" = "Total weight (kg):"
    "Item.Examination.NoActions" = "No bound actions."
    "Item.Examination.Action.Name.Melee" = "Melee attack"
    "Item.Examination.Action.Name.Ranged" = "Ranged attack"
    "Item.Examination.Action.Name.Use" = "Use"
    "Item.Examination.Action.Name.Generic" = "Action"
    "Item.Examination.Title" = "Examine"
    "Item.Examination.View.Front" = "Front"
    "Item.Examination.View.Side" = "Side"
    "Item.Examination.View.Back" = "Back"
    "Item.Examination.View.Reset" = "Reset view"
    "Item.Examination.Weight" = "Unit weight (kg)"
    "Item.Examination.Quantity" = "Quantity"
    "Item.Examination.Stats" = "Item attributes"
    "Item.Examination.Actions" = "Bound actions"
    "Item.Examination.Close" = "Close"
    "UI.Section.Description" = "DESCRIPTION"
    "UI.Section.Usage" = "USAGE"
    "Combat.Tooltip.Label.Defense" = "Defense:"
    "Combat.Tooltip.Section.Attack" = "ATTACK"
    "Combat.Cost.ActionPointsMana" = "{ActionPoints} AP | {Mana} mana"
    "Inventory.Tooltip.ItemLevelFormat" = "Level {Level}"
    "Inventory.Tooltip.Weapon.Stat.Dice" = "Damage (dice)"
    "Inventory.Tooltip.Weapon.Stat.MinDamage" = "Min. damage"
    "Inventory.Tooltip.Weapon.Stat.MaxDamage" = "Max. damage"
    "Inventory.Tooltip.Weapon.Stat.Accuracy" = "Accuracy"
    "Inventory.Tooltip.Weapon.Stat.AP" = "AP cost"
    "Inventory.Tooltip.Weapon.Stat.Range" = "Range (tiles)"
    "Inventory.Tooltip.Weapon.Stat.DamageType" = "Damage type"
    "Inventory.Tooltip.Weapon.Stat.Scaling" = "Attribute"
    "Inventory.Tooltip.Weapon.Stat.ArmorPhysical" = "Physical armor"
    "Inventory.Tooltip.Weapon.Stat.ArmorMagical" = "Magical armor"
    "Inventory.Tooltip.Weapon.Damage.Slashing" = "Physical - slashing"
    "Inventory.Tooltip.Weapon.Damage.Piercing" = "Physical - piercing"
    "Inventory.Tooltip.Weapon.Damage.Bludgeoning" = "Physical - bludgeoning"
    "Inventory.Tooltip.Weapon.Damage.Physical" = "Physical"
    "Inventory.Tooltip.Weapon.Damage.Fire" = "Fire"
    "Inventory.Tooltip.Weapon.Damage.Ice" = "Ice"
    "Inventory.Tooltip.Weapon.Damage.Lightning" = "Lightning"
    "Inventory.Tooltip.Weapon.Damage.Poison" = "Poison"
    "Inventory.Tooltip.Weapon.Damage.Holy" = "Holy"
    "Inventory.Tooltip.Weapon.Damage.Necrotic" = "Necrotic"
    "Inventory.Tooltip.Weapon.Damage.Arcane" = "Arcane"
    "Inventory.Tooltip.Global.PositiveDelta" = "+{Value}"
    "Inventory.Tooltip.Global.Stat.Strength" = "Strength"
    "Inventory.Tooltip.Global.Stat.Dexterity" = "Dexterity"
    "Inventory.Tooltip.Global.Stat.Constitution" = "Constitution"
    "Inventory.Tooltip.Global.Stat.Intelligence" = "Intelligence"
    "Inventory.Tooltip.Global.Stat.Wisdom" = "Wisdom"
    "Inventory.Tooltip.Global.Stat.Charisma" = "Charisma"
    "Inventory.Tooltip.Global.Stat.MaxHealth" = "Max HP"
    "Inventory.Tooltip.Global.Stat.MaxMana" = "Max mana"
    "Inventory.Tooltip.Global.Stat.CarryWeight" = "Max carry weight"
    "Inventory.Tooltip.Global.Stat.PhysicalResistance" = "Physical resistance"
    "Inventory.Tooltip.Global.Stat.FireResistance" = "Fire resistance"
    "Inventory.Tooltip.Global.Stat.IceResistance" = "Ice resistance"
    "Inventory.Tooltip.Global.Stat.LightningResistance" = "Lightning resistance"
    "Inventory.Tooltip.Global.Stat.PoisonResistance" = "Poison resistance"
    "Inventory.Tooltip.Global.Stat.HolyResistance" = "Holy resistance"
    "Inventory.Tooltip.Global.Stat.NecroticResistance" = "Necrotic resistance"
    "Inventory.Tooltip.Global.Stat.ArcaneResistance" = "Arcane resistance"
    "Inventory.Tooltip.Global.Stat.CurrentPhysicalArmor" = "Remaining armor"
    "CharacterCreation.Attribute.Strength" = "Strength"
    "CharacterCreation.Attribute.Constitution" = "Constitution"
    "CharacterCreation.Attribute.Intelligence" = "Intelligence"
    "CharacterCreation.Attribute.Wisdom" = "Wisdom"
    "CharacterCreation.Attribute.Charisma" = "Charisma"
}

$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$CsvText = [System.IO.File]::ReadAllText($CsvPath, [System.Text.Encoding]::UTF8)
$CsvRows = @($CsvText | ConvertFrom-Csv)
$PoContent = [System.IO.File]::ReadAllText($PoPath, [System.Text.Encoding]::UTF8)

foreach ($Pair in $TranslationsByKey.GetEnumerator()) {
    $Key = [string]$Pair.Key
    $EnglishText = [string]$Pair.Value
    $Rows = @($CsvRows | Where-Object { $_.Key -eq $Key })

    if ($Rows.Count -ne 1) {
        throw ("Expected exactly one UI.csv row for key '{0}'; found {1}. File: {2}" -f $Key, $Rows.Count, $CsvPath)
    }

    $SourceText = [string]$Rows[0].SourceString
    if ([string]::IsNullOrWhiteSpace($SourceText)) {
        throw ("UI.csv source text is empty for key '{0}'." -f $Key)
    }

    $Source = ConvertTo-PoQuoted -Value $SourceText
    $Translation = ConvertTo-PoQuoted -Value $EnglishText
    $PoContext = ConvertTo-PoQuoted -Value ("ST_UI,{0}" -f $Key)

    # Full Game gather may contain the same source text under several
    # localization identities. Target the stable ST_UI context + key rather
    # than matching msgid alone.
    $Pattern = '(?ms)(^msgctxt "' + [regex]::Escape($PoContext) + '"\r?\n^msgid "' + [regex]::Escape($Source) + '"\r?\n(?:(?!\r?\n\r?\n).)*?^msgstr )"(?:\\.|[^"\\])*"'
    $Matches = [regex]::Matches($PoContent, $Pattern)

    if ($Matches.Count -ne 1) {
        throw ("Expected exactly one PO entry for key '{0}' (source length {1}); found {2}. File: {3}" -f $Key, $SourceText.Length, $Matches.Count, $PoPath)
    }

    $PoContent = [regex]::Replace(
        $PoContent,
        $Pattern,
        [System.Text.RegularExpressions.MatchEvaluator]{
            param($Match)
            return $Match.Groups[1].Value + '"' + $Translation + '"'
        },
        1)
}

foreach ($Pair in $TranslationsByKey.GetEnumerator()) {
    $Key = [string]$Pair.Key
    $EnglishText = [string]$Pair.Value
    $Rows = @($CsvRows | Where-Object { $_.Key -eq $Key })
    $SourceText = [string]$Rows[0].SourceString
    $Source = ConvertTo-PoQuoted -Value $SourceText
    $Translation = ConvertTo-PoQuoted -Value $EnglishText
    $PoContext = ConvertTo-PoQuoted -Value ("ST_UI,{0}" -f $Key)
    $ValidationPattern = '(?ms)^msgctxt "' + [regex]::Escape($PoContext) + '"\r?\n^msgid "' + [regex]::Escape($Source) + '"\r?\n(?:(?!\r?\n\r?\n).)*?^msgstr "' + [regex]::Escape($Translation) + '"'

    if (-not [regex]::IsMatch($PoContent, $ValidationPattern)) {
        throw ("English PO validation failed for key '{0}'." -f $Key)
    }
}

$Directory = Split-Path -Parent $PoPath
$TempPath = Join-Path $Directory ((Split-Path -Leaf $PoPath) + ".tmp")
try {
    [System.IO.File]::WriteAllText($TempPath, $PoContent, $Utf8NoBom)
    Move-Item -LiteralPath $TempPath -Destination $PoPath -Force
}
finally {
    if (Test-Path -LiteralPath $TempPath) {
        Remove-Item -LiteralPath $TempPath -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ("[OK] English smoke translations applied from stable UI.csv keys: {0}" -f $PoPath)
