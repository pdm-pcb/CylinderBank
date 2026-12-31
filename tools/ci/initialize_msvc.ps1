param(
    [ValidateSet("minimum", "modern")]
    [string]$Profile = "minimum"
)

$ErrorActionPreference = "Stop"

$vswhere = Join-Path `
    ${env:ProgramFiles(x86)} `
    "Microsoft Visual Studio/Installer/vswhere.exe"

$vsPath = & $vswhere `
    -latest `
    -products "*" `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath

if ($LASTEXITCODE -ne 0 -or -not $vsPath) {
    throw "No suitable Visual Studio installation found"
}

$vcvars = Join-Path `
    $vsPath `
    "VC/Auxiliary/Build/vcvarsall.bat"

if (-not (Test-Path $vcvars)) {
    throw "vcvarsall.bat not found: $vcvars"
}

$vcvarsArgs = "x64"

if ($Profile -eq "minimum") {
    $vcvarsArgs += " -vcvars_ver=14.44"
}

$command = 'call "{0}" {1} >nul && set' -f `
    $vcvars, $vcvarsArgs

$startInfo = [System.Diagnostics.ProcessStartInfo]::new()
$startInfo.FileName = $env:ComSpec
$startInfo.Arguments = '/d /s /c "' + $command + '"'
$startInfo.UseShellExecute = $false
$startInfo.RedirectStandardOutput = $true

$process = [System.Diagnostics.Process]::Start($startInfo)
$output = $process.StandardOutput.ReadToEnd()
$process.WaitForExit()
$exitCode = $process.ExitCode
$process.Dispose()

if ($exitCode -ne 0) {
    throw "MSVC environment initialization failed"
}

foreach ($line in ($output -split "\r?\n")) {
    if ($line -match '^([^=]+)=(.*)$') {
        [Environment]::SetEnvironmentVariable(
            $Matches[1],
            $Matches[2],
            "Process"
        )
    }
}

if ($Profile -eq "minimum" -and
    $env:VCToolsVersion -notmatch '^14\.44(\.|$)') {
    throw "Expected toolset 14.44; found $env:VCToolsVersion"
}

if ($env:VSCMD_ARG_TGT_ARCH -ne "x64") {
    throw "Expected an x64 target"
}

$compiler = Get-Command cl.exe -ErrorAction Stop

Write-Host "Visual Studio: $vsPath"
Write-Host "MSVC toolset: $env:VCToolsVersion"
Write-Host "Windows SDK: $env:WindowsSDKVersion"
Write-Host "Compiler: $($compiler.Source)"