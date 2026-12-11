# TODO (prioritized)

## P0 — needed for a real TikTok LIVE session

- [ ] Create the GitHub repository, upload `DZ-LIVE-STUDIO.zip` + workflow,
      confirm a green Actions build, and record the result in
      PROJECT_STATE.md.
- [ ] Register the app in TikTok for Developers; obtain client key/secret.
- [ ] Deploy the Auth Broker (`services/auth_broker`) on owned hosting;
      set the secret only in its environment; verify QR login end to end.
- [ ] Request TikTok partnership / native output access (Path A).
- [ ] Test Path B with a qualified account in TikTok LIVE Studio and record
      exactly what was accepted (virtual camera/audio devices, resolution).
- [ ] Decide and implement the bundled virtual camera (DirectShow first,
      ADR-0003) or formally keep relying on external software.

## P1 — release quality

- [ ] Obtain a code-signing certificate; sign exe + installer in CI.
- [ ] Verify the Inno Setup installer on a clean Windows 10 and Windows 11 VM
      (install, Start menu, uninstall, per-user no-admin).
- [ ] Verify portable ZIP on a clean machine with no Qt/OBS installed.
- [ ] Crash reporting / log export flow that never includes secrets.
- [ ] Accessibility and RTL visual pass over every QML screen.

## P2 — features after the above

- [ ] Official events integration if/when TikTok grants API access
      (comments/gifts/moderation); keep community provider opt-in.
- [ ] Media Foundation virtual camera for newer Windows builds (ADR-0003).
- [ ] Scene collections import/export; profile backup.
- [ ] Auto-update check (opt-in, signed releases only).

## Explicitly never

- Asking for a TikTok password.
- Collecting/storing/using cookies or session tokens.
- Reverse engineering TikTok clients or impersonating TikTok LIVE Studio.
- Presenting simulated/TEST data as real live data.
