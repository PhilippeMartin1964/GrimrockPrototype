# VALIDATION-CLEANUP01 - exercise the production retention function.
[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$Tokens = $null
$Errors = $null
$Ast = [System.Management.Automation.Language.Parser]::ParseFile(
    (Join-Path $PSScriptRoot 'UEValidationAgent.ps1'), [ref]$Tokens, [ref]$Errors)
if ($Errors.Count -gt 0) { throw 'Syntaxe agent invalide.' }
foreach ($FunctionName in @('Assert-ValidationOrdinaryDirectory', 'Remove-ValidationOwnedTree',
    'Remove-ObsoleteValidationRuns', 'Remove-ObsoleteValidationAgentVersions', 'Remove-ValidationInspectionPackages')) {
    $Definition = $Ast.Find({
        param($Node)
        $Node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $Node.Name -ceq $FunctionName
    }, $false)
    if (-not $Definition) { throw "Fonction de retention absente : $FunctionName" }
    . ([scriptblock]::Create($Definition.Extent.Text))
}
$Root = Join-Path ([IO.Path]::GetTempPath()) ('GrimrockRetentionTest-' + [guid]::NewGuid().ToString('N'))
$Runs = Join-Path $Root 'Runs'
$Keep = Join-Path $Runs 'aaaaaaaaaaaa-20261211-120000'
$Old = Join-Path $Runs 'bbbbbbbbbbbb-20261210-120000'
$Unknown = Join-Path $Runs 'not-agent-owned'
$Protected = Join-Path $Root 'Protected'
$Unsafe = Join-Path $Runs 'cccccccccccc-20261209-120000'
$LinkRun = Join-Path $Runs 'dddddddddddd-20261208-120000'
$Link = Join-Path $LinkRun 'outside'
function Assert-Rejected {
    param([scriptblock]$Action)
    $Rejected = $false
    try { & $Action } catch { $Rejected = $true }
    if (-not $Rejected) { throw 'Retention: negative fixture accepted.' }
}
try {
    foreach ($Path in @($Keep, $Old, $Unknown, $Protected)) {
        New-Item -ItemType Directory -Path $Path -Force | Out-Null
        Set-Content -LiteralPath (Join-Path $Path 'sentinel.txt') -Value 'fixture'
    }
    Assert-Rejected { Remove-ObsoleteValidationRuns -StateRoot $Root -Keep $Protected -ProtectedRoots @($Protected) }
    Assert-Rejected { Remove-ObsoleteValidationRuns -StateRoot $Root -Keep $Keep -ProtectedRoots @($Root) }
    Assert-Rejected { Remove-ObsoleteValidationRuns -StateRoot $Root -Keep (Join-Path $Runs 'eeeeeeeeeeee-20261207-120000') -ProtectedRoots @($Protected) }
    if (-not (Test-Path -LiteralPath $Old)) { throw 'Retention: rejected operation modified old run.' }
    Remove-ObsoleteValidationRuns -StateRoot $Root -Keep $Keep -ProtectedRoots @($Protected)
    if (Test-Path -LiteralPath $Old) { throw 'Retention: obsolete run remains.' }
    foreach ($Path in @($Keep, $Unknown, $Protected)) {
        if (-not (Test-Path -LiteralPath (Join-Path $Path 'sentinel.txt'))) { throw 'Retention: preserved fixture lost.' }
    }
    New-Item -ItemType Directory -Path (Join-Path $Unsafe '.git') -Force | Out-Null
    Assert-Rejected { Remove-ObsoleteValidationRuns -StateRoot $Root -Keep $Keep -ProtectedRoots @($Protected) }
    if (-not (Test-Path -LiteralPath (Join-Path $Unsafe '.git'))) { throw 'Retention: Git fixture removed.' }
    New-Item -ItemType Directory -Path $LinkRun -Force | Out-Null
    New-Item -ItemType Junction -Path $Link -Target $Protected -ErrorAction Stop | Out-Null
    Assert-Rejected { Remove-ObsoleteValidationRuns -StateRoot $Root -Keep $Keep -ProtectedRoots @($Protected) }
    if (-not (Test-Path -LiteralPath (Join-Path $Protected 'sentinel.txt')) -or
        -not (Test-Path -LiteralPath $Link)) { throw 'Retention: junction fixture damaged.' }
    Write-Host '[OK] VALIDATION-CLEANUP01: obsolete run removed; current, unknown, protected, Git and junction fixtures preserved.'

    $Versions = Join-Path $Root 'AgentVersions'
    New-Item -ItemType Directory -Path $Versions -Force | Out-Null
    $Active = Join-Path $Versions ('UEValidationAgent-' + ('a' * 40) + '.ps1')
    $OldVersion = Join-Path $Versions ('UEValidationAgent-' + ('b' * 40) + '.ps1')
    $NewVersion = Join-Path $Versions ('UEValidationAgent-' + ('c' * 40) + '.ps1')
    $Other = Join-Path $Versions 'notes.txt'
    foreach ($File in @($Active, $OldVersion, $NewVersion, $Other)) {
        Set-Content -LiteralPath $File -Value 'fixture'
    }
    $Cutoff = [datetime]::UtcNow.AddMinutes(-1)
    (Get-Item -LiteralPath $OldVersion).LastWriteTimeUtc = $Cutoff.AddMinutes(-1)
    Remove-ObsoleteValidationAgentVersions -StateRoot $Root -ActiveScript $Other -StartedAtUtc $Cutoff
    if (-not (Test-Path -LiteralPath $OldVersion)) { throw 'Retention: unversioned agent removed a version.' }
    Remove-ObsoleteValidationAgentVersions -StateRoot $Root -ActiveScript $Active -StartedAtUtc $Cutoff
    if (Test-Path -LiteralPath $OldVersion) { throw 'Retention: obsolete agent version remains.' }
    foreach ($File in @($Active, $NewVersion, $Other)) {
        if (-not (Test-Path -LiteralPath $File)) { throw 'Retention: protected agent version lost.' }
    }
    $Worktree = Join-Path $Root 'Worktree'
    $PackageRoot = Join-Path $Worktree 'Saved\Packaging\InspectionCook'
    $Package = Join-Path $PackageRoot ('a' * 40)
    $UnknownPackage = Join-Path $PackageRoot 'manual'
    $ManualPackage = Join-Path $Worktree 'Saved\Packaging\TD04'
    foreach ($Path in @($Package, $UnknownPackage, $ManualPackage)) {
        New-Item -ItemType Directory -Path $Path -Force | Out-Null
        Set-Content -LiteralPath (Join-Path $Path 'sentinel.txt') -Value 'fixture'
    }
    Remove-ValidationInspectionPackages -VerifiedWorktree $Worktree
    if (Test-Path -LiteralPath $Package) { throw 'Retention: automatic package remains.' }
    foreach ($Path in @($UnknownPackage, $ManualPackage)) {
        if (-not (Test-Path -LiteralPath (Join-Path $Path 'sentinel.txt'))) { throw 'Retention: unrelated package lost.' }
    }
    Write-Host '[OK] VALIDATION-CLEANUP01: old agent versions and automatic packages removed; active and manual artefacts preserved.'
}
finally {
    if (Test-Path -LiteralPath $Link) { [IO.Directory]::Delete($Link) }
    if (Test-Path -LiteralPath $Root) { Remove-Item -LiteralPath $Root -Recurse -Force -ErrorAction Stop }
}
