# Installe le portage PC à partir de VOTRE exemplaire Xbox 360 du jeu. Aucun fichier du jeu n'est fourni.
param(
    [string]$Package,
    [string]$InstallDir = (Join-Path $env:LOCALAPPDATA 'Programs\S-Bob-ombs'),
    [string]$WorkDir = (Join-Path $env:LOCALAPPDATA 'S-Bob-ombs-build'),
    [switch]$OwnsGame,     # confirmation d'achat sans question
    [switch]$NoShortcut,
    [switch]$Quiet         # aucune question de nettoyage : les outils, le paquet et le kit sont gardés
)
$ErrorActionPreference = 'Stop'
$kit = Split-Path $PSScriptRoot -Parent
# SHA-256 du Default.xex pour lequel le portage a été écrit.
$XexHash = 'EAF100193C12BCE1BDD6CB57FFA49608A371B33B4D7D8ABFEDEE3F7AD4C80568'

$toolList = Join-Path $WorkDir 'outils-installes.txt'
function Ask-Yes($question) { -not $Quiet -and (Read-Host "$question (o/N)") -eq 'o' }

function Say($text) { Write-Host "`n== $text" -ForegroundColor Cyan }

function Find-Tool($name, $extra) {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    foreach ($p in $extra) { if ($p -and (Test-Path $p)) { return $p } }
    if ($cmd) { return $cmd.Source }
    return $null
}

function Get-VsPath {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { return $null }
    & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
}

function Offer-Install($label, $id, $extraArgs) {
    Write-Host "Outil manquant : $label" -ForegroundColor Yellow
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) { throw "Installez $label puis relancez." }
    if ((Read-Host "L'installer maintenant avec winget ? (o/n)") -ne 'o') { throw "$label est nécessaire." }
    $a = @('install', '--id', $id, '-e') + $extraArgs
    & winget @a
    # On retient ce que CE script a installé : seuls ces outils pourront être désinstallés à la fin.
    if ($LASTEXITCODE -eq 0) {
        New-Item -ItemType Directory -Force $WorkDir | Out-Null
        Add-Content $toolList "$id|$label" -Encoding UTF8
    }
}

Say 'S-Bob-ombs - portage PC non officiel de Scott Pilgrim vs. The World: The Game'
if (-not $OwnsGame) {
    Write-Host "Ce programme demande votre propre exemplaire du jeu (Xbox Live Arcade)."
    if ((Read-Host "Avez-vous acheté ce jeu sur Xbox 360 ? (o/n)") -ne 'o') { throw 'Installation annulée.' }
}
if (-not $Package) {
    Add-Type -AssemblyName System.Windows.Forms
    $dlg = New-Object Windows.Forms.OpenFileDialog
    $dlg.Title = 'Choisissez le paquet du jeu (dossier 58410A2C\000D0000, fichier sans extension)'
    $dlg.Filter = 'Tous les fichiers|*.*'
    if ($dlg.ShowDialog() -ne 'OK') { throw 'Aucun fichier choisi.' }
    $Package = $dlg.FileName
}

Say 'Vérification des outils'
if (-not (Get-VsPath)) {
    Offer-Install 'Visual Studio Build Tools (C++)' 'Microsoft.VisualStudio.2022.BuildTools' @('--override', '--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended')
}
$vs = Get-VsPath
if (-not $vs) { throw 'Visual Studio Build Tools introuvable.' }
$clang = Find-Tool 'clang++' @("$env:ProgramFiles\LLVM\bin\clang++.exe")
if (-not $clang) {
    Offer-Install 'LLVM (compilateur clang)' 'LLVM.LLVM' @()
    $clang = Find-Tool 'clang++' @("$env:ProgramFiles\LLVM\bin\clang++.exe")
}
if (-not $clang) { throw 'clang introuvable.' }
$cm = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake"
$cmake = Find-Tool 'cmake' @("$cm\CMake\bin\cmake.exe", "$env:ProgramFiles\CMake\bin\cmake.exe")
$ninja = Find-Tool 'ninja' @("$cm\Ninja\ninja.exe")
if (-not $cmake -or -not $ninja) { throw 'CMake ou Ninja introuvable (installez le composant CMake de Visual Studio).' }

