# Build du module WASM `maker` (moteur natif via Emscripten).
# Usage :  .\cgwasm\build.ps1
# Prerequis : emsdk, cmake, et Visual Studio (nmake) installes.
# Ajoute ton installation aux listes de candidats ci-dessous si elle n'y est pas.

$ErrorActionPreference = "Stop"

# CANDIDATS, essayes dans l'ordre, et non un chemin unique en dur : un chemin
# unique finit par ne designer aucune installation reelle, et le script echoue
# alors avant meme d'atteindre cmake. $env:EMSDK, s'il est pose, passe devant.
$EMSDK_CANDIDATES = @(
  $env:EMSDK,
  "C:\home\dev\extern\emsdk",
  "C:\home\bin\emsdk-6.0.3"
)
$CMAKE_CANDIDATES = @(
  "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin",
  "C:\home\bin\cmake-4.2.0-windows-x86_64\bin"
)
# Repertoire de nmake (Visual Studio). Detecte automatiquement la version MSVC.
$MSVC_ROOT = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC"

function Fail($msg) { Write-Error $msg; exit 1 }

$EMSDK_DIR = $EMSDK_CANDIDATES |
  Where-Object { $_ -and (Test-Path (Join-Path $_ "upstream\emscripten\emcc.py")) } |
  Select-Object -First 1
if (-not $EMSDK_DIR) { Fail "emsdk introuvable. Essayes : $($EMSDK_CANDIDATES -join ', ')" }

$CMAKE_BIN = $CMAKE_CANDIDATES |
  Where-Object { $_ -and (Test-Path (Join-Path $_ "cmake.exe")) } |
  Select-Object -First 1
if (-not $CMAKE_BIN) {
  $onPath = Get-Command cmake -ErrorAction SilentlyContinue
  if ($onPath) { $CMAKE_BIN = Split-Path -Parent $onPath.Source }
}
if (-not $CMAKE_BIN) { Fail "cmake introuvable. Essayes : $($CMAKE_CANDIDATES -join ', ')" }

if (-not (Test-Path $MSVC_ROOT)) { Fail "MSVC introuvable : $MSVC_ROOT" }

Write-Host "emsdk : $EMSDK_DIR"
Write-Host "cmake : $CMAKE_BIN"

# nmake : prend la version MSVC la plus recente disponible.
$nmakeDir = Get-ChildItem $MSVC_ROOT -Directory |
  Sort-Object Name -Descending |
  ForEach-Object { Join-Path $_.FullName "bin\HostX64\x64" } |
  Where-Object { Test-Path (Join-Path $_ "nmake.exe") } |
  Select-Object -First 1
if (-not $nmakeDir) { Fail "nmake.exe introuvable sous $MSVC_ROOT" }

$env:EMSDK = $EMSDK_DIR
$env:PATH  = "$CMAKE_BIN;$nmakeDir;$EMSDK_DIR\upstream\emscripten;$env:PATH"

$repo = Split-Path -Parent $PSScriptRoot   # cgwasm\ -> racine du depot

Push-Location $repo
try {
  Write-Host "Configuration (preset maker-wasm)..." -ForegroundColor Cyan
  & cmake --preset maker-wasm
  if ($LASTEXITCODE -ne 0) { Fail "echec de la configuration cmake" }

  Write-Host "Compilation..." -ForegroundColor Cyan
  & cmake --build --preset maker-wasm
  if ($LASTEXITCODE -ne 0) { Fail "echec de la compilation" }
} finally { Pop-Location }

Write-Host "OK -> cgwasm\dist\maker.js + maker.wasm, copies dans maker\web" -ForegroundColor Green
