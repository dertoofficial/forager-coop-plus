function Resolve-ForagerGameDirectory {
    param(
        [string]$GameDir,
        [switch]$RequireExplicit
    )

    if (-not $GameDir) { $GameDir = $env:FORAGER_GAME_DIR }
    if ($GameDir) {
        if (-not (Test-Path -LiteralPath (Join-Path $GameDir 'Forager.exe') -PathType Leaf)) {
            throw "Forager.exe not found in '$GameDir'."
        }
        return (Get-Item -LiteralPath $GameDir).FullName
    }

    if ($RequireExplicit) {
        throw 'Set FORAGER_GAME_DIR to the game directory used for manual testing.'
    }

    $uninstallKey = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 751780'
    $steamApp = Get-ItemProperty -LiteralPath $uninstallKey -ErrorAction SilentlyContinue
    $steam = Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue
    $candidates = @($steamApp.InstallLocation)
    if ($steam.SteamPath) {
        $candidates += Join-Path $steam.SteamPath 'steamapps\common\Forager'
    }
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate 'Forager.exe') -PathType Leaf)) {
            return (Get-Item -LiteralPath $candidate).FullName
        }
    }

    throw 'Forager.exe not found. Pass -GameDir with the Steam game directory or set FORAGER_GAME_DIR.'
}
