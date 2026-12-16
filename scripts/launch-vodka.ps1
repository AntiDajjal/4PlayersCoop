param([switch]$Check, [switch]$Control)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$root = $PSScriptRoot
$config = Get-Content -Raw -LiteralPath "$root\launcher-config.json" | ConvertFrom-Json
$paths = $config.paths
foreach ($entry in @{
    dataDir='data'; cacheDir='cache'; shaderReplace='shader-replace'
    bindings='bindings.ini'; larpExe='vodka.exe'
}.GetEnumerator()) {
    $path = Join-Path $root $entry.Value
    if ($paths.($entry.Key) -ne $path -or ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected an independent portable path at $path"
    }
}
if (!(Test-Path "$root\data\7952987A\saves") -or !(Test-Path "$root\cache\shaders")) {
    throw "Missing test saves or shader cache"
}
$title = Join-Path $paths.gameDir 'game_scarlett_master.exe'
$pe = [IO.BinaryReader]::new([IO.File]::OpenRead($title))
try {
    $pe.BaseStream.Position = 60
    $pe.BaseStream.Position = $pe.ReadUInt32() + 8
    if ($pe.ReadUInt32() -ne 1794606036) { throw "Unsupported game timestamp" }
} finally { $pe.Dispose() }
$runtime = "$root\coop-runtime"
$manifest = Get-Content -Raw "$runtime\local.json" | ConvertFrom-Json
if ($manifest.abi -ne '1.8') { throw 'Unexpected SHVI ABI' }
foreach ($file in 'vodka-coop.exe','coop-runtime/shvi/shvi_core.dll','coop-runtime/shvi/plugins/story_probe.asi','coop-runtime/shvi/natives/1794606036.json') {
    if ((Get-FileHash -LiteralPath (Join-Path $root $file)).Hash -ne $manifest.files.$file) {
        throw "Wrong local component: $file"
    }
}
Get-ChildItem Env: | Where-Object Name -Match '^(LARP_|VICTORY_SCRIPTHOOK)' |
    ForEach-Object { Remove-Item "Env:$($_.Name)" }
$env:LARP_GAME_DIR = $paths.gameDir
$env:LARP_DATA_DIR = $paths.dataDir
$env:LARP_CACHE_DIR = $paths.cacheDir
$env:LARP_MNK_BINDINGS = $paths.bindings
$env:LARP_SHADER_REPLACE = $paths.shaderReplace
$env:LARP_DLSS_PATH = "$root\dlss"
$env:LARP_FSR_PATH = "$root\fsr"
$env:LARP_XESS_PATH = "$root\xess"
$env:LARP_RT = 'hardware'
$env:LARP_ULTRAWIDE = '0'
$env:LARP_RESOLUTION = $config.launch.resolution
$env:LARP_DLSS_PRESET = $config.launch.dlssPreset
$env:LARP_SUBRENDER_WORKERS = '8'
$env:LARP_LAZY_PIPELINES = '0'
$env:LARP_PERF_OVERLAY = '0'
$env:LARP_NO_MODS = '1'
# Keep VODKA's native DualShock/DualSense reader active alongside XInput.
$env:LARP_DUALSENSE = 'auto'
$env:LARP_DS_TRIGGERS = '0'
$env:LARP_DS_HAPTICS = '0'
$env:LARP_LOG = 'info'
$env:NO_COLOR = '1'
$mode = 'control'
if (!$Control) {
    $mode = 'coop'
    $env:VICTORY_SCRIPTHOOK = '1'
    $env:VICTORY_SCRIPTHOOK_DIR = $runtime
}
Write-Host "Mode: $mode"
$exe = "$root\vodka-coop.exe"
if ($Check) {
    $report = & $exe config
    $report
    if ($LASTEXITCODE -or ($report -match 'POLICY VIOLATION')) { throw 'Host path check failed' }
    foreach ($path in $paths.dataDir,$paths.cacheDir,$paths.gameDir) {
        if (!($report -like "*$path*")) { throw "Host did not confirm $path" }
    }
    if ($Control) {
        if ($env:VICTORY_SCRIPTHOOK -or $env:VICTORY_SCRIPTHOOK_DIR) { throw "Unexpected SHVI environment" }
    } else {
        Write-Host "SHVI root: $runtime"
    }
    exit 0
}
if (Get-Process -Name vodka,vodka-coop,vodka-launcher -ErrorAction SilentlyContinue) {
    throw 'Close VODKA and its launcher first.'
}
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$log = "$runtime\play-$mode-$stamp"
$arguments = @('run', ('"' + $title + '"'), '--execute', '--console', $config.launch.console,
    '--stream-budget', [string]$config.launch.streamBudget, '--')
if ($config.launch.skipIntro) { $arguments += '-skipToIIS' }
Write-Host "Session logs: $log.out.log and $log.err.log"
$shviLog = "$runtime\shvi\shvi.log"
$started = Get-Date
$p = Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $arguments -Wait -PassThru -NoNewWindow -RedirectStandardOutput "$log.out.log" -RedirectStandardError "$log.err.log"
if (!$Control -and (Test-Path $shviLog) -and (Get-Item $shviLog).LastWriteTime -ge $started) {
    Copy-Item -LiteralPath $shviLog -Destination "$log.shvi.log"
}
exit $p.ExitCode
