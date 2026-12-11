<#
.SYNOPSIS
  DZ LIVE STUDIO CI build script (Windows x64).

.DESCRIPTION
  Stage "deps"  : installs pinned Qt via aqtinstall and fetches the pinned
                  official obs-studio Windows release into CacheDir.
                  The OBS fetch is non-fatal: on failure the app is still
                  packaged and runs with an engine-unavailable state.
  Stage "build" : configures, builds, tests, self-tests and packages the app
                  into a portable ZIP (and an installer when Inno Setup is
                  available) under OutDir.

  All versions come from scripts/ci/deps.lock.json. Nothing is unpinned.
  Logs are written to build/logs/. Any failure exits non-zero.
#>
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('deps', 'build')]
    [string]$Stage,

    [string]$CacheDir = '',
    [string]$OutDir = 'dist'
)

$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------------------
# Paths
# ---------------------------------------------------------------------------
$ScriptDir   = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = (Resolve-Path (Join-Path $ScriptDir '..\..')).Path

function Resolve-ProjectPath {
    param([string]$Path, [string]$DefaultRelative)
    if ([string]::IsNullOrWhiteSpace($Path)) { $Path = $DefaultRelative }
    if ([System.IO.Path]::IsPathRooted($Path)) { return $Path }
    return (Join-Path $ProjectRoot $Path)
}

$CacheDirAbs = Resolve-ProjectPath -Path $CacheDir -DefaultRelative '.cache\deps'
$OutDirAbs   = Resolve-ProjectPath -Path $OutDir   -DefaultRelative 'dist'
$BuildDir    = Join-Path $ProjectRoot 'build'
$LogDir      = Join-Path $BuildDir 'logs'

New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
New-Item -ItemType Directory -Force -Path $CacheDirAbs | Out-Null

$LogFile = Join-Path $LogDir ("build-" + $Stage + ".log")
$script:TranscriptStarted = $false
try {
    Start-Transcript -Path $LogFile -Force | Out-Null
    $script:TranscriptStarted = $true
} catch {
    Write-Warning "Could not start transcript log at $LogFile : $_"
}

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
function Write-Banner {
    param([string]$Message)
    Write-Host ''
    Write-Host '================================================================'
    Write-Host "== $Message"
    Write-Host '================================================================'
}

function Write-ErrorAnnotation {
    param([Parameter(Mandatory = $true)][string]$Message)
    # GitHub Actions annotation: visible on the run summary without sign-in
    # to the step log. Escape per workflow-command rules.
    $escaped = $Message.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
    Write-Host "::error::$escaped"
}

function Invoke-Native {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$Arguments = @(),
        [string]$What = 'Command'
    )
    Write-Host ("> " + $FilePath + " " + ($Arguments -join ' '))
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        Write-ErrorAnnotation "$What failed with exit code $LASTEXITCODE : $FilePath $($Arguments -join ' ')"
        throw "$What failed with exit code $LASTEXITCODE : $FilePath $($Arguments -join ' ')"
    }
}

function Find-ObsDll {
    param([string]$Root)
    if (-not (Test-Path $Root)) { return $null }
    $found = Get-ChildItem -Path $Root -Recurse -Filter 'obs.dll' -File -ErrorAction SilentlyContinue |
        Select-Object -First 1
    return $found
}

# ---------------------------------------------------------------------------
# Pinned dependency versions
# ---------------------------------------------------------------------------
$LockPath = Join-Path $ScriptDir 'deps.lock.json'
if (-not (Test-Path $LockPath)) {
    throw "deps.lock.json not found at $LockPath"
}
$Lock = Get-Content -Raw -Path $LockPath | ConvertFrom-Json

$QtVersion      = [string]$Lock.qt.version
$QtArch         = [string]$Lock.qt.arch
$AqtVersion     = [string]$Lock.qt.aqtinstallVersion
$ObsTag         = [string]$Lock.obsStudio.tag
$ObsRepo        = [string]$Lock.obsStudio.repo
$PythonVersion  = [string]$Lock.python
$CMakeMin       = [string]$Lock.cmakeMin