Say "Préparation du dossier de travail : $WorkDir"
$project = Join-Path $WorkDir 'project'
$sdkRoot = Join-Path $WorkDir 'sdk'
New-Item -ItemType Directory -Force $project, $sdkRoot | Out-Null
Copy-Item "$kit\project\*" $project -Recurse -Force
if (-not (Test-Path "$sdkRoot\win-amd64\bin\rexglue.exe")) {
    $name = 'rexglue-sdk-0.15.0-win-amd64.zip'
    $zip = Join-Path $PSScriptRoot $name   # une copie déposée ici à la main évite le téléchargement
    if (-not (Test-Path $zip)) {
        $zip = Join-Path $WorkDir $name
        Write-Host 'Téléchargement du SDK ReXGlue 0.15.0 depuis GitHub (106 Mo)...'
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $ProgressPreference = 'SilentlyContinue'
        Invoke-WebRequest -UseBasicParsing "https://github.com/rexglue/rexglue-sdk/releases/download/v0.15.0/$name" -OutFile $zip
    }
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne '4E0677A3057A93F0F83DFD71CA0A084DAA671329BEF5B97E3E9D013215D277C0') {
        throw "Le fichier du SDK est incorrect ou incomplet. Supprimez $zip et relancez."
    }
    Expand-Archive $zip $sdkRoot -Force
}
$sdk = "$sdkRoot\win-amd64"

Say 'Extraction du jeu depuis votre paquet'
Add-Type -Path "$PSScriptRoot\Stfs.cs"
$assets = Join-Path $project 'assets'
$count = [Stfs]::Extract((Resolve-Path -LiteralPath $Package).Path, $assets)
Write-Host "$count fichiers extraits."
if (-not (Test-Path "$assets\Default.xex")) { throw "Default.xex absent : ce n'est pas le bon paquet." }
if ((Get-FileHash "$assets\Default.xex" -Algorithm SHA256).Hash -ne $XexHash) {
    throw "Cette version du jeu diffère de celle prise en charge."
}

Say 'Traduction et compilation (la partie la plus longue)'
$cmd = Join-Path $WorkDir 'build.cmd'
@"
@echo off
chcp 65001 >nul
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "PATH=$(Split-Path $clang);$(Split-Path $ninja);%PATH%"
cd /d "$project" || exit /b 1
"$sdk\bin\rexglue.exe" codegen scott_pilgrim_manifest.toml || exit /b 1
"$cmake" --preset win-amd64 "-DCMAKE_PREFIX_PATH=$($sdk -replace '\\','/')" || exit /b 1
"$cmake" --build --preset win-amd64-release || exit /b 1
"@ | ForEach-Object { [IO.File]::WriteAllText($cmd, $_, (New-Object Text.UTF8Encoding $false)) }
$log = Join-Path $WorkDir 'build.log'
$ErrorActionPreference = 'Continue'
& cmd.exe /c "`"$cmd`"" 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $log
$code = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($code -ne 0) { throw "La compilation a échoué. Détails : $log" }
$out = Join-Path $project 'out\build\win-amd64\Release'
if (-not (Test-Path "$out\scott_pilgrim.exe")) { throw "Exécutable introuvable après compilation. Détails : $log" }

Say "Installation dans $InstallDir"
if (Get-Process scott_pilgrim -ErrorAction SilentlyContinue) { throw 'Fermez le jeu puis relancez.' }
New-Item -ItemType Directory -Force $InstallDir, "$InstallDir\assets" | Out-Null
Copy-Item "$out\*.exe", "$out\*.dll" $InstallDir -Force
Copy-Item "$assets\*" "$InstallDir\assets" -Recurse -Force
Copy-Item "$sdk\licenses" $InstallDir -Recurse -Force
# Réglages par défaut, sans écraser ceux d'une installation existante.
if (-not (Test-Path "$InstallDir\scott_pilgrim.toml")) {
    $lang = @{ fr = 4; de = 3; es = 5; it = 6; ja = 2 }[(Get-UICulture).TwoLetterISOLanguageName]
    if (-not $lang) { $lang = 1 }
    $root = ("$InstallDir\assets" -replace '\\', '/')
    [IO.File]::WriteAllText("$InstallDir\scott_pilgrim.toml",
        "[title]`ngame_root = `"$root`"`n`n[ui]`naspect_ratio = '16:9'`nfullscreen = true`nwindow_height = 1080`nwindow_width = 1920`n`n[kernel]`nuser_language = $lang`n",
        (New-Object Text.UTF8Encoding $false))
}
if (-not (Test-Path "$InstallDir\skip_intro.txt")) { Set-Content "$InstallDir\skip_intro.txt" '1' -Encoding Ascii }

