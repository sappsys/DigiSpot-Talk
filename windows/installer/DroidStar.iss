; Inno Setup script for the self-contained Windows folder produced by
; scripts/build-windows.ps1. Compile after the dist\DroidStar-<ver>-windows-x64
; folder exists. The version is NOT written here: it comes from DroidStar.pro.
;   scripts/build-windows.ps1 -Installer      (passes it automatically), or
;   ISCC /DMyAppVersion=0.45.07d windows\installer\DroidStar.iss
; Get the current value with: bash scripts/version.sh

#ifndef MyAppVersion
  #error MyAppVersion is not set. Pass /DMyAppVersion=<version from DroidStar.pro> to ISCC.
#endif
#define MyAppName "DroidStar"
#define MyAppPublisher "M8NLR"
#define MyAppURL "https://github.com/sappsys/DroidStar-Android"
#define MyAppExeName "DroidStar.exe"
#define MyBuildDir "..\..\dist\DroidStar-" + MyAppVersion + "-windows-x64"

[Setup]
; AppId is deliberately left as-is even though the tail is not a hex GUID. Inno only
; needs it to be unique and stable; changing it now would make Windows treat the next
; installer as a different product, leaving a second copy beside existing installs
; instead of upgrading them.
AppId={{A7C3E9D1-4B2F-4E8A-9C1D-DroidStarWin01}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=..\..\dist
OutputBaseFilename=DroidStar-{#MyAppVersion}-windows-x64-setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
WizardStyle=modern
; GPL-3.0 for DroidStar itself. Third-party notices ship in the app folder
; (THIRD_PARTY_NOTICES.md, copied there by scripts/build-windows.ps1).
LicenseFile=..\..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#MyBuildDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
