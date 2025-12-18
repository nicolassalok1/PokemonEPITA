param(
  [switch]$Interactive,
  [switch]$StepMaps,
  [switch]$VerboseBuild,
  [switch]$EpicVerbose,
  [switch]$ServerVerbose,
  [switch]$NoColor
)

$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path $PSScriptRoot
$repoRootWin = $repoRoot.Path

function Get-WslPath([string]$windowsPath) {
  $normalized = $windowsPath -replace '\\', '/'
  $out = wsl wslpath -u "$normalized" 2>$null
  if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($out)) {
    throw "Impossible de convertir le chemin Windows en chemin WSL (wslpath)."
  }
  return $out.Trim()
}

$repoRootWsl = Get-WslPath $repoRootWin

$envPairs = @()
if ($VerboseBuild) { $envPairs += "VERBOSE=1" }
if ($EpicVerbose) { $envPairs += "EPIC_VERBOSE=1" }
if ($Interactive) { $envPairs += "EPIC_INTERACTIVE=1" }
if ($StepMaps) { $envPairs += "EPIC_STEP_MAPS=1" }
if ($ServerVerbose) { $envPairs += "SERVER_VERBOSE=1" }
if ($NoColor) { $envPairs += "NO_COLOR=1" }

$envPrefix = ""
if ($envPairs.Count -gt 0) { $envPrefix = ($envPairs -join " ") + " " }

$cmd = "cd '$repoRootWsl' && ${envPrefix}bash ./run_all.sh"
wsl -e bash -lc $cmd
exit $LASTEXITCODE
