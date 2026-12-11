# Phase 0 Report — Analysis, Risks, Decisions

Date: 2026-12-11. Source: `DZ_LIVE_STUDIO_Project_Blueprint_AR_v1.2`.
ملخص: تحليل ما قبل البناء — ما هو ممكن رسميًا، ما هو غير متاح، والمخاطر.

## Goal

A native Windows 10/11 x64 streaming studio for TikTok LIVE (C++20, Qt 6
QML, libobs, FFmpeg via libobs, SQLite, CMake), delivered as one ZIP the
owner uploads to GitHub as-is, with a workflow that extracts, builds, tests,
and packages automatically.

## What the evidence supports

- **Login Kit QR** is an official TikTok for Developers flow; it requires a
  registered app and a server side to hold the `client_secret` — hence the
  self-hosted Auth Broker (ADR-0004). The desktop app must never contain
  the secret.
- **Native partner output (Path A)** is documented for TikTok partners, not
  in public developer documentation. Without partner approval it is
  unavailable and must be shown as such.
- **Virtual camera/audio into TikTok LIVE Studio (Path B)** is a
  third-party documented workaround, not an official integration. It can
  break with any LIVE Studio update and acceptance is not guaranteed.
- **Manual RTMP** works only with a server/key the user obtained through an
  authorized channel; the app must not scrape or guess stream keys.
- **Comments/gifts/moderation events** are not proven available through
  official public APIs for this use; therefore no official event feed is
  claimed, and the community provider ships disabled by default
  (ADR-0005).

Full table: [TIKTOK_INTEGRATION.md](TIKTOK_INTEGRATION.md).

## Risks

| Risk | Impact | Mitigation in 1.0.0 |
|---|---|---|
| TikTok never grants partner access | Path A stays unavailable | Honest UI state; Paths B/RTMP still useful |
| LIVE Studio stops accepting virtual devices | Path B breaks | Preflight detection + clear status; no guarantee claimed |
| libobs ABI/API changes between releases | Engine fails to load | Pinned obs-studio 33.0.3; dynamic loading; engine-unavailable state instead of crash |
| Qt/OBS download failure in CI | Package without engine | Non-fatal OBS fetch with warning; `BUILD_INFO.txt` records inclusion |
| Unsigned binaries | SmartScreen warnings | Documented; signing on the human checklist |
| Secret leakage | Account/app compromise | Secret only in broker env; never in app/ZIP/logs; `.gitignore` blocks env files |
| Fake-data temptation | Loss of trust, policy risk | TEST events labeled; no simulated data shown as real |

## Contradictions resolved

1. **"Complete app in one delivery" vs. partner-gated features.** Resolved
   by shipping everything buildable now and marking partner/approval-gated
   capability as unavailable with the reason, instead of faking it.
2. **QR login vs. no hosted backend.** Resolved with a self-hosted Auth
   Broker the owner deploys; the app works without it, QR simply stays
   unavailable until configured.
3. **libobs is GPL vs. distributing binaries.** Resolved by licensing the
   whole project GPL-2.0-or-later (ADR-0001).
4. **Virtual camera promised vs. driver complexity/signing.** Resolved
   honestly: 1.0.0 ships preflight detection and status; the driver/filter
   is not bundled (ADR-0003), and external virtual camera software can be
   used meanwhile.
5. **Events demanded vs. no proven official API.** Resolved with a provider
   architecture, community provider off by default, TEST labeling
   (ADR-0005).
6. **Single-ZIP delivery vs. normal repo layout.** Resolved by the workflow
   extracting the ZIP at the repo root before building (CI_GITHUB.md).

## Non-negotiable rules carried into the build

No TikTok password requests; no cookies/session collection or use; no
reverse engineering; no impersonation of TikTok LIVE Studio; no fake live
data; secrets never in the app, ZIP, or logs.
