# Project State

- **Version:** 1.0.3 (2026-12-11)
- **Platform:** Windows 10/11 x64, C++20, Qt 6.10.3, libobs (obs-studio
  33.0.3, dynamically loaded), CMake, GPL-2.0-or-later.
- **Delivery:** one `DZ-LIVE-STUDIO.zip` uploaded to GitHub as-is plus a
  workflow file; GitHub Actions (`windows-2022`) extracts, builds, tests,
  and packages a portable ZIP (optional Inno Setup installer).

## CI status

- Run #1 failed in deps (Qt 6.12.1/aqtinstall metadata) -> fixed in 1.0.2
  (Qt 6.10.3). Run #2: deps passed, build step failed after ~62 s ->
  app compile error fixed in 1.0.3; build.ps1 now publishes failure log
  tails as GitHub annotations. Windows build success is NOT verified yet.

## Done in 1.0.0

- Core engine abstraction with libobs dynamic loading and an honest
  engine-unavailable state when `obs.dll` is absent.
- Qt/QML application shell (Arabic RTL / English / French): scenes, sources,
  preview, audio, recording, output settings, preflight checks.
- Output path model (A/B/C/D) with honest availability states; manual RTMP
  with user-supplied server/key.
- Auth Broker service source (`services/auth_broker`) for TikTok Login Kit
  QR; not hosted, `client_secret` only in the broker environment.
- Event provider architecture; community provider disabled by default;
  TEST events labeled; no fake live data.
- CI scripts with fully pinned dependencies, portable packaging, optional
  per-user installer, and the documentation/ADR set.

## Unavailable, and why

| Item | Reason |
|---|---|
| Path A native TikTok partner output | Awaiting TikTok partner approval; not in public developer docs |
| QR login out of the box | Needs a TikTok for Developers app + self-hosted Auth Broker |
| Virtual camera driver/filter | Not bundled in 1.0.0; preflight detection/status only (ADR-0003) |
| Guaranteed acceptance in TikTok LIVE Studio | Third-party documented path; cannot be guaranteed |
| Official comments/gifts/moderation feed | Not proven available via official APIs (see docs/TIKTOK_INTEGRATION.md) |
| Code-signed binaries | No signing certificate provided yet |

## Tests

Unit/integration tests exist in `tests/` and CI runs them on Windows
(`ctest -C Release`) plus `DZLiveStudio.exe --self-test` on every build.
Verified on Linux (2026-12-11, cmake 3.28 + g++ 13, `-DDZ_WITH_QT=OFF
-DDZ_WITH_LIBOBS=OFF`): core builds clean, `ctest` 2/2 passed
(`dz_core_tests`: 821 checks, 0 failures; `dz_selftest`: SELFTEST OK),
and `services/auth_broker` unit tests pass 11/11. The Windows/Qt compile,
libobs runtime, virtual camera inside TikTok LIVE Studio, and any real
TikTok live are NOT verified yet; the first real Windows build is GitHub
Actions. No Windows or TikTok live behavior is claimed verified until a
real run on a qualified account is recorded in this file.

## Known issues

- First-run SmartScreen warning is expected until binaries are code-signed.
- If the obs-studio release download fails in CI, the package ships without
  libobs binaries and the app shows engine-unavailable (by design, warned
  in the build log and `BUILD_INFO.txt`).
- Path B depends on external virtual camera/audio software and on TikTok
  LIVE Studio accepting it; both are outside this project's control.

## Next step

Work through `docs/PHASE0_CHECKLIST.md`: create the GitHub repository and
upload, register the TikTok for Developers app, deploy the Auth Broker,
request TikTok partnership for Path A, and test Path B with a qualified
account.
