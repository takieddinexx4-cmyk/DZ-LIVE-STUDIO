# DZ LIVE STUDIO — Auth Broker

A small stdlib-only Python 3.11+ service that proxies TikTok Login Kit
QR-code login so the TikTok **client secret never ships inside the desktop
app**. It is **not hosted by default**: the user (or their organization)
deploys it on infrastructure they control, with their own TikTok developer
app credentials. Without a deployed broker and an approved TikTok app, QR
login in DZ LIVE STUDIO is honestly unavailable.

> **Verify upstream docs first:** the exact upstream payload (field names,
> encoding, and response shape) for the QR endpoints below must be verified
> against the current TikTok Login Kit documentation before production use.
> Endpoint URLs follow blueprint section 2.1:
> `https://open.tiktokapis.com/v2/oauth/get_qrcode/` and
> `https://open.tiktokapis.com/v2/oauth/check_qrcode/`.

## Endpoints

| Method | Path | Body | Response |
|---|---|---|---|
| GET | `/health` | — | `{"ok": true}` |
| POST | `/qr/start` | `{}` | Upstream QR payload (secret-shaped fields stripped) |
| POST | `/qr/check` | `{"ticket": "..."}` | Upstream status/token payload (secret-shaped fields stripped) |

Errors are JSON: `{"ok": false, "error": "..."}`. If the upstream TikTok
endpoint is unreachable, the broker returns an honest `502` and never echoes
the upstream body.

## Environment variables (only source of configuration)

| Variable | Required | Meaning |
|---|---|---|
| `TIKTOK_CLIENT_KEY` | yes | TikTok app client key |
| `TIKTOK_CLIENT_SECRET` | yes | TikTok app client secret. The broker **refuses to start** if it is missing. |
| `BROKER_ALLOWED_ORIGIN` | no | Single origin allowed by CORS (e.g. `https://example.com`). Empty = no CORS headers. |
| `PORT` | no | Listen port (default `8787`). |

See `.env.example` for placeholder names. Set real values only in your
host's environment/secret settings — never in source control, never in the
desktop app, and never in overlay/OBS URLs.

## Run

```sh
TIKTOK_CLIENT_KEY=... TIKTOK_CLIENT_SECRET=... PORT=8787 python3 broker.py
```

No dependencies to install (`requirements.txt` is intentionally empty of
packages). Put the broker behind HTTPS (reverse proxy or platform TLS) in
production; tokens pass through this connection to the caller.

## Security notes

- Tokens returned by TikTok are passed through to the caller over the broker
  connection. They are **never stored** and **never logged**.
- Logging is method/path/status only — never request/response bodies,
  secrets, tickets, or tokens. Query strings are not logged.
- Secret-shaped fields (`*secret*`) are stripped from upstream responses.
- Per-IP rate limiting: 30 requests/minute, then `429`.
- Request bodies are capped at 16 KiB (`413` above that); invalid JSON is
  `400`.
- Upstream calls have a 10-second timeout.
- CORS headers are emitted only when the request `Origin` exactly matches
  `BROKER_ALLOWED_ORIGIN`.
- The broker never asks for or handles a TikTok password, cookies, or
  session tokens. QR login is completed by the user in the TikTok app.

## Tests

```sh
cd services/auth_broker
python3 -m unittest
```

Tests mock the upstream call (`broker.urlopen`) and cover: health, missing
secret/key refusal in the config loader, rate limiting, secret/token absence
from logs and responses, QR start/check proxy shape, upstream failure `502`,
and CORS scoping.
