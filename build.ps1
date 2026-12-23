<#
.SYNOPSIS
    Builds, tests and starts DokoCount.

.DESCRIPTION
    .\build.ps1 [msvc|android] [-Config Debug] [-Test] [-Run] [-Install] [-Fresh] [-Jobs n]

      msvc      Visual Studio's compiler: build\msvc (the solution is there), the program and the tools in bin\msvc
      android   the NDK (arm64-v8a): build\android, the APK in bin\android\DokoCount.apk

    -Config Debug   the Debug configuration (msvc only): the exe stays in build\msvc\Debug
    -Test           run the tests afterwards (ctest; msvc only)
    -Run            start the program from bin\msvc afterwards
    -Install        android: install the APK on the connected phone with adb
    -Fresh          configure from scratch (cmake --fresh); nothing is deleted

    The Android tools are looked for in C:\Android-Buildtools\sdk (ANDROID_HOME overrides) and the Java of
    Android Studio (JAVA_HOME overrides).

.EXAMPLE
    .\build.ps1 -Test
    .\build.ps1 android
#>
param(
    [Parameter(Position = 0)][ValidateSet("msvc", "android")][string]$Preset = "msvc",
    [ValidateSet("Release", "Debug")][string]$Config = "Release",
    [switch]$Test,
    [switch]$Run,
    [switch]$Install,
    [switch]$Fresh,
    # The machine is shared with other builds and with the user: at most 8 jobs.
    [int]$Jobs = 8
)
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot

if ($Preset -eq "android") {
    if (-not $env:ANDROID_HOME) { $env:ANDROID_HOME = "C:\Android-Buildtools\sdk" }
    if (-not $env:JAVA_HOME) { $env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr" }
    if (-not $env:DOKO_NDK) {
        $ndk = Get-ChildItem (Join-Path $env:ANDROID_HOME "ndk") -Directory | Sort-Object Name | Select-Object -Last 1
        if (-not $ndk) { throw "no NDK in $env:ANDROID_HOME\ndk" }
        $env:DOKO_NDK = $ndk.FullName
    }
    if (-not $env:DOKO_NINJA) {
        $vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
        $env:DOKO_NINJA = Join-Path $vs "Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    }
}

Push-Location $root
try {
    $configure = @("--preset", $Preset)
    if ($Fresh) { $configure += "--fresh" }
    & cmake @configure
    if ($LASTEXITCODE -ne 0) { throw "configure failed" }
    $buildPreset = if ($Config -eq "Debug" -and $Preset -eq "msvc") { "msvc-debug" } else { $Preset }
    & cmake --build --preset $buildPreset --parallel $Jobs
    if ($LASTEXITCODE -ne 0) { throw "build failed" }
    if ($Preset -eq "android") {
        & python (Join-Path $root "tools\android_apk.py")
        if ($LASTEXITCODE -ne 0) { throw "packing the APK failed" }
        if ($Install) {
            & (Join-Path $env:ANDROID_HOME "platform-tools\adb.exe") install -r (Join-Path $root "bin\android\DokoCount.apk")
            if ($LASTEXITCODE -ne 0) { throw "adb install failed" }
        }
    }
    elseif ($Test) {
        & ctest --preset $buildPreset --parallel $Jobs
        if ($LASTEXITCODE -ne 0) { throw "tests failed" }
    }
} finally {
    Pop-Location
}

if ($Preset -eq "msvc") {
    $exe = if ($Config -eq "Debug") { Join-Path $root "build\msvc\Debug\DokoCount.exe" } else { Join-Path $root "bin\msvc\DokoCount.exe" }
    Write-Host "program: $exe"
    if ($Run) {
        if (-not (Test-Path $exe)) { throw "not found: $exe" }
        Start-Process $exe
    }
}
