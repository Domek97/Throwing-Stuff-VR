param(
    [Parameter(Mandatory = $true)]
    [string] $Compiler,

    [Parameter(Mandatory = $true)]
    [string] $SkyrimSources,

    [Parameter(Mandatory = $true)]
    [string] $SkseSources,

    [Parameter(Mandatory = $true)]
    [string] $SkyUiSources
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $PSScriptRoot
$scriptSources = Join-Path $projectRoot 'Data\Source\Scripts'
$flags = Join-Path $PSScriptRoot 'PapyrusHeaders\TESV_Papyrus_Flags.flg'
$debugOutput = Join-Path $projectRoot 'build\papyrus\Debug'
$releaseOutput = Join-Path $projectRoot 'build\papyrus\Release'
$releaseData = Join-Path $projectRoot 'Data\Scripts'
$imports = @($scriptSources, $SkyUiSources, $SkseSources, $SkyrimSources) -join ';'
$scripts = @('_SOL_NativeScript.psc', '_SOL_MCM.psc')

New-Item -ItemType Directory -Force -Path $debugOutput, $releaseOutput, $releaseData | Out-Null

foreach ($script in $scripts) {
    Push-Location $debugOutput
    try {
        & $Compiler $script "-i=$imports" "-f=$flags" '-debug' "-o=$debugOutput"
        if ($LASTEXITCODE -ne 0) {
            throw "Debug Papyrus compilation failed for $script"
        }
    }
    finally {
        Pop-Location
    }

    & $Compiler $script "-i=$imports" "-f=$flags" '-optimize' "-o=$releaseOutput"
    if ($LASTEXITCODE -ne 0) {
        throw "Release Papyrus compilation failed for $script"
    }
}

Remove-Item -LiteralPath `
    (Join-Path $debugOutput '_SOL_NativeScript.pas'), `
    (Join-Path $debugOutput '_SOL_NativeScript.preTypeCheck.dot'), `
    (Join-Path $debugOutput '_SOL_NativeScript.postTypeCheck.dot'), `
    (Join-Path $debugOutput '_SOL_MCM.pas'), `
    (Join-Path $debugOutput '_SOL_MCM.preTypeCheck.dot'), `
    (Join-Path $debugOutput '_SOL_MCM.postTypeCheck.dot') `
    -Force `
    -ErrorAction SilentlyContinue

Copy-Item -LiteralPath `
    (Join-Path $releaseOutput '_SOL_NativeScript.pex'), `
    (Join-Path $releaseOutput '_SOL_MCM.pex') `
    -Destination $releaseData `
    -Force
