# Removed instruments

Boom Bap Scratch, Boom Bap Bassline, and Boom Bap Sample Synth are removed from this repository. Their source, tests, and CMake targets are gone. The plugin codes stay reserved so a later plugin does not take them:

| Product | Reserved code | Bundle that the uninstall deletes |
| --- | --- | --- |
| Boom Bap Scratch | BbSc | `Boom Bap Scratch.vst3` |
| Boom Bap Bassline | BbBl | `Boom Bap Bassline.vst3` |
| Boom Bap Sample Synth | BbSy | `Boom Bap Sample Synth.vst3` |
| BoomBap Drums | BbDr | `BoomBap Drums.vst3` |
| BoomBap Drum Punch | BbDp | `BoomBap Drum Punch.vst3` |

`Scripts/Uninstall-BoomBap-Effects.command` deletes those three bundles from the user VST3 folder and `/Library/Audio/Plug-Ins/VST3`. The macOS package preinstall and the Windows installer delete the same names, plus the older effect names this suite already replaced:

- `Boom Bap Harmonics.vst3`
- `Boom Bap Master.vst3`
- `Boom Bap Sample Match.vst3`

A session that used Scratch, Bassline, or Sample Synth shows that plugin as missing. Effect plugin codes are unchanged. User preset files on disk are left where they are.
