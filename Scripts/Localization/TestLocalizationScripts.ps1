[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$Targets = @(
    (Join-Path $PSScriptRoot "RunLocalizationSmoke.ps1"),
    (Join-Path $PSScriptRoot "ApplyEnglishSmokeTranslations.ps1"),
    (Join-Path $PSScriptRoot "TestLocalizationScripts.ps1")
)

$Failed = $false
foreach ($Path in $Targets) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        Write-Error ("Script not found: {0}" -f $Path)
        $Failed = $true
        continue
    }

    $Bytes = [System.IO.File]::ReadAllBytes($Path)
    $NonAsciiCount = @($Bytes | Where-Object { $_ -gt 127 }).Count
    if ($NonAsciiCount -ne 0) {
        Write-Error ("Script must remain ASCII-only for Windows PowerShell 5.1 compatibility: {0}. Non-ASCII bytes: {1}" -f $Path, $NonAsciiCount)
        $Failed = $true
    }
    else {
        Write-Host ("[OK] ASCII-only PowerShell source: {0}" -f $Path)
    }

    $Tokens = $null
    $Errors = $null
    [void][System.Management.Automation.Language.Parser]::ParseFile($Path, [ref]$Tokens, [ref]$Errors)

    if ($Errors.Count -gt 0) {
        foreach ($ParseError in $Errors) {
            Write-Error ("PowerShell parse error in {0} at line {1}, column {2}: {3}" -f $Path, $ParseError.Extent.StartLineNumber, $ParseError.Extent.StartColumnNumber, $ParseError.Message)
        }
        $Failed = $true
    }
    else {
        Write-Host ("[OK] PowerShell syntax: {0}" -f $Path)
    }
}

if ($Failed) {
    exit 1
}

Write-Host "[OK] Localization PowerShell scripts are ASCII-only and parsed successfully."

$ProjectRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path
$TranslationScript = Join-Path $PSScriptRoot "ApplyEnglishSmokeTranslations.ps1"
$CsvPath = Join-Path $ProjectRoot "Localization\Source\UI.csv"
$CsvRows = @([System.IO.File]::ReadAllText($CsvPath, [System.Text.Encoding]::UTF8) | ConvertFrom-Csv)
$ScriptText = [System.IO.File]::ReadAllText($TranslationScript)
$KeyMatches = [regex]::Matches($ScriptText, '(?m)^\s*"([^"]+)"\s*=\s*"')
if ($KeyMatches.Count -eq 0) {
    throw "No translation keys found for regression test."
}
function Quote-PoValue([string]$Value) {
    return $Value.Replace("\", "\\").Replace('"', '\"').Replace([string][char]13, "\r").Replace([string][char]10, "\n")
}
$Entries = [ordered]@{}
foreach ($KeyMatch in $KeyMatches) {
    $Key = $KeyMatch.Groups[1].Value
    $Rows = @($CsvRows | Where-Object { $_.Key -ceq $Key })
    if ($Rows.Count -ne 1) { throw "Fixture requires exactly one CSV key: $Key" }
    $Source = Quote-PoValue ([string]$Rows[0].SourceString)
    $Entries.Add($Key, ('msgctxt "ST_UI,{0}"' -f $Key) + "`n" + ('msgid "{0}"' -f $Source) + "`n" + 'msgstr ""')
}
$RegressionKey = "Item.Examination.GeneralInformation"
if (-not $Entries.Contains($RegressionKey)) { throw "Missing examination regression key." }
$Unrelated = 'msgctxt "OtherNamespace,OtherKey"' + "`n" + 'msgid "Other text"' + "`n" + 'msgstr "Keep me"'
$Fresh = (@($Entries.Values) + @($Unrelated)) -join "`n`n"
$Fresh += "`n"
$TempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("Grimrock-LocalizationTest-" + [guid]::NewGuid().ToString("N"))
[void][System.IO.Directory]::CreateDirectory($TempRoot)
$PoPath = Join-Path $TempRoot "Game.po"
$Utf8 = New-Object System.Text.UTF8Encoding($false)
try {
    [System.IO.File]::WriteAllText($PoPath, $Fresh, $Utf8)
    & $TranslationScript -PoPath $PoPath -CsvPath $CsvPath
    $Translated = [System.IO.File]::ReadAllText($PoPath, $Utf8)
    if (-not $Translated.Contains('msgstr "General information"') -or -not $Translated.Contains($Unrelated)) {
        throw "Fresh export translation or preservation regression."
    }
    $Hash = (Get-FileHash -LiteralPath $PoPath -Algorithm SHA256).Hash
    & $TranslationScript -PoPath $PoPath -CsvPath $CsvPath
    if ((Get-FileHash -LiteralPath $PoPath -Algorithm SHA256).Hash -ne $Hash) {
        throw "Repeated translation is not idempotent."
    }

    $OriginalEntry = [string]$Entries[$RegressionKey]
    $StaleEntry = [regex]::Replace($OriginalEntry, '(?m)^msgid .*$', 'msgid "Outdated source"')
    $BadExports = [ordered]@{
        Missing = $Fresh.Replace($OriginalEntry + "`n`n", "")
        Stale = $Fresh.Replace($OriginalEntry, $StaleEntry)
        Duplicate = $Fresh + "`n" + $OriginalEntry + "`n"
    }
    foreach ($Case in $BadExports.GetEnumerator()) {
        [System.IO.File]::WriteAllText($PoPath, [string]$Case.Value, $Utf8)
        $Hash = (Get-FileHash -LiteralPath $PoPath -Algorithm SHA256).Hash
        $Rejected = $false
        try { & $TranslationScript -PoPath $PoPath -CsvPath $CsvPath }
        catch {
            if ($_.Exception.Message -notlike "*$RegressionKey*") { throw }
            $Rejected = $true
        }
        if (-not $Rejected -or (Get-FileHash -LiteralPath $PoPath -Algorithm SHA256).Hash -ne $Hash) {
            throw ("Invalid PO fixture was not rejected without writing: {0}" -f $Case.Key)
        }
        Write-Host ("[OK] PO regression: {0} rejected without changing file" -f $Case.Key)
    }
}
finally {
    foreach ($TempFile in @($PoPath, ($PoPath + ".tmp"))) {
        if ([System.IO.File]::Exists($TempFile)) { [System.IO.File]::Delete($TempFile) }
    }
    [System.IO.Directory]::Delete($TempRoot, $false)
}
Write-Host "[OK] Localization PO regression tests passed."
exit 0
