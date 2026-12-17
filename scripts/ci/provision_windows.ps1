$ErrorActionPreference = "Stop"

$sdkVersion = "1.4.363.1"
$sdkSha256 = "c02932bd9a968b22d404536108adaacac908c081cd6b0113f5bfefc523dd0a6a"

$sdkRoot = Join-Path $env:RUNNER_TEMP "vulkan-sdk"
$sdkDir = Join-Path $sdkRoot $sdkVersion

$cacheDir = Join-Path $env:GITHUB_WORKSPACE "build/ci-downloads/vulkan-sdk"

$installerName = "vulkansdk-windows-X64-$sdkVersion.exe"
$installerPath = Join-Path $cacheDir $installerName

$url = "https://sdk.lunarg.com/sdk/download/$sdkVersion/windows/$installerName"

New-Item `
    -ItemType Directory `
    -Path $sdkRoot, $cacheDir `
    -Force | Out-Null

if (-not (Test-Path $installerPath)) {
    Write-Host "Downloading Vulkan SDK $sdkVersion"
    Invoke-WebRequest -Uri $url -OutFile $installerPath
}
else {
    Write-Host "Using cached Vulkan SDK $sdkVersion"
}

$actualSha256 = (
    Get-FileHash `
        -Path $installerPath `
        -Algorithm SHA256
).Hash

if ($actualSha256 -ne $sdkSha256) {
    throw "Vulkan SDK checksum verification failed"
}

Write-Host "Vulkan SDK checksum verified"

$installerArgs = @(
    "--root"
    "`"$sdkDir`""
    "--accept-licenses"
    "--default-answer"
    "--confirm-command"
    "install"
)

$process = Start-Process `
    -FilePath $installerPath `
    -ArgumentList $installerArgs `
    -Wait `
    -PassThru

if ($process.ExitCode -ne 0) {
    throw "Vulkan SDK installer failed: $($process.ExitCode)"
}

$includeDir = Join-Path $sdkDir "Include"
$binDir = Join-Path $sdkDir "Bin"
$loaderLibrary = Join-Path $sdkDir "Lib/vulkan-1.lib"

if (-not (Test-Path "$includeDir/vulkan/vulkan.hpp")) {
    throw "Vulkan-Hpp headers not found"
}

if (-not (Test-Path $loaderLibrary)) {
    throw "Vulkan loader import library not found"
}

@(
    "VULKAN_SDK=$sdkDir"
    "VULKAN_LOADER_LIBRARY=$loaderLibrary"
) | Out-File `
    -FilePath $env:GITHUB_ENV `
    -Encoding utf8 `
    -Append

$binDir | Out-File `
    -FilePath $env:GITHUB_PATH `
    -Encoding utf8 `
    -Append

Write-Host "Vulkan SDK provisioned: $sdkVersion"