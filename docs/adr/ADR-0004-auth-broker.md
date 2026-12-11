# ADR-0004: Self-Hosted Auth Broker for Login Kit QR

- Status: Accepted (2026-12-11)

## Context

TikTok Login Kit QR sign-in requires a registered TikTok for Developers
app and a server side holding the `client_secret` to exchange the
authorization code. A desktop binary cannot hold a secret: anything in the
app or ZIP is extractable. The project also ships no hosted backend.

## Decision

Provide the Auth Broker as source under `services/auth_broker`, deployed
and operated by the owner on hosting they control, behind HTTPS. The
`client_secret` exists only in the broker's environment. The desktop app
talks to the broker over HTTPS and never sees the secret. Until the owner
registers an app and deploys the broker, QR login is shown as unavailable
and the app remains fully usable for scene prep and recording.

## Consequences

- No secret in the app, ZIP, repository, or logs — enforced by `.gitignore`
  and documented in SECURITY.md.
- Owner operates one small service; PHASE0_CHECKLIST.md steps 2-3 cover
  registration and deployment.
- No TikTok password, cookies, or session tokens are involved at any point.
