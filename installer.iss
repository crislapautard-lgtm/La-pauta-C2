[Setup]
AppName=La Pauta C2
AppVersion=1.0.0
AppPublisher=La Pauta
DefaultDirName={autopf}\La Pauta\C2
DefaultGroupName=La Pauta
OutputDir=dist
OutputBaseFilename=LaPautaC2-Setup
Compression=lzma
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
DisableProgramGroupPage=yes

[Files]
; Plugin VST3 -> carpeta estandar de VST3
Source: "dist\La Pauta C2.vst3\*"; DestDir: "{commoncf64}\VST3\La Pauta C2.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
; Version Standalone para probar sin DAW
Source: "dist\La Pauta C2.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\La Pauta C2 (Standalone)"; Filename: "{app}\La Pauta C2.exe"