foreach ($pair in @(
    @('qt.version', $QtVersion), @('qt.arch', $QtArch),
    @('qt.aqtinstallVersion', $AqtVersion), @('obsStudio.tag', $ObsTag),
    @('obsStudio.repo', $ObsRepo), @('python', $PythonVersion),
    @('cmakeMin', $CMakeMin))) {
    if ([string]::IsNullOrWhiteSpace($pair[1])) {
        throw "deps.lock.json is missing required value: $($pair[0])"
    }
}

# aqt installs win64_msvc2022_64 into <QtRoot>/<version>/msvc2022_64
$QtRoot    = Join-Path $CacheDirAbs 'Qt'
$QtDirName = $QtArch -replace '^win64_', ''
$QtPath    = Join-Path (Join-Path $QtRoot $QtVersion) $QtDirName
$ObsDir    = Join-Path $CacheDirAbs 'obs'
$MarkerPath = Join-Path $CacheDirAbs 'deps.marker.json'

$VersionFile = Join-Path $ProjectRoot 'VERSION'
$AppVersion = '0.0.0'
if (Test-Path $VersionFile) {
    $AppVersion = (Get-Content -Raw -Path $VersionFile).Trim()
}

# ---------------------------------------------------------------------------
# Stage: deps
# ---------------------------------------------------------------------------
function Invoke-DepsStage {
    Write-Banner "deps: Qt $QtVersion ($QtArch) via aqtinstall $AqtVersion, obs-studio $ObsTag"
    Write-Host "CacheDir : $CacheDirAbs"
    Write-Host "QtPath   : $QtPath"
    Write-Host "ObsDir   : $ObsDir"

    $qtReady  = Test-Path (Join-Path $QtPath 'bin\qmake.exe')
    $obsDll   = Find-ObsDll -Root $ObsDir
    $obsReady = $null -ne $obsDll

    $markerMatches = $false
    if (Test-Path $MarkerPath) {
        try {
            $marker = Get-Content -Raw -Path $MarkerPath | ConvertFrom-Json
            $markerMatches = (
                ([string]$marker.qtVersion -eq $QtVersion) -and
                ([string]$marker.qtArch -eq $QtArch) -and
                ([string]$marker.aqtinstallVersion -eq $AqtVersion) -and
                ([string]$marker.obsTag -eq $ObsTag) -and
                ([string]$marker.obsRepo -eq $ObsRepo))
        } catch {
            Write-Warning "Unreadable deps marker, will refresh dependencies: $_"
            $markerMatches = $false
        }
    }

    if ($markerMatches -and $qtReady -and $obsReady) {
        Write-Host 'Dependencies already present and match deps.lock.json; skipping download.'
        return
    }

    # --- Qt via aqtinstall (fatal on failure) ---
    if ($qtReady -and $markerMatches) {
        Write-Host 'Qt already installed and matches the lock file; skipping Qt install.'
    } else {
        Write-Banner "Installing Qt $QtVersion $QtArch with aqtinstall $AqtVersion"

        $pythonCmd = $null
        $pythonPrefix = @()
        $python = Get-Command 'python' -ErrorAction SilentlyContinue
        if ($null -ne $python) {
            $pythonCmd = $python.Source
        } else {
            $py = Get-Command 'py' -ErrorAction SilentlyContinue
            if ($null -ne $py) {
                $pythonCmd = $py.Source
                $pythonPrefix = @("-$PythonVersion")
            }
        }
        if ($null -eq $pythonCmd) {
            throw "Python $PythonVersion was not found on PATH. Install Python $PythonVersion (CI uses actions/setup-python) and retry."
        }
        Write-Host "Python: $pythonCmd $($pythonPrefix -join ' ')"

        Invoke-Native -FilePath $pythonCmd `
            -Arguments ($pythonPrefix + @('-m', 'pip', 'install', "aqtinstall==$AqtVersion")) `
            -What 'pip install aqtinstall'

        New-Item -ItemType Directory -Force -Path $QtRoot | Out-Null
        Invoke-Native -FilePath $pythonCmd `
            -Arguments ($pythonPrefix + @('-m', 'aqt', 'install-qt', 'windows', 'desktop', $QtVersion, $QtArch, '-O', $QtRoot)) `
            -What 'aqt install-qt'

        if (-not (Test-Path (Join-Path $QtPath 'bin\qmake.exe'))) {
            throw "Qt install finished but qmake.exe was not found under $QtPath"
        }
        Write-Host "Qt installed at $QtPath"
    }

    # --- obs-studio official release (NON-FATAL on failure) ---
    $obsDll = Find-ObsDll -Root $ObsDir
    if ($null -ne $obsDll -and $markerMatches) {
        Write-Host "obs-studio already present: $($obsDll.FullName)"
    } else {
        Write-Banner "Fetching obs-studio $ObsTag official Windows x64 release (non-fatal)"
        try {
            $apiUrl = "https://api.github.com/repos/$ObsRepo/releases/tags/$ObsTag"
            $headers = @{
                'User-Agent' = 'DZLiveStudio-CI'
                'Accept'     = 'application/vnd.github+json'
            }
            if (-not [string]::IsNullOrWhiteSpace($env:GITHUB_TOKEN)) {
                $headers['Authorization'] = "Bearer $env:GITHUB_TOKEN"
            }
            Write-Host "GET $apiUrl"
            $release = Invoke-RestMethod -Uri $apiUrl -Headers $headers -Method Get

            $candidates = @($release.assets | Where-Object {
                ($_.name -match '\.zip$') -and
                ($_.name -match '(?i)windows|win64') -and
                ($_.name -notmatch '(?i)pdb|arm64|source|symbols')
            })
            if ($candidates.Count -eq 0) {
                throw "No Windows x64 zip asset found in obs-studio release $ObsTag"
            }
            $x64 = @($candidates | Where-Object { $_.name -match '(?i)x64|64bit|win64' })
            $asset = if ($x64.Count -gt 0) { $x64[0] } else { $candidates[0] }
            Write-Host "Selected OBS asset: $($asset.name)"

            $obsZip = Join-Path $CacheDirAbs 'obs-studio.zip'
            Invoke-WebRequest -Uri $asset.browser_download_url -Headers $headers -OutFile $obsZip
            if (Test-Path $ObsDir) {
                Remove-Item -Path $ObsDir -Recurse -Force
            }
            New-Item -ItemType Directory -Force -Path $ObsDir | Out-Null
            Expand-Archive -Path $obsZip -DestinationPath $ObsDir -Force
            Remove-Item -Path $obsZip -Force -ErrorAction SilentlyContinue

            $obsDll = Find-ObsDll -Root $ObsDir
            if ($null -eq $obsDll) {
                throw "obs.dll was not found after extracting $($asset.name)"
            }
            Write-Host "obs-studio extracted; obs.dll at $($obsDll.FullName)"
        } catch {
            Write-Warning "Could not fetch obs-studio $ObsTag : $_"
            Write-Warning 'Continuing without libobs binaries. The packaged app will run with an engine-unavailable state until obs.dll is present next to the executable.'
        }
    }

    $obsDll = Find-ObsDll -Root $ObsDir
    $markerData = [ordered]@{
        qtVersion         = $QtVersion
        qtArch            = $QtArch
        aqtinstallVersion = $AqtVersion
        obsTag            = $ObsTag
        obsRepo           = $ObsRepo
        python            = $PythonVersion
        cmakeMin          = $CMakeMin
        obsPresent        = ($null -ne $obsDll)
        writtenUtc        = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
    }
    $markerData | ConvertTo-Json | Set-Content -Path $MarkerPath -Encoding ASCII
    Write-Host "Wrote deps marker: $MarkerPath (obsPresent=$($markerData.obsPresent))"
}

