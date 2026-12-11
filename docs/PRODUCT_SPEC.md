# Product Specification

## Product

DZ LIVE STUDIO 1.0.0 — native Windows 10/11 x64 streaming studio for
TikTok LIVE creators. C++20, Qt 6.10.3 QML (Arabic RTL / English / French),
libobs (obs-studio 33.0.3) dynamically loaded, SQLite, CMake,
GPL-2.0-or-later.

## Users

Solo creators who prepare scenes (camera, screen, media, text, alerts) in
one app and need an honest answer to "how does this reach TikTok LIVE with
my account?".

## Functional requirements

1. **Scenes and sources:** create/rename/delete scenes; add camera, screen,
   window, image, media, and text sources; reorder and toggle visibility.
2. **Preview:** live program preview from libobs; clear engine-unavailable
   state when `obs.dll` is missing.
3. **Audio:** input/output device selection, per-source volume/mute, level
   meters.
4. **Recording:** local recording with format/quality settings.
5. **Output paths (honest states):**
   - A — native TikTok partner output: unavailable, awaiting approval.
   - B — virtual camera/audio to TikTok LIVE Studio: preflight detection
     and status; not guaranteed; driver not bundled in 1.0.0.
   - C — manual RTMP with user-supplied server/key.
   - D — record only.
6. **Preflight:** checks engine presence, devices, virtual camera/audio
   presence, broker reachability, and output configuration before going
   live; each check reports pass/warn/fail with a reason.
7. **Account:** optional TikTok Login Kit QR via self-hosted Auth Broker;
   fully usable without an account for scene prep and recording.
8. **Events:** provider architecture; TEST events labeled; community
   provider disabled by default; no fake data.
9. **Settings:** language (ar/en/fr), theme, output, recording, broker URL;
   persisted locally (SQLite/settings store).
10. **Self-test:** `DZLiveStudio.exe --self-test` exits 0 on a healthy
    install; used by CI.

## Non-functional requirements

- Starts and remains usable without `obs.dll`, without network, and without
  a TikTok account.
- No secrets in the app, ZIP, logs, or repository.
- Pinned dependencies only; reproducible CI build on `windows-2022`.
- Per-user install or portable ZIP; no admin required.
- Arabic RTL layout correctness is a release criterion, not a nicety.

## Out of scope for 1.0.0

- Bundled virtual camera driver/filter (ADR-0003).
- Official comments/gifts/moderation integration (no proven official API).
- Hosted Auth Broker (owner self-hosts).
- macOS/Linux GUI builds (Linux is core-only verification).
- Auto-update.
