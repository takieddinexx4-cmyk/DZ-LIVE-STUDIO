# Release Notes — DZ LIVE STUDIO 1.0.0

Date: 2026-12-11. Windows 10/11 x64. GPL-2.0-or-later.

## What this is

First complete delivery of DZ LIVE STUDIO: a native C++20 / Qt 6.12.1 /
libobs (obs-studio 33.0.3) streaming studio with Arabic RTL, English, and
French UI. Delivered as one ZIP uploaded to GitHub as-is; GitHub Actions
builds, tests, and packages it into a portable ZIP (optional per-user Inno
Setup installer).

## Included

- Scenes, sources, preview, audio mixer, recording (libobs, dynamically
  loaded; honest engine-unavailable state without `obs.dll`).
- Output paths with honest states: A unavailable (awaiting TikTok partner
  approval), B preflight detection for virtual camera/audio into TikTok
  LIVE Studio (not guaranteed; driver not bundled), C manual RTMP with
  user-supplied server/key, D record only.
- TikTok Login Kit QR via a self-hosted Auth Broker (source included, not
  hosted; secret never in the app/ZIP).
- Event provider architecture; community provider disabled by default;
  TEST events labeled; no fake live data.
- Pinned CI (`scripts/ci/`), docs and ADRs, Phase 0 human checklist.

## Not included / not claimed

- No native TikTok partner output (approval pending).
- No bundled virtual camera driver/filter.
- No official comments/gifts/moderation feed (not proven via official
  APIs as of 2026-12-11).
- No code signature yet; SmartScreen may warn on first run.
- Windows/TikTok live behavior is verified only through the owner's real
  tests recorded in PROJECT_STATE.md — see PHASE0_CHECKLIST.md.

## Security

No TikTok password is ever requested; no cookies/session data; no reverse
engineering; no impersonation of TikTok LIVE Studio.
