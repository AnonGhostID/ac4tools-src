#Requires -Version 5.1
<#
.SYNOPSIS
    Standalone build and deployment script for AC4Tools.asi.

.DESCRIPTION
    Builds bin\AC4Tools.asi with the MSVC x86 toolset (static CRT, /MT) and
    then replaces only <GameDir>\scripts\AC4Tools.asi.

    This script is self-contained: it locates Visual Studio with vswhere,
    selects the latest VC Tools x86 compiler and the matching Windows SDK
    from KitsRoot10, and invokes rc.exe / cl.exe / dumpbin.exe directly.
    It does not call build.bat, tools\setup_x86.bat, package_release.* or
    any other repository script.

    Deployment replaces ONLY <GameDir>\scripts\AC4Tools.asi (creating the
    scripts directory if absent). It never modifies any config, log, loader,
    game executable, or any other file in the game directory. Replacement is
    staged in the scripts directory, SHA-256 verified before the swap and
    again after it, swapped with [System.IO.File]::Replace when the target
    exists ([System.IO.File]::Move otherwise), and staging/backup files are
    cleaned up in a finally block.

.PARAMETER GameDir
    Directory containing AC4BFSP.exe.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\build_deploy.ps1
    powershell -ExecutionPolicy Bypass -File .\build_deploy.ps1 -GameDir 'D:\Games\Assassins Creed IV Black Flag'
#>
param(
    [string]$GameDir = 'D:\Games\Assassins Creed IV Black Flag'
)

$ErrorActionPreference = 'Stop'

function Assert-GameReady {
    param(
        [string]$GameDir
    )

    if ([string]::IsNullOrWhiteSpace($GameDir)) {
        throw "GameDir must not be null or empty."
    }

    if (-not (Test-Path -LiteralPath $GameDir -PathType Container)) {
        throw "Game directory does not exist: $GameDir"
    }

    $exePath = Join-Path $GameDir "AC4BFSP.exe"
    if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) {
        throw "Required game executable not found: $exePath"
    }

    $gameProcesses = @(Get-Process -Name "AC4BFSP" -ErrorAction SilentlyContinue)
    if ($gameProcesses.Count -gt 0) {
        $processIds = ($gameProcesses | ForEach-Object { $_.Id }) -join ", "
        throw "AC4BFSP is running (PID: $processIds). Close the game before replacing AC4Tools.asi."
    }

    return $true
}

function Publish-Asi {
    param(
        [string]$GameDir,
        [string]$AsiPath
    )

    if ([string]::IsNullOrWhiteSpace($AsiPath)) {
        throw "AsiPath must not be null or empty."
    }

    if (-not (Test-Path -LiteralPath $AsiPath -PathType Leaf)) {
        throw "Source ASI file does not exist: $AsiPath"
    }

    # Refuse before touching anything if the game folder is wrong or the
    # game is running.
    $null = Assert-GameReady -GameDir $GameDir

    $scriptsDir = Join-Path $GameDir "scripts"
    $targetPath = Join-Path $scriptsDir "AC4Tools.asi"

    # Create scripts only if absent. Nothing else in GameDir is created
    # or modified.
    if (-not (Test-Path -LiteralPath $scriptsDir -PathType Container)) {
        $null = New-Item -ItemType Directory -Path $scriptsDir -Force -ErrorAction Stop
    }

    $sourceFullPath = [System.IO.Path]::GetFullPath($AsiPath)
    $sourceHash = (Get-FileHash -LiteralPath $sourceFullPath -Algorithm SHA256 -ErrorAction Stop).Hash

    # Stage on the same volume (same directory) as the target so that
    # File.Replace / File.Move below are atomic renames, not copies.
    $stagingToken = [System.Guid]::NewGuid().ToString("N")
    $stagingPath = Join-Path $scriptsDir (".AC4Tools.asi.staging.$stagingToken.tmp")
    $backupPath = Join-Path $scriptsDir (".AC4Tools.asi.backup.$stagingToken.tmp")

    try {
        Copy-Item -LiteralPath $sourceFullPath -Destination $stagingPath -Force -ErrorAction Stop

        $stagingHash = (Get-FileHash -LiteralPath $stagingPath -Algorithm SHA256 -ErrorAction Stop).Hash
        if ($stagingHash -ne $sourceHash) {
            throw "Staged file SHA-256 does not match source. Aborting before replacement. Source: $sourceHash Staged: $stagingHash"
        }

        # The game may have started while the file was being staged.
        $null = Assert-GameReady -GameDir $GameDir

        if (Test-Path -LiteralPath $targetPath -PathType Leaf) {
            [System.IO.File]::Replace($stagingPath, $targetPath, $backupPath)
        }
        else {
            [System.IO.File]::Move($stagingPath, $targetPath)
        }

        $finalHash = (Get-FileHash -LiteralPath $targetPath -Algorithm SHA256 -ErrorAction Stop).Hash
        if ($finalHash -ne $sourceHash) {
            throw "Installed file SHA-256 does not match source. Expected: $sourceHash Actual: $finalHash Target: $targetPath"
        }
    }
    finally {
        if (-not [string]::IsNullOrWhiteSpace($stagingPath) -and [System.IO.File]::Exists($stagingPath)) {
            [System.IO.File]::Delete($stagingPath)
        }

        if (-not [string]::IsNullOrWhiteSpace($backupPath) -and [System.IO.File]::Exists($backupPath)) {
            [System.IO.File]::Delete($backupPath)
        }
    }

    return $targetPath
}

