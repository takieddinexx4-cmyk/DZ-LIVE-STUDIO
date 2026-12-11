# Building on Windows

Supported target: Windows 10/11 x64. The CI script is the reference build;
manual CMake is documented in BUILDING.md.

## Prerequisites

- Visual Studio 2022 with "Desktop development with C++" (MSVC x64).
  The script locates it via
  `Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe` and
  selects the `Visual Studio 17 2022` generator (VS 18 is detected as a
  fallback).
- CMake >= 3.28 and `ctest` on PATH.
- Python 3.12 on PATH (only to run aqtinstall for the pinned Qt).
- Internet access for the deps stage (Qt + obs-studio downloads).

## Commands

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\build.ps1 -Stage deps
powershell -ExecutionPolicy Bypass -File scripts\ci\build.ps1 -Stage build
```

Optional parameters: `-CacheDir <path>` (dependency cache, default
`.cache\deps`) and `-OutDir <path>` (packages, default `dist`). Use the
same `-CacheDir` for both stages.

## What each stage does

**deps** — reads `scripts/ci/deps.lock.json`; skips work when the cache
marker matches and the files exist; installs Qt 6.12.1
(`win64_msvc2022_64`) via `aqtinstall==3.3.0`; fetches the official
obs-studio 33.0.3 Windows x64 zip from the GitHub release API (PDB/arm64
assets excluded). The OBS fetch is non-fatal: failure logs a warning and
the app packages with an engine-unavailable state.

**build** — CMake configure with `-DDZ_WITH_QT=ON -DDZ_WITH_LIBOBS=ON` and
the cached Qt prefix; Release build (parallel); `ctest -C Release
--output-on-failure`; `DZLiveStudio.exe --self-test` must exit 0; staging
in `dist-stage\` with `windeployqt --qmldir ui\qml`, OBS runtime copy when
present, `LICENSE`, `README.md`, `BUILD_INFO.txt`; portable ZIP in the out
dir; Inno Setup installer only when `ISCC.exe` is found.

Logs: `build\logs\build-deps.log`, `build\logs\build-build.log`. Every
failure exits non-zero with a clear message; nothing is swallowed.

## Verifying the result

1. Unzip `dist\DZ-LIVE-STUDIO-1.0.0-win64-portable.zip` to a fresh folder.
2. Run `DZLiveStudio.exe --self-test`; expect exit code 0.
3. Run the app; with `obs.dll` present the engine loads, without it the
   engine-unavailable state shows. Both are correct behavior.
4. Check `BUILD_INFO.txt` for version, commit, dependency pins, and whether
   libobs binaries were included.

A green local build does not verify TikTok behavior; that requires the
real-account steps in PHASE0_CHECKLIST.md.
