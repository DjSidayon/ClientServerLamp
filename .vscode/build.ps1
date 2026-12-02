$vsInstaller = Join-Path (
    [Environment]::GetFolderPath([Environment+SpecialFolder]::ProgramFilesX86)
) 'Microsoft Visual Studio\Installer'
$vswhere = Join-Path $vsInstaller 'vswhere.exe'

if (-not (Test-Path $vswhere)) {
    Write-Error 'vswhere.exe wurde nicht gefunden. Visual Studio oder Build Tools installieren.'
    exit 1
}

$msbuild = & $vswhere -latest -products '*' `
    -requires Microsoft.Component.MSBuild `
    -find 'MSBuild\**\Bin\MSBuild.exe' |
    Select-Object -First 1

if (-not $msbuild) {
    Write-Error 'MSBuild wurde nicht gefunden. Visual-C++-Build-Werkzeuge installieren.'
    exit 1
}

$solution = (Resolve-Path (Join-Path $PSScriptRoot '..\MME2019.sln')).Path

Write-Host "Verwende MSBuild: $msbuild"
& $msbuild $solution /m /p:Configuration=Debug /p:Platform=x86
exit $LASTEXITCODE