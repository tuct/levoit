<#
.SYNOPSIS
Records one capture with the UART listener into devices/<model>/uart/listener/.

.DESCRIPTION
Runs record.py over Wi-Fi (or USB with -Port). The capture goes to
devices/<Model>/uart/listener/<Name>.txt. The raw log goes to
tools/uart-listener/logs/, which git ignores: it holds the host name and IP
address of the listener. An existing capture is never overwritten.

The Python that runs record.py must have ESPHome. The script uses
$env:ESPHOME_PYTHON if it is set, else the installed Python with the newest
ESPHome.

.EXAMPLE
.\tools\uart-listener\record.ps1 -Model levoit-vital200s -Name cold_boot

.EXAMPLE
.\tools\uart-listener\record.ps1 -Model levoit-vital200s -Name stock_acks -Device 192.168.1.50

.EXAMPLE
.\tools\uart-listener\record.ps1 -Model levoit-vital200s -Name cold_boot -Port COM5
#>
param(
    [Parameter(Mandatory = $true)][string]$Model,
    [Parameter(Mandatory = $true)][string]$Name,
    [string]$Device = "OTA",
    [string]$Port,
    [string]$Yaml = (Join-Path $PSScriptRoot "uart-listener.yaml")
)
$ErrorActionPreference = "Stop"

if ($Name -notmatch '^[A-Za-z0-9_-]+$') { throw "Use only letters, digits, '-' and '_' in -Name." }
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$deviceDir = Join-Path $repo "devices\$Model"
if (-not (Test-Path -LiteralPath $deviceDir -PathType Container)) { throw "There is no folder devices\$Model." }

$outDir = Join-Path $deviceDir "uart\listener"
$out = Join-Path $outDir "$Name.txt"
$logDir = Join-Path $PSScriptRoot "logs"
$rawLog = Join-Path $logDir "$Model-$Name.log"
foreach ($f in @($out, $rawLog)) {
    if (Test-Path -LiteralPath $f) { throw "$f exists. Use another -Name, or move the file first." }
}

function Get-EsphomeVersion([string]$exe) {
    try {
        $v = & $exe -c "import esphome.const as c; print(c.__version__)" 2>$null
        if ($LASTEXITCODE -eq 0 -and $v) { return [string]$v }
    } catch {}
    return $null
}

function Find-EsphomePython {
    if ($env:ESPHOME_PYTHON) { return $env:ESPHOME_PYTHON }
    $candidates = @()
    $cmd = Get-Command python -ErrorAction SilentlyContinue
    if ($cmd) { $candidates += $cmd.Source }
    if (Get-Command py -ErrorAction SilentlyContinue) {
        # "py -0p" lists each installed Python with its path.
        $candidates += (& py -0p 2>$null) | ForEach-Object { ($_ -split '\s+')[-1] } | Where-Object { $_ -match '\.exe$' }
    }
    $best = $null; $bestVersion = $null
    foreach ($exe in ($candidates | Select-Object -Unique)) {
        $v = Get-EsphomeVersion $exe
        if (-not $v) { continue }
        $parsed = $null
        if (-not [version]::TryParse(($v -replace '[^0-9.].*$', ''), [ref]$parsed)) { continue }
        if ($null -eq $bestVersion -or $parsed -gt $bestVersion) { $best = $exe; $bestVersion = $parsed }
    }
    if (-not $best) { throw "No Python with ESPHome found. Set `$env:ESPHOME_PYTHON to one." }
    return $best
}

$python = Find-EsphomePython
Write-Host "Python: $python (ESPHome $(Get-EsphomeVersion $python))"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
New-Item -ItemType Directory -Force -Path $logDir | Out-Null

$recordArgs = @((Join-Path $PSScriptRoot "record.py"))
if ($Port) { $recordArgs += @("--port", $Port) } else { $recordArgs += @("--esphome", $Yaml, "--device", $Device) }
$recordArgs += @("--raw-log", $rawLog, "--title", "$Model $Name", $out)
# record.py reports on stderr. Windows PowerShell can turn such lines into
# errors, and "Stop" would then end the recording.
$ErrorActionPreference = "Continue"
& $python @recordArgs
exit $LASTEXITCODE
