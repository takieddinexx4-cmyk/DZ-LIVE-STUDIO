# Security

## Hard rules

1. **No TikTok password, ever.** The app never asks for, receives, or stores
   a TikTok password. Sign-in is Login Kit QR through the Auth Broker.
2. **No cookies or session tokens.** The app and broker never collect,
   store, or use TikTok cookies/session data, and never scrape web
   sessions.
3. **No reverse engineering** of TikTok clients or private protocols, and
   **no impersonation** of TikTok LIVE Studio or any official client.
4. **Secrets stay server-side.** The TikTok `client_secret` exists only in
   the self-hosted Auth Broker's environment. It must never appear in the
   app binary, the ZIP, the repository, CI logs, screenshots, or chat.
5. **No fake data.** Simulated events are labeled TEST and kept separate
   from any real statistics.
6. **Stream keys are user-supplied** from authorized sources, stored only
   locally, masked in the UI, and never logged or transmitted anywhere
   except the RTMP server the user configured.

## Handling secrets in development and CI

- `.env` files are git-ignored; only `.env.example` (names, no values) may
  be committed.
- CI uses GitHub secrets for anything sensitive (e.g. signing certificate);
  the build script never prints secret values.
- Dependencies are pinned (`scripts/ci/deps.lock.json`); Qt and obs-studio
  come from their official distribution points only.
- Report a leaked secret immediately: rotate it at TikTok for Developers /
  the hosting panel first, then clean history.

## Auth Broker notes

- Deploy only on hosting the owner controls, behind HTTPS.
- The broker holds the secret, performs the code exchange, and returns only
  the minimum session result to the app.
- Rate-limit login session creation; expire QR sessions quickly; log
  metadata, never tokens.

## Reporting a vulnerability

Open a private security advisory on the GitHub repository (or contact the
owner directly). Do not post secrets, tokens, or exploit details in public
issues.
