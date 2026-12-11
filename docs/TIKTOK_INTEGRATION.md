# TikTok Integration — Evidence Table

Date of evidence review: **2026-12-11**, from the project blueprint
(`DZ_LIVE_STUDIO_Project_Blueprint_AR_v1.2`). No APIs are invented here:
anything not proven official is treated as unavailable.

| Capability | Evidence status (2026-12-11) | DZ LIVE STUDIO behavior |
|---|---|---|
| Login Kit QR sign-in | Official TikTok for Developers flow; requires a registered app and a server holding the `client_secret` | Supported via self-hosted Auth Broker (ADR-0004); unavailable until the owner registers an app and deploys the broker; secret never in the app/ZIP |
| Path A: native partner live output | Documented for TikTok partners; not present in public developer documentation | Shown as **unavailable — awaiting TikTok approval**; never faked |
| Path B: virtual camera/audio into TikTok LIVE Studio | Third-party documented workaround; not an official integration; acceptance not guaranteed | Preflight detection and honest status; driver/filter not bundled in 1.0.0 (ADR-0003) |
| Manual RTMP push | Generic protocol; stream server/key must come from an authorized source | Supported with user-supplied server/key only; no key scraping or guessing |
| Live comments feed | Not proven available via official public APIs for this use | Unavailable as an official feature |
| Gifts / likes / follows events | Not proven available via official public APIs for this use | Unavailable as an official feature; community provider disabled by default (ADR-0005) |
| Moderation actions | Not proven available via official public APIs for this use | Unavailable |
| Viewer statistics | Not proven available via official public APIs for this use | Unavailable; never simulated as real |

## Hard prohibitions

- Never request the user's TikTok password.
- Never collect, store, or use TikTok cookies or session tokens.
- No reverse engineering of TikTok clients or private protocols.
- No impersonation of TikTok LIVE Studio or any official TikTok client.
- No fake live data; TEST events are always labeled TEST.

## How this table changes

Only with new evidence: an official TikTok document, a written partner
approval, or a recorded real test on a qualified account. When that
happens, update this table, PROJECT_STATE.md, and the relevant ADR in the
same change.
