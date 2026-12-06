#requires -Version 7.0
param(
    [ValidateSet('hello', 'ble', 'bringup', 'ui_demo', 'product')]
    [string]$Example = 'hello',
    [ValidateRange(1, 32)]
    [int]$Jobs = 4,
    [switch]$ResourceProbe,
    [switch]$StorageProbe,
    [switch]$FsProbe,
    [switch]$CycleLog,
    [switch]$OtaRollbackTest,
    [switch]$DisableFpsOverlay,
    [ValidateSet('development', 'release', 'power_baseline')]
    [string]$ProductProfile = 'development',
    [switch]$DevUsbUart,
    [ValidateSet('uart', 'sensor', 'minimum', 'advertising', 'paired')]
    [string]$PowerDiagnostic
)
if ($DisableFpsOverlay -and $Example -ne 'product') { throw '-DisableFpsOverlay requires -Example product.' }
if ($ResourceProbe -and $Example -ne 'product') { throw '-ResourceProbe requires -Example product.' }
if ($StorageProbe -and $Example -ne 'product') { throw '-StorageProbe requires -Example product.' }
if ($FsProbe -and $Example -ne 'product') { throw '-FsProbe requires -Example product.' }
if ($CycleLog -and $Example -ne 'product') { throw '-CycleLog requires -Example product.' }
if ($OtaRollbackTest -and ($Example -ne 'product' -or $ResourceProbe -or $StorageProbe -or $FsProbe -or $CycleLog)) {
    throw '-OtaRollbackTest requires an ordinary Product build.'
}
if ($PSBoundParameters.ContainsKey('ProductProfile') -and $Example -ne 'product') {
    throw '-ProductProfile requires -Example product.'
}
if ($PowerDiagnostic -and ($Example -ne 'product' -or $ProductProfile -ne 'power_baseline' -or
    $ResourceProbe -or $StorageProbe -or $FsProbe -or $CycleLog -or $OtaRollbackTest -or $DisableFpsOverlay)) {
    throw '-PowerDiagnostic requires an unmodified Product power_baseline configuration.'
}
$allowDevUsbUart = $Example -eq 'product' -and $ProductProfile -eq 'development' -and
    -not ($ResourceProbe -or $StorageProbe -or $FsProbe -or $CycleLog)
