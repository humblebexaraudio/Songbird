; Songbird Windows installer (Inno Setup 6): iscc installer\windows\Songbird.iss
#define AppName "Songbird"
#define AppVersion "1.1.0"
#define Company "Humble Bexar Audio"
#define BuildDir "..\..\build\Songbird_artefacts\Release"

[Setup]
AppId={{6E2B6C1A-5B7D-4D7E-9C11-53B0D1F0A8E4}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Company}
DefaultDirName={commonpf64}\{#Company}\{#AppName}
DefaultGroupName={#Company}\{#AppName}
DisableProgramGroupPage=yes
OutputDir=..\..\dist
OutputBaseFilename={#AppName}-{#AppVersion}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
InfoBeforeFile=before.txt
InfoAfterFile=after.txt
UninstallDisplayName={#AppName} by {#Company}
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in"; Types: full custom; Flags: fixed
Name: "app"; Description: "Standalone app"; Types: full
Name: "guide"; Description: "User guide (PDF)"; Types: full

[Files]
Source: "{#BuildDir}\VST3\Songbird.vst3\*"; DestDir: "{commoncf64}\VST3\Songbird.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\Songbird.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "..\..\docs\Songbird User Guide.pdf"; DestDir: "{app}"; Components: guide; Flags: ignoreversion

[Icons]
Name: "{group}\Songbird"; Filename: "{app}\Songbird.exe"; Components: app
Name: "{group}\Songbird User Guide"; Filename: "{app}\Songbird User Guide.pdf"; Components: guide
Name: "{group}\Uninstall Songbird"; Filename: "{uninstallexe}"
