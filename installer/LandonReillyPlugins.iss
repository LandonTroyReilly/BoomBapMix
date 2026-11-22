; Effects-only suite installer. Retired instrument bundles are removed by exact name.

#define Build "..\build\windows-x64"

[Setup]
AppId={{7C4E9A21-5B18-4F6D-A3E2-9D0C6B1F4A87}
AppName=Landon Reilly Plugins
AppVersion=1.1.1
AppPublisher=Landon Reilly
AppVerName=Boom Bap Effects 1.1.1
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir={#Build}\installer
OutputBaseFilename=BoomBapEffects-1.1.1-Windows-x64
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
UninstallDisplayName=Landon Reilly Plugins

[Types]
Name: "full"; Description: "All plugins"; Flags: iscustom

[Components]
Name: "mix"; Description: "BoomBap Mix"; Types: full
Name: "drumpunch"; Description: "BoomBap Drum Punch"; Types: full
Name: "spectrum"; Description: "BoomBap Master Spectrum"; Types: full
Name: "noise"; Description: "BoomBap Noise"; Types: full
Name: "magnetismus"; Description: "BoomBap Magnetismus"; Types: full
Name: "transformer"; Description: "BoomBap Transformer"; Types: full
Name: "boombap"; Description: "BoomBap Plugin"; Types: full
Name: "lab"; Description: "BoomBap Lab"; Types: full
Name: "saturator"; Description: "BoomBap Sound Saturator"; Types: full

[Files]
Source: "{#Build}\BoomBapMix_artefacts\Release\VST3\BoomBap Mix.vst3\*"; DestDir: "{app}\BoomBap Mix.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: mix
Source: "{#Build}\BoomBapDrumPunch_artefacts\Release\VST3\BoomBap Drum Punch.vst3\*"; DestDir: "{app}\BoomBap Drum Punch.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: drumpunch
Source: "{#Build}\BoomBapSpectrum_artefacts\Release\VST3\BoomBap Master Spectrum.vst3\*"; DestDir: "{app}\BoomBap Master Spectrum.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: spectrum
Source: "{#Build}\BoomBapNoise_artefacts\Release\VST3\BoomBap Noise.vst3\*"; DestDir: "{app}\BoomBap Noise.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: noise
Source: "{#Build}\BoomBapMagnetismus_artefacts\Release\VST3\BoomBap Magnetismus.vst3\*"; DestDir: "{app}\BoomBap Magnetismus.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: magnetismus
Source: "{#Build}\Transformer_artefacts\Release\VST3\BoomBap Transformer.vst3\*"; DestDir: "{app}\BoomBap Transformer.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: transformer
Source: "{#Build}\BoomBapDrums_artefacts\Release\VST3\BoomBap Drums.vst3\*"; DestDir: "{app}\BoomBap Drums.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapSamples_artefacts\Release\VST3\BoomBap Samples.vst3\*"; DestDir: "{app}\BoomBap Samples.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLowEnd_artefacts\Release\VST3\BoomBap Low End.vst3\*"; DestDir: "{app}\BoomBap Low End.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLofi_artefacts\Release\VST3\BoomBap Lo-fi.vst3\*"; DestDir: "{app}\BoomBap Lo-fi.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapEcho_artefacts\Release\VST3\BoomBap Echo & Space.vst3\*"; DestDir: "{app}\BoomBap Echo & Space.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLoop_artefacts\Release\VST3\BoomBap Loop & Performance.vst3\*"; DestDir: "{app}\BoomBap Loop & Performance.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLab_artefacts\Release\VST3\BoomBap Lab.vst3\*"; DestDir: "{app}\BoomBap Lab.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: lab
Source: "{#Build}\SoundSaturator_artefacts\Release\VST3\BoomBap Sound Saturator.vst3\*"; DestDir: "{app}\BoomBap Sound Saturator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: saturator

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Mix.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Drum Punch.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Master Spectrum.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Noise.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Magnetismus.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Transformer.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Sound Saturator.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Lab.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Scratch.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Bassline.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Sample Synth.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Harmonics.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Master.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Boom Bap Sample Match.vst3"
Type: filesandordirs; Name: "{localappdata}\Programs\Common\VST3\Boom Bap Scratch.vst3"
Type: filesandordirs; Name: "{localappdata}\Programs\Common\VST3\Boom Bap Bassline.vst3"
Type: filesandordirs; Name: "{localappdata}\Programs\Common\VST3\Boom Bap Sample Synth.vst3"