if ($DevUsbUart -and -not $allowDevUsbUart) {
    throw '-DevUsbUart requires an ordinary Product development build.'
}
$devUsbUartEnabled = $allowDevUsbUart -and (-not $PSBoundParameters.ContainsKey('DevUsbUart') -or $DevUsbUart)
if (([int][bool]$StorageProbe + [int][bool]$ResourceProbe + [int][bool]$FsProbe + [int][bool]$CycleLog) -gt 1) { throw 'Select one diagnostic build.' }
. "$PSScriptRoot/Set-LocalEnvironment.ps1"
# Piped Rich output otherwise defaults to 80 columns and clips the size table.
$env:COLUMNS = '120'
Enable-SdkEnvironment
$projects = @{
    hello = Join-Path $SdkRoot 'example/get-started/hello_world/rtt/project'
    ble = Join-Path $SdkRoot 'example/ble/peripheral/project'
    bringup = Join-Path $ProjectRoot 'apps/bringup/project'
    ui_demo = Join-Path $ProjectRoot 'apps/ui_demo/project'
    product = Join-Path $ProjectRoot 'apps/product/project'
}
$projectPath = $projects[$Example]
$board = $SdkLock.board
$runDir = Join-Path $ProjectRoot ("artifacts/{0}/{1}" -f $Example, (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $runDir -Force | Out-Null
$buildExit = 1
$startedAt = (Get-Date).ToString('o')
$sconsArgs = @("--board=$board", "-j$Jobs")
$boardSources = @()
$boardPath = Join-Path $SdkRoot "customer/boards/$board"
if ($Example -in 'bringup', 'ui_demo', 'product') {
    $boardSearch = Join-Path $ProjectRoot 'boards'
    $boardPath = Join-Path $boardSearch $board
    $boardSources = @(Get-WristFlowBoardSourceFiles $boardPath)
    $sconsArgs += "--board_search_path=$boardSearch"
} else {
    $env:SIFLI_SDK_BOARD_SEARCH_PATH = $null
}
if ($ResourceProbe) { $sconsArgs += 'resource_probe=1' }
if ($StorageProbe) { $sconsArgs += 'storage_probe=1' }
if ($FsProbe) { $sconsArgs += 'fs_probe=1' }
if ($CycleLog) { $sconsArgs += 'cycle_log=1' }
if ($OtaRollbackTest) { $sconsArgs += 'ota_rollback_test=1' }
if ($DisableFpsOverlay) { $sconsArgs += 'wf_fps_overlay=0' }
if ($Example -eq 'product') {
    $sconsArgs += "product_profile=$($ProductProfile.ToLowerInvariant())"
    $sconsArgs += "dev_usb_uart=$([int]$devUsbUartEnabled)"
    if ($PowerDiagnostic) { $sconsArgs += "power_diagnostic=$($PowerDiagnostic.ToLowerInvariant())" }
}
Push-Location $projectPath
try {
    & scons @sconsArgs *>&1 | Tee-Object -FilePath (Join-Path $runDir 'build.log')
    $buildExit = $LASTEXITCODE
}
finally { Pop-Location }

$buildDir = Join-Path $projectPath "build_${board}_hcpu"
if (-not (Test-Path $buildDir)) { $buildDir = Join-Path $projectPath "build_$board" }
$files = @()
if (Test-Path $buildDir) {
    $files = @(Get-ChildItem $buildDir -Recurse -File | Where-Object {
        $_.Extension -in '.elf', '.axf', '.bin', '.hex', '.map' -or $_.Name -in '.config', 'rtconfig.h', 'sftool_param.json'
    } | ForEach-Object {
        [ordered]@{ path = $_.FullName; bytes = $_.Length; sha256 = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
    })
    foreach ($name in '.config', 'rtconfig.h') {
        $configPath = Join-Path $buildDir $name
        if (Test-Path $configPath) { Copy-Item -LiteralPath $configPath -Destination $runDir }
    }
}
$sourceFiles = @(Get-ChildItem -LiteralPath $projectPath -File)
$sourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $projectPath '../src') -Recurse -File)
$boardOverrides = Join-Path $projectPath "${board}_hcpu"
if (Test-Path -LiteralPath $boardOverrides) {
    $sourceFiles += @(Get-ChildItem -LiteralPath $boardOverrides -Recurse -File)
}
if ($Example -in 'ui_demo', 'product') {
    $uiRoot = Join-Path $ProjectRoot 'ui/xml'
    foreach ($directory in '', 'components', 'screens', 'fonts', 'images') {
        $sourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $uiRoot $directory) -File)
    }
    foreach ($directory in 'core', 'ui/runtime') {
        $sourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $ProjectRoot $directory) -Recurse -File)
    }
}
$sourceHashes = @(($boardSources + @($sourceFiles | Where-Object {
    $_.Name -match '^(SConstruct|SConscript|Kconfig.*|proj.conf|rtconfig.py|ptab.json)$' -or $_.Extension -in '.c', '.h', '.xml', '.ttf', '.png'
})) | ForEach-Object {
    [ordered]@{ path = $_.FullName; sha256 = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
})
$firmwarePath = $null
$artifactValidationError = $null
if ($buildExit -eq 0) {
    try {
        foreach ($required in 'main.elf', '.config', 'rtconfig.h', 'sftool_param.json') {
            $requiredPath = Join-Path $buildDir $required
            if (-not (Test-Path -LiteralPath $requiredPath -PathType Leaf) -or (Get-Item -LiteralPath $requiredPath).Length -eq 0) {
                throw "Required build artifact missing or empty: $requiredPath"
            }
        }
        # The SDK's legacy and YAML partition formats emit different binary layouts.
        $manifest = Get-Content -LiteralPath (Join-Path $buildDir 'sftool_param.json') -Raw -Encoding utf8 | ConvertFrom-Json
        $images = @($manifest.write_flash.files)
        foreach ($name in 'main.bin', 'bootloader.bin', 'ftab.bin') {
            $matchingImages = @($images | Where-Object { [IO.Path]::GetFileName($_.path) -eq $name })
            if ($matchingImages.Count -ne 1) { throw "Expected one $name in sftool_param.json." }
            if ($name -eq 'main.bin') { $firmwarePath = Join-Path $buildDir $matchingImages[0].path }
        }
        foreach ($image in $images) {
            if ([string]::IsNullOrWhiteSpace($image.path)) { throw 'Empty image path in sftool_param.json.' }
            $imagePath = Join-Path $buildDir $image.path
            if (-not (Test-Path -LiteralPath $imagePath -PathType Leaf) -or (Get-Item -LiteralPath $imagePath).Length -eq 0) {
                throw "Manifest image missing or empty: $imagePath"
            }
        }
    }
    catch { $artifactValidationError = $_.Exception.Message }
}
$record = [ordered]@{
    started_at = $startedAt
    date = (Get-Date).ToString('o')
    example = $Example
    command = "scons $($sconsArgs -join ' ')"
    resource_probe = [bool]$ResourceProbe
    storage_probe = [bool]$StorageProbe
    fs_probe = [bool]$FsProbe
    cycle_log = [bool]$CycleLog
    ota_rollback_test = [bool]$OtaRollbackTest
    product_profile = if ($Example -eq 'product') { $ProductProfile.ToLowerInvariant() } else { $null }
    dev_usb_uart = $devUsbUartEnabled
    power_diagnostic = if ($PowerDiagnostic) { $PowerDiagnostic.ToLowerInvariant() } else { $null }
    working_directory = $projectPath
    board = $board
    board_path = $boardPath
    sdk_commit = (Get-CheckedOutput git @('-C', $SdkRoot, 'rev-parse', 'HEAD'))
    submodules = @(Get-CheckedOutput git @('-C', $SdkRoot, 'submodule', 'status', '--recursive'))
    sdk_changes = @(Get-CheckedOutput git @('-C', $SdkRoot, 'status', '--short'))
    python = (Get-CheckedOutput python @('--version'))
    compiler = @(Get-CheckedOutput arm-none-eabi-gcc @('--version'))[0]
    scons = @(Get-CheckedOutput scons @('--version'))
    exit_code = $buildExit
    artifact_validation_passed = ($buildExit -eq 0 -and $null -eq $artifactValidationError)
    artifact_validation_error = $artifactValidationError
    firmware_path = $firmwarePath
    hardware_verified = $false
    project_sources = $sourceHashes
    build_directory = $buildDir
    artifacts = $files
}
$record | ConvertTo-Json -Depth 6 | Set-Content (Join-Path $runDir 'result.json') -Encoding utf8
Write-Host "Build evidence: $runDir"
if ($buildExit -ne 0) { throw "Build failed with exit code $buildExit. See build.log." }
if ($artifactValidationError) { throw $artifactValidationError }
Write-Host "BUILD SUCCEEDED: $Example ($board)"
Write-Host "Firmware: $firmwarePath"
