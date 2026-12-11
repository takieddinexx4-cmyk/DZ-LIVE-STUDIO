# Test Plan

## Principles

- Automated tests gate every CI build; a red test means no package.
- Simulated/TEST data is labeled and never counted as live verification.
- Windows and TikTok behavior are claimed only after a real run is recorded
  in PROJECT_STATE.md.

## Automated (CI, every build)

| Layer | What | Command |
|---|---|---|
| Core unit tests | Scenes/sources model, output path states, event bus, settings/store, preflight logic | `ctest --test-dir build -C Release --output-on-failure` |
| Self-test | Packaged executable starts, initializes, exits 0 | `DZLiveStudio.exe --self-test` |
| Dependency pins | `deps.lock.json` is valid JSON with exact versions | deps stage of `scripts/ci/build.ps1` |
| Packaging | Portable ZIP produced; `BUILD_INFO.txt` written | build stage artifacts |

## Linux core-only verification

`cmake -DDZ_WITH_QT=OFF -DDZ_WITH_LIBOBS=OFF`, build, `ctest`. Verifies
platform-independent logic only — not the GUI, not libobs, not TikTok.

## Manual Windows matrix (before public release)

- Clean Windows 10 x64 VM and clean Windows 11 x64 VM, no Qt/OBS installed:
  portable ZIP runs; installer installs per-user without admin, Start menu
  shortcut works, uninstall removes the app.
- Engine present vs. `obs.dll` removed: normal studio vs.
  engine-unavailable state, no crash either way.
- Camera/microphone/screen sources; audio meters; recording playback.
- Arabic RTL, English, French layouts at 100% and 150% scaling.
- Preflight with and without virtual camera/audio devices installed.
- Manual RTMP to a local test server (not TikTok) with a throwaway key.
- QR login against the owner's deployed Auth Broker with the owner's
  account (only after PHASE0_CHECKLIST steps 2-3).

## Manual TikTok verification (owner, qualified account)

- Path B in TikTok LIVE Studio: record devices accepted, resolution, audio
  routing, and stability for a full test session.
- Path A: only after written TikTok partner approval.
- Record outcomes verbatim in PROJECT_STATE.md; update
  TIKTOK_INTEGRATION.md evidence table with the date.

## Regression rule

Every fixed bug gets a test where practical; every honest-state change
(unavailable -> available) requires the evidence update above in the same
change.
