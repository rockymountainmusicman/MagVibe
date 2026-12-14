[Setup]
AppName=MagVibe
AppVersion=1.0
AppPublisher=SparkAudio
DefaultDirName={autopf}\MagVibe
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=installer_out
OutputBaseFilename=MagVibe-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes

[Types]
Name: "full"; Description: "VST3 plugin + Standalone"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (C:\Program Files\Common Files\VST3)"; Types: full custom
Name: "standalone"; Description: "Standalone app (C:\Program Files\MagVibe)"; Types: full custom

[Files]
Source: "out\MagVibe.vst3\*"; DestDir: "{commoncf64}\VST3\MagVibe.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "out\MagVibe.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\MagVibe"; Filename: "{app}\MagVibe.exe"; Components: standalone
