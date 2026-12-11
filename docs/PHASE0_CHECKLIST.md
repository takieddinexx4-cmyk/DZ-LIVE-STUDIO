# Phase 0 Checklist — Human Steps

Steps only the owner can do. Do them in order; tick each box when verified.
خطوات يقوم بها صاحب المشروع بنفسه، بالترتيب.

## 1. GitHub repository and first build

- [ ] Create a new GitHub repository (private or public, owner's choice).
- [ ] Upload `DZ-LIVE-STUDIO.zip` as-is to the repository root.
- [ ] Create `.github/workflows/dz-live-studio.yml` with the supplied
      workflow text (see CI_GITHUB.md).
- [ ] Confirm the Actions run is green and download the portable ZIP from
      Artifacts/Releases.
- [ ] Run `DZLiveStudio.exe` on Windows 10/11; confirm it opens (with
      libobs, or with the engine-unavailable state if OBS was not fetched).

## 2. TikTok for Developers app (for QR login)

- [ ] Create a developer account at TikTok for Developers and register an
      app for DZ LIVE STUDIO.
- [ ] Enable Login Kit; note the client key and client secret.
- [ ] Configure the redirect/callback URLs to point at your Auth Broker.
- [ ] Keep the client secret out of chat, screenshots, the repo, and the
      app. It goes only into the broker's environment (step 3).

## 3. Deploy the Auth Broker

- [ ] Choose hosting you control (VPS or PaaS) with HTTPS.
- [ ] Deploy `services/auth_broker` from the ZIP.
- [ ] Set its environment variables, including the TikTok client secret,
      in the hosting panel only.
- [ ] Point the app's broker URL setting at your deployment and test QR
      login with your own account.

## 4. TikTok partnership (Path A)

- [ ] Submit a partnership / native output access request to TikTok.
- [ ] Record the answer and date in PROJECT_STATE.md. Until approval,
      Path A stays shown as unavailable — that is correct behavior.

## 5. Test Path B with a qualified account

- [ ] Confirm the account is eligible for TikTok LIVE Studio.
- [ ] Install a virtual camera/audio solution (external software for now;
      see ADR-0003) and a virtual audio cable if needed.
- [ ] Run the app's preflight, select the virtual devices in LIVE Studio,
      and do a private/test live if the account allows it.
- [ ] Record exactly what worked (devices, resolution, audio) in
      PROJECT_STATE.md. Do not claim more than what was observed.

## 6. Code signing (recommended before public release)

- [ ] Obtain a Windows code-signing certificate (OV or EV) in the owner's
      or organization's name.
- [ ] Store it as a CI secret in GitHub (never in the repo/ZIP) and enable
      signing of the exe and installer.
- [ ] Verify SmartScreen behavior on a clean machine.

## 7. Release hygiene

- [ ] Decide the repository visibility and whether releases are public.
- [ ] Confirm LICENSE and LICENSES/ are present in the shipped ZIP.
- [ ] Tag the release matching `VERSION` (1.0.0).