function Invoke-Checked {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [Parameter(Mandatory = $true)][string[]]$Arguments
    )

    & $FilePath @Arguments | Out-Host
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code $LASTEXITCODE`: $FilePath $($Arguments -join ' ')"
    }
}

function Get-VsInstallPath {
    $vswhereCandidates = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'),
        (Join-Path $env:ProgramFiles 'Microsoft Visual Studio\Installer\vswhere.exe')
    )

    $vswhere = $vswhereCandidates |
        Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path -LiteralPath $_ -PathType Leaf) } |
        Select-Object -First 1

    if ([string]::IsNullOrWhiteSpace($vswhere)) {
        throw 'vswhere.exe not found. Install Visual Studio Build Tools with the VC x86/x64 tools.'
    }

    $installPathLines = @(& $vswhere -latest -products '*' -requires 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64' -property installationPath)
    if ($LASTEXITCODE -ne 0) {
        throw "vswhere failed with exit code $LASTEXITCODE."
    }

    $installPath = $installPathLines |
        ForEach-Object { $_.Trim() } |
        Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
        Select-Object -First 1

    if ([string]::IsNullOrWhiteSpace($installPath) -or -not (Test-Path -LiteralPath $installPath -PathType Container)) {
        throw 'vswhere did not return a valid Visual Studio installation path.'
    }

    return $installPath
}

function Get-LatestVcToolsPath {
    param(
        [Parameter(Mandatory = $true)][string]$VsInstallPath
    )

    $msvcRoot = Join-Path $VsInstallPath 'VC\Tools\MSVC'
    if (-not (Test-Path -LiteralPath $msvcRoot -PathType Container)) {
        throw "VC Tools directory not found: $msvcRoot"
    }

    $toolsDir = Get-ChildItem -LiteralPath $msvcRoot -Directory -ErrorAction Stop |
        Sort-Object -Descending -Property @{ Expression = { try { [version]$_.Name } catch { [version]'0.0.0.0' } } } |
        Select-Object -First 1

    if ($null -eq $toolsDir) {
        throw "No VC Tools version found under: $msvcRoot"
    }

    return $toolsDir.FullName
}

function Get-WindowsSdk {
    $registryPaths = @(
        'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots',
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots'
    )

    $kitsRoot = $null
    foreach ($registryPath in $registryPaths) {
        $props = Get-ItemProperty -LiteralPath $registryPath -ErrorAction SilentlyContinue
        if ($null -ne $props -and $props.PSObject.Properties['KitsRoot10'] -and -not [string]::IsNullOrWhiteSpace([string]$props.KitsRoot10)) {
            $kitsRoot = ([string]$props.KitsRoot10).TrimEnd('\')
            break
        }
    }

    if ([string]::IsNullOrWhiteSpace($kitsRoot) -or -not (Test-Path -LiteralPath $kitsRoot -PathType Container)) {
        throw 'Windows SDK KitsRoot10 not found in the registry.'
    }

    $includeRoot = Join-Path $kitsRoot 'Include'
    $libRoot = Join-Path $kitsRoot 'Lib'
    if (-not (Test-Path -LiteralPath $includeRoot -PathType Container) -or -not (Test-Path -LiteralPath $libRoot -PathType Container)) {
        throw "Windows SDK Include/Lib directories not found under: $kitsRoot"
    }

    $includeVersions = @(
        Get-ChildItem -LiteralPath $includeRoot -Directory -ErrorAction Stop |
            Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' } |
            ForEach-Object { $_.Name }
    )
    $libVersions = @(
        Get-ChildItem -LiteralPath $libRoot -Directory -ErrorAction Stop |
            Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' } |
            ForEach-Object { $_.Name }
    )

    $sdkVersion = @($includeVersions | Where-Object { $libVersions -contains $_ }) |
        Where-Object {
            $versionName = $_
            (Test-Path -LiteralPath (Join-Path $includeRoot "$versionName\um") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $includeRoot "$versionName\ucrt") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $includeRoot "$versionName\shared") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $libRoot "$versionName\um\x86") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $libRoot "$versionName\ucrt\x86") -PathType Container) -and
            (Test-Path -LiteralPath (Join-Path $kitsRoot "bin\$versionName\x86\rc.exe") -PathType Leaf)
        } |
        Sort-Object -Descending -Property { [version]$_ } |
        Select-Object -First 1

    if ([string]::IsNullOrWhiteSpace($sdkVersion)) {
        throw "No compatible Windows SDK version (include, lib and rc.exe for x86) found under: $kitsRoot"
    }

    return [pscustomobject]@{
        Root         = $kitsRoot
        Version      = $sdkVersion
        IncludePath  = Join-Path $includeRoot $sdkVersion
        LibPath      = Join-Path $libRoot $sdkVersion
        RcPath       = Join-Path $kitsRoot "bin\$sdkVersion\x86\rc.exe"
        BinX86Path   = Join-Path $kitsRoot "bin\$sdkVersion\x86"
    }
}

function Build {
    $rootDir = $PSScriptRoot
    $binDir = Join-Path $rootDir 'bin'
    $objDir = Join-Path $rootDir 'obj'

    $null = New-Item -ItemType Directory -Force -Path $binDir -ErrorAction Stop
    $null = New-Item -ItemType Directory -Force -Path $objDir -ErrorAction Stop

    $vsInstallPath = Get-VsInstallPath
    $vcToolsPath = Get-LatestVcToolsPath -VsInstallPath $vsInstallPath

    # Prefer the 64-bit host x86-target compiler; fall back to Hostx86\x86.
    $vcBinDir = Join-Path $vcToolsPath 'bin\Hostx64\x86'
    if (-not (Test-Path -LiteralPath (Join-Path $vcBinDir 'cl.exe') -PathType Leaf)) {
        $vcBinDir = Join-Path $vcToolsPath 'bin\Hostx86\x86'
    }

    $clPath = Join-Path $vcBinDir 'cl.exe'
    $linkPath = Join-Path $vcBinDir 'link.exe'
    $dumpbinPath = Join-Path $vcBinDir 'dumpbin.exe'
    $vcIncludePath = Join-Path $vcToolsPath 'include'
    $vcLibPath = Join-Path $vcToolsPath 'lib\x86'

    foreach ($requiredPath in @($clPath, $linkPath, $dumpbinPath, $vcIncludePath, $vcLibPath)) {
        if (-not (Test-Path -LiteralPath $requiredPath)) {
            throw "Required MSVC x86 tool or directory not found: $requiredPath"
        }
    }

    $sdk = Get-WindowsSdk

    $includeDirs = @(
        $vcIncludePath
        (Join-Path $sdk.IncludePath 'ucrt')
        (Join-Path $sdk.IncludePath 'um')
        (Join-Path $sdk.IncludePath 'shared')
    )
    $cppWinRtInclude = Join-Path $sdk.IncludePath 'cppwinrt'
    if (Test-Path -LiteralPath $cppWinRtInclude -PathType Container) {
        $includeDirs += $cppWinRtInclude
    }

    $env:INCLUDE = ($includeDirs -join ';')
    $env:LIB = (@(
        $vcLibPath
        (Join-Path $sdk.LibPath 'ucrt\x86')
        (Join-Path $sdk.LibPath 'um\x86')
    ) -join ';')
    $env:LIBPATH = $vcLibPath
    $env:PATH = $vcBinDir + ';' + $sdk.BinX86Path + ';' + $env:PATH

    $resourcePath = Join-Path $objDir 'AC4Tools.res'
    $resourceScriptPath = Join-Path $rootDir 'AC4Tools.rc'
    $asiPath = Join-Path $binDir 'AC4Tools.asi'

    # Remove any stale output so that a successful exit from Build is the
    # only way bin\AC4Tools.asi can be present for publication.
    if (Test-Path -LiteralPath $asiPath -PathType Leaf) {
        Remove-Item -LiteralPath $asiPath -Force -ErrorAction Stop
    }

    Invoke-Checked -FilePath $sdk.RcPath -Arguments @(
        '/nologo',
        '/fo', $resourcePath,
        $resourceScriptPath
    )

    $sourcePaths = @(
        (Join-Path $rootDir 'AC4Tools.cpp')
        (Join-Path $rootDir 'third_party\imgui\imgui.cpp')
        (Join-Path $rootDir 'third_party\imgui\imgui_draw.cpp')
        (Join-Path $rootDir 'third_party\imgui\imgui_tables.cpp')
        (Join-Path $rootDir 'third_party\imgui\imgui_widgets.cpp')
        (Join-Path $rootDir 'third_party\imgui\backends\imgui_impl_dx11.cpp')
        (Join-Path $rootDir 'third_party\imgui\backends\imgui_impl_win32.cpp')
        (Join-Path $rootDir 'third_party\minhook\src\buffer.c')
        (Join-Path $rootDir 'third_party\minhook\src\hook.c')
        (Join-Path $rootDir 'third_party\minhook\src\trampoline.c')
        (Join-Path $rootDir 'third_party\minhook\src\hde\hde32.c')
        $resourcePath
    )

    $clArguments = @(
        '/nologo',
        '/O2',
        '/EHsc',
        '/LD',
        '/MT',
        '/std:c++17',
        ('/I' + (Join-Path $rootDir 'third_party\imgui'))
        ('/I' + (Join-Path $rootDir 'third_party\minhook\include'))
        ('/I' + (Join-Path $rootDir 'third_party\minhook\src'))
        ('/Fo' + $objDir + '\')
        ('/Fe:' + $asiPath)
    ) + $sourcePaths + @(
        '/link',
        '/DLL',
        '/NOLOGO',
        'user32.lib',
        'gdi32.lib',
        'd3d11.lib',
        'dxgi.lib',
        'dinput8.lib',
        'dxguid.lib',
        'advapi32.lib'
    )

    Invoke-Checked -FilePath $clPath -Arguments $clArguments

    if (-not (Test-Path -LiteralPath $asiPath -PathType Leaf)) {
        throw "Build finished but the output was not created: $asiPath"
    }

    $headersOutput = @(& $dumpbinPath /nologo /headers $asiPath)
    if ($LASTEXITCODE -ne 0) {
        throw "dumpbin /headers failed with exit code $LASTEXITCODE`: $asiPath"
    }
    if ((-join $headersOutput) -notmatch '14C machine \(x86\)') {
        throw "Build output is not x86 (expected '14C machine (x86)'): $asiPath"
    }

    $dependentsOutput = @(& $dumpbinPath /nologo /dependents $asiPath)
    if ($LASTEXITCODE -ne 0) {
        throw "dumpbin /dependents failed with exit code $LASTEXITCODE`: $asiPath"
    }

    $dependentDlls = @(
        $dependentsOutput |
            ForEach-Object { $_.Trim() } |
            Where-Object { $_ -match '\.dll$' } |
            ForEach-Object { ($_ -split '\\')[-1] }
    )

    $forbiddenPattern = '^(MSVCP\d+\.dll|MSVCP\d+D\.dll|VCRUNTIME\d+\.dll|VCRUNTIME\d+D\.dll|ucrtbase\.dll|api-ms-win-crt-[^\.]+\.dll|msvcr\d+\.dll|mfc\d+\.dll|libstdc\+\+\.dll|libgcc\S*\.dll|libwinpthread\S*\.dll)$'
    $forbiddenDlls = @($dependentDlls | Where-Object { $_ -match $forbiddenPattern })
    if ($forbiddenDlls.Count -gt 0) {
        throw "Build output has forbidden dynamic runtime imports ($($forbiddenDlls -join ', ')): $asiPath"
    }

    return $asiPath
}

$pushedLocation = $false
try {
    Push-Location -LiteralPath $PSScriptRoot
    $pushedLocation = $true

    $null = Assert-GameReady -GameDir $GameDir

    $builtAsiPath = Build
    if ([string]::IsNullOrWhiteSpace([string]$builtAsiPath) -or -not (Test-Path -LiteralPath $builtAsiPath -PathType Leaf)) {
        throw "Successful build did not produce bin\AC4Tools.asi; nothing was published."
    }

    $null = Assert-GameReady -GameDir $GameDir

    $installedAsiPath = Publish-Asi -GameDir $GameDir -AsiPath $builtAsiPath

    Write-Host "Built and installed AC4Tools.asi:"
    Write-Host "  Source : $builtAsiPath"
    Write-Host "  Target : $installedAsiPath"
}
finally {
    if ($pushedLocation) {
        Pop-Location
    }
}
