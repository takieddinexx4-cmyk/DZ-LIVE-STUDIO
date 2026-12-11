# Changelog

All notable changes to DZ LIVE STUDIO are documented here.
The format follows Keep a Changelog; versions follow Semantic Versioning.

## [1.0.5] - 2026-12-11

### Fixed

- First on-device launch failed with "Entry Point Not Found"
  (QtPrivate_6_10_3 in Qt6Qml.dll): packaging copied the OBS runtime
  after windeployqt, overwriting the app's Qt 6.10.3 DLLs with OBS's
  older bundled Qt. OBS copy now excludes Qt6*.dll, and CI runs the
  staged packaged exe --self-test before zipping to catch this class.

## [1.0.4] - 2026-12-11

### Fixed

- CI run #3 compiled and linked, then `DZLiveStudio.exe --self-test`
  died with 0xC0000135 (DLL not found): Qt DLLs are not beside the exe
  until windeployqt runs at packaging. build.ps1 now puts Qt `bin` on
  PATH before ctest and the self-test.

## [1.0.3] - 2026-12-11

### Fixed

- CI run #2 failed in "Build, test and package" (~62 s): compile error in
  `app/app_controller.cpp` (`addSource` assigned a `QString` to
  `std::string source.name`); the app sources had never been compiled
  before. Fixed, and all app/core/test sources now compile and link
  locally against Qt 6.10.3 (Linux gcc_64) as a pre-CI check.
- Explicit `<string>`/`<QByteArray>` includes in
  `app/credential_store.cpp` (Windows branch relied on transitive
  includes).
- `scripts/ci/build.ps1` now emits the failure message and the last 40
  log lines as GitHub `::error::` annotations, so future CI failures are
  diagnosable from the run summary without step-log access.

## [1.0.2] - 2026-12-11

### Fixed

- CI dependency stage failed with Qt 6.12.1: aqtinstall 3.3.0 cannot read
  the Qt >= 6.11 repository metadata (Updates.xml checksum failure,
  verified locally with `aqt list-qt`). Pinned Qt to 6.10.3
  (`win64_msvc2022_64` verified available) in deps.lock.json and docs.

## [1.0.1] - 2026-12-11

### Changed

- GitHub workflow also builds directly from repository source when
  `CMakeLists.txt` and `scripts/ci/build.ps1` are at the repository root
  (direct publish), while keeping the original ZIP-upload mode.

## [1.0.0] - 2026-12-11

First complete delivery: one ZIP uploaded to GitHub as-is, built and packaged
by GitHub Actions on `windows-2022`.

### Added

- Native Windows 10/11 x64 application (C++20, Qt 6.12.1 QML, CMake),
  Arabic RTL / English / French UI.
- libobs (obs-studio 33.0.3) loaded dynamically at runtime; the app starts
  with an honest engine-unavailable state when `obs.dll` is absent.
- Scene/source management, preview, audio mixer, recording and output
  settings built on the core engine abstraction.
- Output paths with honest availability states:
  - Path A (native TikTok partner output): unavailable, awaiting TikTok
    partner approval — shown as unavailable, never faked.
  - Path B (virtual camera/audio into TikTok LIVE Studio): preflight
    detection and status; virtual camera driver/filter not bundled in
    1.0.0, and acceptance by TikTok LIVE Studio is not guaranteed.
  - Manual RTMP output where the user supplies their own server/key from an
    authorized source.
- TikTok Login Kit QR flow design via a self-hosted Auth Broker
  (`services/auth_broker`); the broker is not hosted for you and the
  `client_secret` never ships in the app or ZIP.
- Event provider architecture; the community event provider is disabled by
  default. TEST events are always labeled as TEST. No fake live data.
- CI: `scripts/ci/build.ps1` (deps/build stages), pinned
  `scripts/ci/deps.lock.json`, portable ZIP packaging, optional Inno Setup
  per-user installer.
- Documentation set under `docs/` including ADRs, security rules, TikTok
  integration evidence table, and the Phase 0 human checklist.

### Security

- No TikTok password is ever requested. No cookies or session tokens are
  collected, stored, or used. No reverse engineering of TikTok clients and
  no impersonation of TikTok LIVE Studio.
