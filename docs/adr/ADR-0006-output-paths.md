# ADR-0006: Output Paths A/B/C/D

- Status: Accepted (2026-12-11)

## Context

There is no single guaranteed way to get a third-party studio's output
into TikTok LIVE. Availability depends on TikTok partnership status, the
account's LIVE Studio eligibility, and external devices. The UI must model
this honestly instead of offering a "Go Live" button that cannot work.

## Decision

Model four output paths, each with an explicit availability state and
reason:

| Path | Meaning | 1.0.0 state |
|---|---|---|
| A | Native TikTok partner output | Unavailable — awaiting TikTok approval |
| B | Virtual camera/audio into TikTok LIVE Studio | Preflight detection/status; not guaranteed; driver not bundled |
| C | Manual RTMP | Available with user-supplied server/key from an authorized source |
| D | Record only | Available |

Preflight checks run per path and report pass/warn/fail with reasons
before the user commits to a session.

## Consequences

- The app is useful today (prep, record, RTMP, Path B with external
  devices) without pretending Path A exists.
- When TikTok approval or a bundled virtual camera lands, only the path's
  state and implementation change; the model stays.
- No path may scrape stream keys, use cookies/sessions, or impersonate
  TikTok LIVE Studio.
