[Setup]
AppName=FlowDictate
AppVersion=1.0.0
AppPublisher=FlowDictate Inc
DefaultDirName={autopf}\FlowDictate
DefaultGroupName=FlowDictate
OutputDir=..\dist
OutputBaseFilename=FlowDictate-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=lowest
SetupIconFile=..\assets\icon.ico
WizardStyle=modern

[Files]
Source: "..\build\Release\FlowDictate.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\models\whisper\ggml-small.bin"; DestDir: "{app}\models\whisper"; Flags: ignoreversion
Source: "..\models\llm\qwen2.5-1.5b-q4_k_m.gguf"; DestDir: "{app}\models\llm"; Flags: ignoreversion
Source: "..\assets\*"; DestDir: "{app}\assets"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{group}\FlowDictate"; Filename: "{app}\FlowDictate.exe"
Name: "{autodesktop}\FlowDictate"; Filename: "{app}\FlowDictate.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\FlowDictate.exe"; Description: "Launch FlowDictate"; Flags: nowait postinstall skipifsilent

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop icon"; GroupDescription: "Additional icons:"
Name: "startup"; Description: "Start FlowDictate on Windows &login"; GroupDescription: "Startup options:"

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "FlowDictate"; ValueData: "\"{app}\FlowDictate.exe\""; Tasks: startup