if (-not $NoShortcut) {
    $shell = New-Object -ComObject WScript.Shell
    $link = $shell.CreateShortcut((Join-Path ([Environment]::GetFolderPath('Desktop')) 'S-Bob-ombs.lnk'))
    $link.TargetPath = "$InstallDir\scott_pilgrim.exe"
    $link.WorkingDirectory = $InstallDir
    $link.Save()
}
Say 'Nettoyage'
# Dossier de travail : uniquement ce que ce script y a créé.
$tools = @()
if (Test-Path $toolList) { $tools = @(Get-Content $toolList -Encoding UTF8 | Select-Object -Unique) }
foreach ($item in 'project', 'sdk', 'rexglue-sdk-0.15.0-win-amd64.zip', 'build.cmd', 'build.log', 'outils-installes.txt') {
    $path = Join-Path $WorkDir $item
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force -ErrorAction SilentlyContinue }
}
if ((Test-Path $WorkDir) -and -not (Get-ChildItem -LiteralPath $WorkDir -Force)) { Remove-Item -LiteralPath $WorkDir -Force }
Write-Host 'Fichiers temporaires de compilation supprimés.'

foreach ($line in $tools) {
    $id, $label = $line -split '\|', 2
    if (Ask-Yes "Désinstaller $label (installé par ce script, inutile pour jouer) ?") {
        & winget uninstall --id $id -e
    }
}
if (Test-Path -LiteralPath $Package) {
    Write-Host "`nVotre paquet Xbox 360 n'est plus nécessaire pour jouer : $Package"
    Write-Host "Si c'est votre seule copie, gardez-la : elle servira pour réinstaller." -ForegroundColor Yellow
    if (Ask-Yes 'Le supprimer définitivement ?') { Remove-Item -LiteralPath $Package -Force; Write-Host 'Paquet supprimé.' }
}

Say 'Terminé'
Write-Host "Lancez le jeu avec le raccourci du Bureau. Menu des options : F1, ou le bouton Back de la manette."

# En dernier : le kit lui-même. Jamais s'il s'agit d'un dépôt git (copie de développement).
if (-not (Test-Path (Join-Path $kit '.git')) -and (Ask-Yes "Supprimer aussi le kit d'installation ($kit) ?")) {
    $own = 'installer', 'project', 'docs', 'README.md', 'LISEZMOI.txt', '.gitignore', '.gitattributes', 'Installer.bat'
    $cmds = foreach ($name in $own) {
        $path = Join-Path $kit $name
        if (Test-Path -LiteralPath $path -PathType Container) { "rd /s /q `"$path`"" }
        elseif (Test-Path -LiteralPath $path) { "del /f /q `"$path`"" }
    }
    # Différé : Installer.bat est encore en cours d'exécution. Le dossier ne part que s'il est vide.
    $all = 'ping -n 4 127.0.0.1 >nul & ' + ($cmds -join ' & ') + " & rd `"$kit`""
    Start-Process cmd.exe -ArgumentList "/c `"$all`"" -WindowStyle Hidden -WorkingDirectory $env:TEMP
    Write-Host 'Le kit sera supprimé dans quelques secondes.'
}
