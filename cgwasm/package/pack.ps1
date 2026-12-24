# Empaquette le module WASM `maker` en archive npm @cg/wasm.
# Usage :  .\cgwasm\package\pack.ps1 [-SkipBuild]
#   -SkipBuild : empaquette cgwasm\dist\maker.js et maker.wasm sans les rebatir.
# Prerequis : ceux de cgwasm\build.ps1, git, Node et npm.
# Sortie : cgwasm\package\cg-wasm-<version>.tgz

param([switch]$SkipBuild)

$ErrorActionPreference = "Stop"

$packageDir = $PSScriptRoot
$cgwasmDir  = Split-Path -Parent $packageDir
$repo       = Split-Path -Parent $cgwasmDir
$distDir    = Join-Path $cgwasmDir "dist"
$stageDir   = Join-Path $packageDir "stage"
$utf8NoBom  = New-Object System.Text.UTF8Encoding($false)

# Execute un programme natif et echoue sur son code de sortie, jamais sur ce
# qu'il ecrit sur stderr : sous "Stop", PowerShell 5.1 leve a la premiere ligne
# de stderr des que l'appelant redirige ce flux.
# -1 au depart : un programme introuvable ne pose pas $LASTEXITCODE.
function Invoke-Native([string]$what, [scriptblock]$command) {
  $ErrorActionPreference = "Continue"
  $global:LASTEXITCODE = -1
  & $command
  if ($LASTEXITCODE -ne 0) { throw "$what : echec (code $LASTEXITCODE)" }
}

# Cardinalites attendues du catalogue : le workflow de CI en est la source unique.
function Get-ExpectedCount([string]$workflow, [string]$name) {
  $found = [regex]::Matches($workflow, "(?m)^\s*$name\s*:\s*[`"']?(\d+)[`"']?\s*$")
  if ($found.Count -ne 1) { throw "$name : une definition attendue dans build.yml, $($found.Count) trouvee(s)" }
  return $found[0].Groups[1].Value
}

# Version : base du dernier tag, completee du nombre de commits et du sha. Deux
# archives de contenu different ne doivent pas porter la meme version : le
# lockfile du consommateur enregistre l'empreinte de l'archive ; si elle change,
# `npm ci` echoue, ou reinstalle l'ancien contenu s'il est dans le cache de npm.
# "-dirty" signale des sources du module modifiees.
function Get-PackageVersion([string]$base) {
  $describe = Invoke-Native "git describe" { git -C $repo describe --tags --long --match "v*" }
  if ("$describe" -notmatch '^v(\d+\.\d+\.\d+)-(\d+)-g([0-9a-f]+)$') { throw "git describe illisible : $describe" }
  $tag = $Matches[1]; $commits = $Matches[2]; $sha = $Matches[3]
  if ($tag -ne $base) { throw "package.json porte la version $base, le dernier tag est v$tag" }

  $version = $base
  if ($commits -ne "0") { $version = "$base-$commits-g$sha" }

  $changes = Invoke-Native "git status" {
    git -C $repo status --porcelain -- src extern cgwasm CMakeLists.txt CMakePresets.json
  }
  if ($changes) {
    Write-Warning "sources modifiees : version -dirty, a ne pas figer chez un consommateur"
    $changes | ForEach-Object { Write-Host "  $_" }
    $version = "$version-dirty"
  }
  # Un module non rebati ne porte pas la version d'un build des memes sources.
  if ($SkipBuild) { $version = "$version-skipbuild" }
  return $version
}

$manifest = [IO.File]::ReadAllText((Join-Path $packageDir "package.json"))
$base     = ($manifest | ConvertFrom-Json).version
$version  = Get-PackageVersion $base
Write-Host "version : $version"

$workflow       = [IO.File]::ReadAllText((Join-Path $repo ".github\workflows\build.yml"))
$expectedShapes = Get-ExpectedCount $workflow "MAKER_EXPECTED_SHAPES"
$expectedGothic = Get-ExpectedCount $workflow "MAKER_EXPECTED_GOTHIC"

if ($SkipBuild) {
  Write-Warning "-SkipBuild : rien ne verifie que cgwasm\dist correspond aux sources courantes"
} else {
  # Processus separe : build.ps1 modifie PATH et sort par `exit`.
  Invoke-Native "cgwasm\build.ps1" {
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $cgwasmDir "build.ps1")
  } | Out-Host
  if ((Get-PackageVersion $base) -ne $version) { throw "les sources ont change pendant le build : relancer" }
}

foreach ($file in "maker.js", "maker.wasm") {
  if (-not (Test-Path -LiteralPath (Join-Path $distDir $file))) { throw "absent : cgwasm\dist\$file" }
}

Write-Host "Controle du module..." -ForegroundColor Cyan
Invoke-Native "check_module.mjs" {
  node (Join-Path $cgwasmDir "tools\check_module.mjs") $distDir $expectedShapes $expectedGothic
} | Out-Null

Write-Host "Mise en scene..." -ForegroundColor Cyan
if (Test-Path -LiteralPath $stageDir) { Remove-Item -LiteralPath $stageDir -Recurse -Force }
New-Item -ItemType Directory -Path $stageDir | Out-Null

$versionField = [regex]'("version"\s*:\s*")[^"]*(")'
if ($versionField.Matches($manifest).Count -ne 1) { throw "package.json : un seul champ version attendu" }
[IO.File]::WriteAllText((Join-Path $stageDir "package.json"), $versionField.Replace($manifest, "`${1}$version`${2}"), $utf8NoBom)
Copy-Item -LiteralPath (Join-Path $packageDir "maker.d.ts"), (Join-Path $packageDir "README.md"),
                       (Join-Path $distDir "maker.js"), (Join-Path $distDir "maker.wasm") -Destination $stageDir
Invoke-Native "shapes_json.mjs" {
  node (Join-Path $cgwasmDir "tools\shapes_json.mjs") $distDir (Join-Path $stageDir "shapes.json") --version $version
}

Write-Host "npm pack..." -ForegroundColor Cyan
$archive = Join-Path $packageDir "cg-wasm-$version.tgz"
if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
Push-Location $stageDir
try {
  # npm.cmd : npm.ps1 depend de la politique d'execution.
  Invoke-Native "npm pack" { npm.cmd pack --pack-destination $packageDir } | Out-Null
} finally { Pop-Location }
if (-not (Test-Path -LiteralPath $archive)) { throw "archive absente : $archive" }

$expected = "maker.d.ts", "maker.js", "maker.wasm", "package.json", "README.md", "shapes.json" |
  ForEach-Object { "package/$_" }
# tar de Windows, designe par son chemin : celui de Git lit "C:" comme un hote.
$actual = Invoke-Native "tar" { & (Join-Path $env:SystemRoot "System32\tar.exe") -tzf $archive }
$delta  = Compare-Object $expected @($actual) -CaseSensitive
if ($delta) {
  $delta | ForEach-Object { Write-Host "  $($_.SideIndicator) $($_.InputObject)" }
  Remove-Item -LiteralPath $archive -Force
  throw "contenu inattendu de l'archive"
}

Write-Host "OK -> $archive" -ForegroundColor Green
