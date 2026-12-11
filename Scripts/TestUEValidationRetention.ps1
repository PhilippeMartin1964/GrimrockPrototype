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
$Definition = $Ast.Find({
    param($Node)
    $Node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and
        $Node.Name -ceq 'Remove-ObsoleteValidationRuns'
}, $false)
if (-not $Definition) { throw 'Fonction de retention absente.' }
. ([scriptblock]::Create($Definition.Extent.Text))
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
}
finally {
    if (Test-Path -LiteralPath $Link) { [IO.Directory]::Delete($Link) }
    if (Test-Path -LiteralPath $Root) { Remove-Item -LiteralPath $Root -Recurse -Force -ErrorAction Stop }
}