# ---------------------------------------------------------------------------
# Stage: build
# ---------------------------------------------------------------------------
function Get-VsGenerator {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        try {
            $vsVersions = @(& $vswhere -products '*' `
                -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
                -property installationVersion)
            $vsVersion = $vsVersions |
                Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
                Sort-Object { [version]($_.Trim()) } |
                Select-Object -Last 1
            if ($LASTEXITCODE -eq 0 -and -not [string]::IsNullOrWhiteSpace($vsVersion)) {
                $major = [int](($vsVersion.Trim() -split '\.')[0])
                Write-Host "vswhere reports Visual Studio installationVersion $vsVersion"
                if ($major -ge 18) { return 'Visual Studio 18 2026' }
                if ($major -eq 17) { return 'Visual Studio 17 2022' }
                Write-Warning "Unexpected Visual Studio major version $major; falling back to Visual Studio 17 2022 generator."
            } else {
                Write-Warning 'vswhere did not report a usable Visual Studio installation; falling back to Visual Studio 17 2022 generator.'
            }
        } catch {
            Write-Warning "vswhere lookup failed, falling back to Visual Studio 17 2022 generator: $_"
        }
    } else {
        Write-Warning "vswhere.exe not found at $vswhere; falling back to Visual Studio 17 2022 generator."
    }
    return 'Visual Studio 17 2022'
}

function Invoke-BuildStage {
    Write-Banner "build: DZ LIVE STUDIO $AppVersion (Qt $QtVersion, obs-studio $ObsTag)"
    Write-Host "ProjectRoot : $ProjectRoot"
    Write-Host "CacheDir    : $CacheDirAbs"
    Write-Host "OutDir      : $OutDirAbs"
    Write-Host "QtPath      : $QtPath"

    if (-not (Test-Path (Join-Path $QtPath 'bin\qmake.exe'))) {
        throw "Qt $QtVersion was not found at $QtPath. Run the deps stage first: scripts/ci/build.ps1 -Stage deps"
    }
    $cmake = Get-Command 'cmake' -ErrorAction SilentlyContinue
    if ($null -eq $cmake) {
        throw "cmake was not found on PATH. Install CMake >= $CMakeMin and retry."
    }
    $ctest = Get-Command 'ctest' -ErrorAction SilentlyContinue
    if ($null -eq $ctest) {
        throw 'ctest was not found on PATH. Install CMake >= ' + $CMakeMin + ' and retry.'
    }

    $generator = Get-VsGenerator
    Write-Host "CMake generator: $generator"

    Write-Banner 'CMake configure'
    Invoke-Native -FilePath $cmake.Source -What 'cmake configure' -Arguments @(
        '-S', $ProjectRoot,
        '-B', $BuildDir,
        '-G', $generator,
        '-A', 'x64',
        '-DCMAKE_BUILD_TYPE=Release',
        '-DDZ_WITH_QT=ON',
        '-DDZ_WITH_LIBOBS=ON',
        "-DCMAKE_PREFIX_PATH=$QtPath"
    )

    Write-Banner 'CMake build (Release, parallel)'
    Invoke-Native -FilePath $cmake.Source -What 'cmake build' -Arguments @(
        '--build', $BuildDir, '--config', 'Release', '--parallel'
    )

    # Qt DLLs are not beside the freshly built exe yet (windeployqt runs
    # during packaging), so put Qt bin on PATH for ctest and self-test;
    # otherwise the exe dies with 0xC0000135 (DLL not found).
    $env:PATH = (Join-Path $QtPath 'bin') + ';' + $env:PATH

    Write-Banner 'ctest (Release)'
    Invoke-Native -FilePath $ctest.Source -What 'ctest' -Arguments @(
        '--test-dir', $BuildDir, '-C', 'Release', '--output-on-failure'
    )
    $testSummary = 'ctest: passed (Release, --output-on-failure)'

    Write-Banner 'Application self-test'
    $exeCandidates = @(Get-ChildItem -Path $BuildDir -Recurse -Filter 'DZLiveStudio.exe' -File -ErrorAction SilentlyContinue)
    if ($exeCandidates.Count -eq 0) {
        throw "DZLiveStudio.exe was not found under $BuildDir after the build."
    }
    $releaseExe = @($exeCandidates | Where-Object { $_.FullName -match '\\Release\\' })
    $exe = if ($releaseExe.Count -gt 0) { $releaseExe[0] } else { $exeCandidates[0] }
    Write-Host "Executable: $($exe.FullName)"
    # Start-Process -Wait so the exit code is reliable even though the app
    # is a GUI-subsystem executable (PowerShell would not wait for it).
    $selfTest = Start-Process -FilePath $exe.FullName -ArgumentList '--self-test' `
        -Wait -PassThru -NoNewWindow
    if ($selfTest.ExitCode -ne 0) {
        throw "DZLiveStudio.exe --self-test failed with exit code $($selfTest.ExitCode)"
    }
    $testSummary = $testSummary + '; self-test: exit 0'
    Write-Host 'Self-test passed (exit 0).'

    # --- Packaging ---
    Write-Banner 'Packaging portable build'
    $StageDir = Join-Path $ProjectRoot 'dist-stage'
    if (Test-Path $StageDir) {
        Remove-Item -Path $StageDir -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $StageDir | Out-Null
    New-Item -ItemType Directory -Force -Path $OutDirAbs | Out-Null

    Copy-Item -Path $exe.FullName -Destination (Join-Path $StageDir 'DZLiveStudio.exe') -Force

    $windeployqt = Join-Path $QtPath 'bin\windeployqt.exe'
    if (Test-Path $windeployqt) {
        $deployArgs = @('--release')
        $qmlDir = Join-Path $ProjectRoot 'ui\qml'
        if (Test-Path $qmlDir) {
            $deployArgs += @('--qmldir', $qmlDir)
        } else {
            Write-Warning "QML directory not found at $qmlDir; running windeployqt without --qmldir."
        }
        $deployArgs += (Join-Path $StageDir 'DZLiveStudio.exe')
        Invoke-Native -FilePath $windeployqt -Arguments $deployArgs -What 'windeployqt'
    } else {
        Write-Warning "windeployqt.exe not found at $windeployqt; Qt runtime DLLs were NOT copied."
    }

    $obsDll = Find-ObsDll -Root $ObsDir
    if ($null -ne $obsDll) {
        $obsBinDir = $obsDll.DirectoryName
        Write-Host "Copying OBS runtime from $obsBinDir"
        # Exclude OBS's bundled Qt DLLs: they are an older Qt and would
        # overwrite the app's Qt 6.10.3 DLLs from windeployqt, causing
        # 'Entry Point Not Found' (QtPrivate_6_10_3) at launch.
        Get-ChildItem -Path $obsBinDir -Force | Where-Object { $_.Name -notlike 'Qt6*.dll' } | ForEach-Object {
            Copy-Item -Path $_.FullName -Destination $StageDir -Recurse -Force
        }

        $dataCandidates = @(
            (Join-Path $obsBinDir '..\data'),
            (Join-Path $obsBinDir '..\..\data')
        )
        $dataCopied = $false
        foreach ($dataDir in $dataCandidates) {
            if (Test-Path $dataDir) {
                Copy-Item -Path $dataDir -Destination (Join-Path $StageDir 'data') -Recurse -Force
                Write-Host "Copied OBS data from $dataDir"
                $dataCopied = $true
                break
            }
        }
        if (-not $dataCopied) {
            Write-Warning 'OBS data directory was not found next to obs.dll; packaged without it.'
        }

        $pluginCandidates = @(
            (Join-Path $obsBinDir '..\obs-plugins'),
            (Join-Path $obsBinDir '..\..\obs-plugins')
        )
        foreach ($pluginDir in $pluginCandidates) {
            if (Test-Path $pluginDir) {
                Copy-Item -Path $pluginDir -Destination (Join-Path $StageDir 'obs-plugins') -Recurse -Force
                Write-Host "Copied OBS plugins from $pluginDir"
                break
            }
        }
    } else {
        Write-Warning "obs.dll not found under $ObsDir. Packaging without libobs binaries; the app will show an engine-unavailable state until obs.dll is placed next to DZLiveStudio.exe."
    }

    foreach ($doc in @('LICENSE', 'README.md')) {
        $docPath = Join-Path $ProjectRoot $doc
        if (Test-Path $docPath) {
            Copy-Item -Path $docPath -Destination (Join-Path $StageDir $doc) -Force
        } else {
            Write-Warning "$doc not found at $docPath; not included in the package."
        }
    }

    $commit = $env:GITHUB_SHA
    if ([string]::IsNullOrWhiteSpace($commit)) { $commit = 'unknown (not a CI build)' }
    $buildInfo = @(
        'DZ LIVE STUDIO - BUILD_INFO'
        "Version: $AppVersion"
        "Built (UTC): $((Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ'))"
        "Commit: $commit"
        "Qt: $QtVersion ($QtArch) via aqtinstall $AqtVersion"
        "obs-studio: $ObsTag ($ObsRepo)"
        "Python: $PythonVersion"
        "CMake minimum: $CMakeMin"
        "Generator: $generator (x64, Release)"
        "Tests: $testSummary"
        "libobs binaries included: $($null -ne $obsDll)"
    ) -join "`r`n"
    Set-Content -Path (Join-Path $StageDir 'BUILD_INFO.txt') -Value $buildInfo -Encoding ASCII
    Set-Content -Path (Join-Path $OutDirAbs 'BUILD_INFO.txt') -Value $buildInfo -Encoding ASCII

    Write-Banner 'Packaged self-test (staged exe with packaged DLLs)'
    $stagedExe = Join-Path $StageDir 'DZLiveStudio.exe'
    $packTest = Start-Process -FilePath $stagedExe -ArgumentList '--self-test' `
        -Wait -PassThru -NoNewWindow -WorkingDirectory $StageDir
    if ($packTest.ExitCode -ne 0) {
        throw "Packaged DZLiveStudio.exe --self-test failed with exit code $($packTest.ExitCode)"
    }
    Write-Host 'Packaged self-test passed (exit 0).'

    $zipName = "DZ-LIVE-STUDIO-$AppVersion-win64-portable.zip"
    $zipPath = Join-Path $OutDirAbs $zipName
    if (Test-Path $zipPath) {
        Remove-Item -Path $zipPath -Force
    }
    Compress-Archive -Path (Join-Path $StageDir '*') -DestinationPath $zipPath -Force
    Write-Host "Portable ZIP: $zipPath"

    # --- Installer (optional) ---
    Write-Banner 'Installer (optional)'
    $issPath = Join-Path $ProjectRoot 'packaging\installer\dz-live-studio.iss'
    $iscc = $null
    $isccCmd = Get-Command 'ISCC.exe' -ErrorAction SilentlyContinue
    if ($null -ne $isccCmd) {
        $iscc = $isccCmd.Source
    } else {
        foreach ($candidate in @(
            (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
            (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'))) {
            if (Test-Path $candidate) { $iscc = $candidate; break }
        }
    }
    $makensis = Get-Command 'makensis.exe' -ErrorAction SilentlyContinue

    if (($null -ne $iscc) -and (Test-Path $issPath)) {
        Invoke-Native -FilePath $iscc -What 'Inno Setup (ISCC)' -Arguments @(
            "/DStageDir=$StageDir",
            "/DOutDir=$OutDirAbs",
            "/DAppVersion=$AppVersion",
            $issPath
        )
        Write-Host 'Installer built with Inno Setup.'
    } elseif ($null -ne $makensis) {
        Write-Warning 'NSIS (makensis) was found but this project ships an Inno Setup script (packaging/installer/dz-live-studio.iss), not an NSIS script. Skipping installer; the portable ZIP is the deliverable.'
    } else {
        Write-Warning 'Inno Setup (ISCC) was not found; skipping installer. The portable ZIP is the deliverable.'
    }

    Write-Banner "build stage finished. Output in $OutDirAbs"
}

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
$exitCode = 0
try {
    Write-Banner "DZ LIVE STUDIO CI - stage '$Stage'"
    Write-Host "Log file: $LogFile"
    if ($Stage -eq 'deps') {
        Invoke-DepsStage
    } else {
        Invoke-BuildStage
    }
    Write-Host "Stage '$Stage' completed successfully."
} catch {
    $exitCode = 1
    $failureMessage = $_.Exception.Message
    Write-Host ''
    Write-Host "ERROR: stage '$Stage' failed." -ForegroundColor Red
    Write-Host $failureMessage -ForegroundColor Red
    Write-Host "See log: $LogFile" -ForegroundColor Red
    # Surface the failure publicly as GitHub annotations: the exception and
    # the last log lines (compiler/test errors), readable without opening
    # the step log. Stop the transcript first so the log file is complete.
    if ($script:TranscriptStarted) {
        try { Stop-Transcript | Out-Null } catch { }
        $script:TranscriptStarted = $false
    }
    Write-ErrorAnnotation "stage '$Stage' failed: $failureMessage"
    try {
        if (Test-Path $LogFile) {
            $tail = @(Get-Content -Path $LogFile -Tail 40 -ErrorAction Stop)
            foreach ($line in $tail) {
                $text = [string]$line
                if ($text.Length -gt 500) { $text = $text.Substring(0, 500) }
                if (-not [string]::IsNullOrWhiteSpace($text)) {
                    Write-ErrorAnnotation $text
                }
            }
        }
    } catch {
        Write-ErrorAnnotation "could not read log tail from ${LogFile}: $_"
    }
} finally {
    if ($script:TranscriptStarted) {
        try { Stop-Transcript | Out-Null } catch { }
    }
}
exit $exitCode
