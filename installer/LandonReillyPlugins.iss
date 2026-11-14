; All plugins are selected by default. Uncheck any you do not want.
; They install into the shared VST3 folder.

#define Build "..\build\windows-x64"

[Setup]
AppId={{7C4E9A21-5B18-4F6D-A3E2-9D0C6B1F4A87}
AppName=Landon Reilly Plugins
AppVersion=1.0.0
AppPublisher=Landon Reilly
AppVerName=Landon Reilly Plugins 1.0.0
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir={#Build}\installer
OutputBaseFilename=LandonReillyPlugins-Setup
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
Name: "mix"; Description: "Boom Bap Mix"; Types: full
Name: "master"; Description: "Boom Bap Master"; Types: full
Name: "scratch"; Description: "Boom Bap Scratch"; Types: full
Name: "harmonics"; Description: "Boom Bap Harmonics"; Types: full
Name: "drumpunch"; Description: "Boom Bap Drum Punch"; Types: full
Name: "spectrum"; Description: "Boom Bap Master Spectrum"; Types: full
Name: "noise"; Description: "Boom Bap Noise"; Types: full
Name: "magnetismus"; Description: "Magnetismus"; Types: full
Name: "bassline"; Description: "Boom Bap Bassline"; Types: full
Name: "samplematch"; Description: "Boom Bap Sample Match"; Types: full
Name: "samplesynth"; Description: "Boom Bap Sample Synth"; Types: full
Name: "boombap"; Description: "Boom Bap Plugin"; Types: full
Name: "saturator"; Description: "Sound Saturator"; Types: full

[Files]
Source: "{#Build}\BoomBapMix_artefacts\Release\VST3\Boom Bap Mix.vst3\*"; DestDir: "{app}\Boom Bap Mix.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: mix
Source: "{#Build}\BoomBapMaster_artefacts\Release\VST3\Boom Bap Master.vst3\*"; DestDir: "{app}\Boom Bap Master.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: master
Source: "{#Build}\BoomBapScratch_artefacts\Release\VST3\Boom Bap Scratch.vst3\*"; DestDir: "{app}\Boom Bap Scratch.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: scratch
Source: "{#Build}\BoomBapHarmonics_artefacts\Release\VST3\Boom Bap Harmonics.vst3\*"; DestDir: "{app}\Boom Bap Harmonics.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: harmonics
Source: "{#Build}\BoomBapDrumPunch_artefacts\Release\VST3\Boom Bap Drum Punch.vst3\*"; DestDir: "{app}\Boom Bap Drum Punch.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: drumpunch
Source: "{#Build}\BoomBapSpectrum_artefacts\Release\VST3\Boom Bap Master Spectrum.vst3\*"; DestDir: "{app}\Boom Bap Master Spectrum.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: spectrum
Source: "{#Build}\BoomBapNoise_artefacts\Release\VST3\Boom Bap Noise.vst3\*"; DestDir: "{app}\Boom Bap Noise.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: noise
Source: "{#Build}\BoomBapMagnetismus_artefacts\Release\VST3\Magnetismus.vst3\*"; DestDir: "{app}\Magnetismus.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: magnetismus
Source: "{#Build}\BoomBapBassline_artefacts\Release\VST3\Boom Bap Bassline.vst3\*"; DestDir: "{app}\Boom Bap Bassline.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: bassline
Source: "{#Build}\BoomBapSampleMatch_artefacts\Release\VST3\Boom Bap Sample Match.vst3\*"; DestDir: "{app}\Boom Bap Sample Match.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: samplematch
Source: "{#Build}\BoomBapSampleSynth_artefacts\Release\VST3\Boom Bap Sample Synth.vst3\*"; DestDir: "{app}\Boom Bap Sample Synth.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: samplesynth
Source: "{#Build}\BoomBapDrums_artefacts\Release\VST3\BoomBap Drums.vst3\*"; DestDir: "{app}\BoomBap Drums.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapSamples_artefacts\Release\VST3\BoomBap Samples.vst3\*"; DestDir: "{app}\BoomBap Samples.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLowEnd_artefacts\Release\VST3\BoomBap Low End.vst3\*"; DestDir: "{app}\BoomBap Low End.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLofi_artefacts\Release\VST3\BoomBap Lo-fi.vst3\*"; DestDir: "{app}\BoomBap Lo-fi.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapEcho_artefacts\Release\VST3\BoomBap Echo & Space.vst3\*"; DestDir: "{app}\BoomBap Echo & Space.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\BoomBapLoop_artefacts\Release\VST3\BoomBap Loop & Performance.vst3\*"; DestDir: "{app}\BoomBap Loop & Performance.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: boombap
Source: "{#Build}\SoundSaturator_artefacts\Release\VST3\Sound Saturator.vst3\*"; DestDir: "{app}\Sound Saturator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: saturator
