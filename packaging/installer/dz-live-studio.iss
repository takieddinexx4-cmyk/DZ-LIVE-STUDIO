; DZ LIVE STUDIO - Inno Setup installer script
; Per-user install: no administrator rights required.
; Built by scripts/ci/build.ps1 when ISCC is available:
;   ISCC /DStageDir=<dist-stage> /DOutDir=<dist> /DAppVersion=<x.y.z> dz-live-studio.iss
; The defines below provide defaults for a manual build from the repo root.

#ifndef StageDir
  #define StageDir "..\..\dist-stage"
#endif
#ifndef OutDir
  #define OutDir "..\..\dist"
#endif
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

#define AppName "DZ LIVE STUDIO"
#define AppExeName "DZLiveStudio.exe"
#define AppPublisher "DZ LIVE STUDIO contributors"

[Setup]
AppId={{8F3A2C41-6B7D-4E2A-9C15-D21A5E770101}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
OutputDir={#OutDir}
OutputBaseFilename=DZ-LIVE-STUDIO-{#AppVersion}-win64-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
UninstallDisplayName={#AppName} {#AppVersion}
UninstallDisplayIcon={app}\{#AppExeName}
LicenseFile=..\..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExeName}"; Description: "Launch {#AppName}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\logs"
