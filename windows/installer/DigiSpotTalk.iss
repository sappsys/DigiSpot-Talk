; Inno Setup script for the self-contained Windows folder produced by
; scripts/build-windows.ps1. Compile after the dist\DigiSpot-Talk-<ver>-windows-x64
; folder exists. The version is NOT written here: it comes from DigiSpotTalk.pro.
;   scripts/build-windows.ps1 -Installer      (passes it automatically), or
;   ISCC /DMyAppVersion=0.45.07d windows\installer\DigiSpotTalk.iss
; Get the current value with: bash scripts/version.sh

#ifndef MyAppVersion
  #error MyAppVersion is not set. Pass /DMyAppVersion=<version from DigiSpotTalk.pro> to ISCC.
#endif
#define MyAppName "DigiSpot Talk"
#define MyAppPublisher "M8NLR"
#define MyAppURL "https://github.com/sappsys/DigiSpot-Talk"
#define MyAppExeName "DigiSpotTalk.exe"
#define MyBuildDir "..\..\dist\DigiSpot-Talk-" + MyAppVersion + "-windows-x64"

[Setup]
; Inno needs AppId to be unique and stable: never change it, or Windows treats the next
; installer as a different product. (DroidStar builds used another id, so they sit side by side.)
AppId={{0EE753D4-7771-47E2-AC48-7897DEC71B82}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=..\..\dist
OutputBaseFilename=DigiSpot-Talk-{#MyAppVersion}-windows-x64-setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
WizardStyle=modern
; GPL-3.0 for DigiSpot Talk itself. Third-party notices ship in the app folder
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
