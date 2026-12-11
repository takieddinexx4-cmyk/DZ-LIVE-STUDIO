# Building DZ LIVE STUDIO

Pinned toolchain (see `scripts/ci/deps.lock.json` — nothing is unpinned):

| Dependency | Pin |
|---|---|
| Qt | 6.10.3, `win64_msvc2022_64` (via aqtinstall 3.3.0) |
| obs-studio / libobs | tag 33.0.3, `obsproject/obs-studio` |
| Python | 3.12 (dependency installation only) |
| CMake | >= 3.28 |
| Compiler | Visual Studio 2022 (MSVC, x64) |
| C++ standard | C++20 |

## Windows: the supported way (CI script)

On Windows 10/11 x64 with Visual Studio 2022 (Desktop development with C++),
CMake >= 3.28, and Python 3.12 on PATH, from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\build.ps1 -Stage deps
powershell -ExecutionPolicy Bypass -File scripts\ci\build.ps1 -Stage build
```

- `deps` installs Qt into `.cache\deps\Qt` and downloads the official
  obs-studio 33.0.3 Windows x64 release into `.cache\deps\obs`
  (non-fatal: without it the app packages with an engine-unavailable state).
  Use `-CacheDir <path>` to relocate the cache.
- `build` configures (`-DDZ_WITH_QT=ON -DDZ_WITH_LIBOBS=ON`), builds Release,
  runs `ctest`, runs `DZLiveStudio.exe --self-test`, and packages
  `dist\DZ-LIVE-STUDIO-<VERSION>-win64-portable.zip` (use `-OutDir <path>`
  to relocate). Logs land in `build\logs\`.

## Windows: manual CMake

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_BUILD_TYPE=Release -DDZ_WITH_QT=ON -DDZ_WITH_LIBOBS=ON `
  -DCMAKE_PREFIX_PATH=<path-to-Qt>\6.10.3\msvc2022_64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

libobs is loaded dynamically at runtime: place `obs.dll` (plus its plugins
and `data\`) next to `DZLiveStudio.exe`, as the packaging stage does. Without
it the app starts in an engine-unavailable state.

## GitHub Actions (no local Windows needed)

Upload `DZ-LIVE-STUDIO.zip` as-is plus the workflow file; Actions
(`windows-2022`) extracts the ZIP and runs the two stages above. Exact steps:
[docs/CI_GITHUB.md](docs/CI_GITHUB.md).

## Linux: core-only verification

The platform-independent core builds and tests on Linux without Qt/libobs.
This verifies core logic only — it is not a Windows or TikTok verification.

```bash
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release -DDZ_WITH_QT=OFF -DDZ_WITH_LIBOBS=OFF
cmake --build build-linux --parallel
ctest --test-dir build-linux --output-on-failure
```

## Troubleshooting

- **Qt not found** — run the `deps` stage first, or check `-CacheDir` matches
  between the two stages.
- **OBS download failed** — the build continues with a warning; the packaged
  app shows engine-unavailable until `obs.dll` is placed next to the exe.
- **Generator error** — install Visual Studio 2022 with the C++ workload;
  the script detects the installation via `vswhere.exe`.
- Read `build\logs\build-deps.log` / `build\logs\build-build.log` first;
  every failure exits non-zero with a clear message.
