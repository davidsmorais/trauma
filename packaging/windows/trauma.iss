; Packs a built dist\ into Trauma-<version>-setup.exe, for one user and without administrator rights.
; Run .\build.ps1 first, then: ISCC.exe /DVersion=0.2.0 packaging\windows\trauma.iss
; It installs to the same folder as install.ps1. The app's updater runs it with /SILENT, and looks for
; the file by this name.
#ifndef Version
  #error Pass the version, as in /DVersion=0.2.0
#endif

[Setup]
AppId={{6F0D5C0E-6C0B-4E55-9C55-2B7A8E1D7A44}
AppName=Trauma
AppVersion={#Version}
AppPublisherURL=https://github.com/davidsmorais/trauma
AppUpdatesURL=https://github.com/davidsmorais/trauma/releases
DefaultDirName={localappdata}\Programs\Trauma
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
SourceDir=..\..
OutputDir=out
OutputBaseFilename=Trauma-{#Version}-setup
SetupIconFile=app\trauma.ico
UninstallDisplayIcon={app}\trauma.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no

[Files]
Source: "dist\*"; Excludes: "install.ps1"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{userprograms}\Trauma"; Filename: "{app}\trauma.exe"; WorkingDir: "{app}"; Comment: "Records, transcribes and summarises meetings on this computer"

[Run]
; Also runs after a silent update, so that Trauma comes back by itself.
Filename: "{app}\trauma.exe"; WorkingDir: "{app}"; Description: "Open Trauma"; Flags: nowait postinstall
