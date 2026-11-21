# Flash the four player consoles one after another.
# Connect each console when prompted. Usage: .\tools\flash_all_players.ps1 [-Port COM5]
param([string]$Port = "")

$playerDir = Join-Path $PSScriptRoot "..\player"
Push-Location $playerDir
try {
    foreach ($id in 1..4) {
        Read-Host "Connect player $id console and press Enter"
        $pioArgs = @("run", "-e", "player$id", "-t", "upload")
        if ($Port) { $pioArgs += @("--upload-port", $Port) }
        & pio @pioArgs
        if ($LASTEXITCODE -ne 0) { Write-Error "Upload for player $id failed"; exit 1 }
    }
} finally {
    Pop-Location
}
