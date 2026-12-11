# Packaging / التغليف

## Portable ZIP (primary deliverable)

CI (`scripts/ci/build.ps1 -Stage build`) stages the application in
`dist-stage/` — `DZLiveStudio.exe`, Qt runtime via `windeployqt`, libobs
runtime files copied from the pinned obs-studio release when present,
`LICENSE`, `README.md`, and `BUILD_INFO.txt` — then compresses it to:

```text
dist/DZ-LIVE-STUDIO-<VERSION>-win64-portable.zip
```

Unzip anywhere and run `DZLiveStudio.exe`. No installation and no
administrator rights are needed. If `obs.dll` is absent the app still starts
and shows an honest engine-unavailable state instead of pretending to work.

الحزمة المحمولة هي المنتج الأساسي: فكّ الضغط في أي مكان وشغّل
`DZLiveStudio.exe` دون تثبيت ودون صلاحيات مسؤول.

## Installer (optional)

`installer/dz-live-studio.iss` is an Inno Setup 6 script:

- per-user install (`PrivilegesRequired=lowest`), no admin required;
- Start menu shortcut, optional desktop shortcut;
- standard uninstaller (Settings / Control Panel);
- Windows 10/11 x64 only (`MinVersion=10.0`, `x64compatible`).

CI builds it only when `ISCC.exe` is found on the runner; otherwise it logs a
warning and ships the portable ZIP only. NSIS is not used: the project ships
an Inno Setup script, not an `.nsi` script.

Manual build (from the repository root, after a build stage run):

```powershell
ISCC /DStageDir=dist-stage /DOutDir=dist /DAppVersion=1.0.0 packaging\installer\dz-live-studio.iss
```

## What is NOT packaged

- No TikTok password, cookies, or session data — ever.
- No Auth Broker `client_secret`; it lives only in the self-hosted broker's
  environment (see `docs/adr/ADR-0004-auth-broker.md`).
- No virtual camera driver/filter in 1.0.0 (see
  `docs/adr/ADR-0003-virtual-camera.md`); 1.0.0 ships preflight detection and
  an honest status display.
- No code signature in 1.0.0 unless a certificate is provided by the owner;
  Windows SmartScreen may warn on first run (see `docs/PHASE0_CHECKLIST.md`).
