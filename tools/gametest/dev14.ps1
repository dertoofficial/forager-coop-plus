# Offline tests only. Never starts Forager, installs a DLL or changes a real slot.
param([string]$Backup = '')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\native')).Path
if ($Backup) { $Backup = (Resolve-Path -LiteralPath $Backup).Path }
$out = Join-Path $root ('build\tests14\' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vars = Join-Path $vs 'VC\Auxiliary\Build\vcvars32.bat'
Push-Location $out
try {
    $flags = '/nologo /std:c++17 /utf-8 /MT /W4 /EHsc /DWIN32_LEAN_AND_MEAN /I"{0}\src"' -f $root
    $compile = 'cl {0} "{1}\tests\dev14.cpp" "{1}\src\party.cpp" "{1}\src\files.cpp" /Fe:check.exe' -f $flags,$root
    $transport = 'cl {0} "{1}\tests\network14.cpp" /Fe:network.exe' -f $flags,$root
    $ui = 'cl {0} /O2 /Gy "{1}\tests\typography.cpp" /Fe:typography.exe /link /OPT:REF' -f $flags,$root
    $font = 'cl {0} /O2 /Gy "{1}\tests\game_font.cpp" /Fe:font.exe /link /OPT:REF' -f $flags,$root
    $station = 'cl {0} /O2 /Gy /I"{1}\third_party\minhook\include" "{1}\tests\station_relay.cpp" /Fe:station.exe /link /OPT:REF' -f $flags,$root
    $inventory = 'cl {0} /O2 /Gy /I"{1}\third_party\minhook\include" "{1}\tests\inventory_drop.cpp" /Fe:inventory.exe /link /OPT:REF' -f $flags,$root
    $cmd = '"{0}" >nul && {1} && {2} && {3} && {4} && {5} && {6}' -f $vars,$compile,$transport,$ui,$font,$station,$inventory
    cmd /c $cmd
    if ($LASTEXITCODE) { throw 'Test build failed' }
    if ($Backup) { & .\check.exe $Backup } else { & .\check.exe }
    if ($LASTEXITCODE) { throw 'dev.14 checks failed' }
    & .\network.exe
    if ($LASTEXITCODE) { throw 'dev.14 loopback failed' }
    & .\typography.exe
    if ($LASTEXITCODE) { throw 'dev.14 interface checks failed' }
    & .\font.exe
    if ($LASTEXITCODE) { throw 'dev.14 game font checks failed' }
    & .\station.exe
    if ($LASTEXITCODE) { throw 'dev.14 station checks failed' }
    & .\inventory.exe
    if ($LASTEXITCODE) { throw 'dev.14 inventory checks failed' }
} finally {
    Pop-Location
}
