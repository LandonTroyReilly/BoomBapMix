#pragma once

namespace bbm::master
{
inline constexpr const char* bypass = "mst.bypass";
inline constexpr const char* os = "mst.os";

inline constexpr const char* inTrim = "mst.input.trim";
inline constexpr const char* inDc = "mst.input.dc";
inline constexpr const char* inHpfOn = "mst.input.hpf.on";
inline constexpr const char* inHpfHz = "mst.input.hpf.hz";
inline constexpr const char* in1On = "mst.input.b1.on";
inline constexpr const char* in1Hz = "mst.input.b1.hz";
inline constexpr const char* in1Db = "mst.input.b1.db";
inline constexpr const char* in1Q = "mst.input.b1.q";
inline constexpr const char* in2On = "mst.input.b2.on";
inline constexpr const char* in2Hz = "mst.input.b2.hz";
inline constexpr const char* in2Db = "mst.input.b2.db";
inline constexpr const char* in2Q = "mst.input.b2.q";
inline constexpr const char* in3On = "mst.input.b3.on";
inline constexpr const char* in3Hz = "mst.input.b3.hz";
inline constexpr const char* in3Db = "mst.input.b3.db";
inline constexpr const char* in3Q = "mst.input.b3.q";
inline constexpr const char* in4On = "mst.input.b4.on";
inline constexpr const char* in4Hz = "mst.input.b4.hz";
inline constexpr const char* in4Db = "mst.input.b4.db";
inline constexpr const char* in4Q = "mst.input.b4.q";

inline constexpr const char* sampOn = "mst.sampler.on";
inline constexpr const char* sampVoice = "mst.sampler.voice";
inline constexpr const char* sampMix = "mst.sampler.mix";
inline constexpr const char* sampLevel = "mst.sampler.level";

inline constexpr const char* conOn = "mst.console.on";
inline constexpr const char* conVoice = "mst.console.voice";
inline constexpr const char* conDrive = "mst.console.drive";
inline constexpr const char* conHead = "mst.console.head";
inline constexpr const char* conTrim = "mst.console.trim";
inline constexpr const char* conBlend = "mst.console.blend";

inline constexpr const char* tapeOn = "mst.tape.on";
inline constexpr const char* tapeSpeed = "mst.tape.speed";
inline constexpr const char* tapeDrive = "mst.tape.drive";
inline constexpr const char* tapeTrim = "mst.tape.playback";
inline constexpr const char* tapeBlend = "mst.tape.blend";
inline constexpr const char* tapeHiss = "mst.tape.hiss";
inline constexpr const char* tapeWow = "mst.tape.wow";

inline constexpr const char* toneOn = "mst.tone.on";
inline constexpr const char* lowOn = "mst.tone.low.on";
inline constexpr const char* lowHz = "mst.tone.low.hz";
inline constexpr const char* lowDb = "mst.tone.low.db";
inline constexpr const char* lowAssign = "mst.tone.low.assign";
inline constexpr const char* highOn = "mst.tone.high.on";
inline constexpr const char* highHz = "mst.tone.high.hz";
inline constexpr const char* highDb = "mst.tone.high.db";
inline constexpr const char* highAssign = "mst.tone.high.assign";
inline constexpr const char* bell1On = "mst.tone.bell1.on";
inline constexpr const char* bell1Hz = "mst.tone.bell1.hz";
inline constexpr const char* bell1Db = "mst.tone.bell1.db";
inline constexpr const char* bell1Q = "mst.tone.bell1.q";
inline constexpr const char* bell1Assign = "mst.tone.bell1.assign";
inline constexpr const char* bell2On = "mst.tone.bell2.on";
inline constexpr const char* bell2Hz = "mst.tone.bell2.hz";
inline constexpr const char* bell2Db = "mst.tone.bell2.db";
inline constexpr const char* bell2Q = "mst.tone.bell2.q";
inline constexpr const char* bell2Assign = "mst.tone.bell2.assign";
inline constexpr const char* boostDb = "mst.tone.boost";
inline constexpr const char* attenDb = "mst.tone.atten";
inline constexpr const char* tiltDb = "mst.tone.tilt";

inline constexpr const char* glueOn = "mst.glue.on";
inline constexpr const char* gluePos = "mst.glue.position";
inline constexpr const char* glueMode = "mst.glue.mode";
inline constexpr const char* glueThr = "mst.glue.threshold";
inline constexpr const char* glueRatio = "mst.glue.ratio";
inline constexpr const char* glueKnee = "mst.glue.knee";
inline constexpr const char* glueAtk = "mst.glue.attack";
inline constexpr const char* glueRel = "mst.glue.release";
inline constexpr const char* glueHpf = "mst.glue.hpf";
inline constexpr const char* glueMake = "mst.glue.makeup";
inline constexpr const char* glueMix = "mst.glue.mix";
inline constexpr const char* glueCap = "mst.glue.cap";

inline constexpr const char* dynOn = "mst.dyn.on";
inline constexpr const char* dyn1On = "mst.dyn.b1.on";
inline constexpr const char* dyn1Hz = "mst.dyn.b1.hz";
inline constexpr const char* dyn1Q = "mst.dyn.b1.q";
inline constexpr const char* dyn1Range = "mst.dyn.b1.range";
inline constexpr const char* dyn1Thr = "mst.dyn.b1.threshold";
inline constexpr const char* dyn1Atk = "mst.dyn.b1.attack";
inline constexpr const char* dyn1Rel = "mst.dyn.b1.release";
inline constexpr const char* dyn2On = "mst.dyn.b2.on";
inline constexpr const char* dyn2Hz = "mst.dyn.b2.hz";
inline constexpr const char* dyn2Q = "mst.dyn.b2.q";
inline constexpr const char* dyn2Range = "mst.dyn.b2.range";
inline constexpr const char* dyn2Thr = "mst.dyn.b2.threshold";
inline constexpr const char* dyn2Atk = "mst.dyn.b2.attack";
inline constexpr const char* dyn2Rel = "mst.dyn.b2.release";
inline constexpr const char* deessOn = "mst.deess.on";
inline constexpr const char* deessHz = "mst.deess.hz";
inline constexpr const char* deessRange = "mst.deess.range";

inline constexpr const char* mbOn = "mst.mb.on";
inline constexpr const char* mbLowHz = "mst.mb.lowHz";
inline constexpr const char* mbHighHz = "mst.mb.highHz";
inline constexpr const char* mbSolo = "mst.mb.solo";
inline constexpr const char* mbLOn = "mst.mb.low.on";
inline constexpr const char* mbLThr = "mst.mb.low.threshold";
inline constexpr const char* mbLRatio = "mst.mb.low.ratio";
inline constexpr const char* mbLAtk = "mst.mb.low.attack";
inline constexpr const char* mbLRel = "mst.mb.low.release";
inline constexpr const char* mbLCap = "mst.mb.low.cap";
inline constexpr const char* mbMOn = "mst.mb.mid.on";
inline constexpr const char* mbMThr = "mst.mb.mid.threshold";
inline constexpr const char* mbMRatio = "mst.mb.mid.ratio";
inline constexpr const char* mbMAtk = "mst.mb.mid.attack";
inline constexpr const char* mbMRel = "mst.mb.mid.release";
inline constexpr const char* mbMCap = "mst.mb.mid.cap";
inline constexpr const char* mbHOn = "mst.mb.high.on";
inline constexpr const char* mbHThr = "mst.mb.high.threshold";
inline constexpr const char* mbHRatio = "mst.mb.high.ratio";
inline constexpr const char* mbHAtk = "mst.mb.high.attack";
inline constexpr const char* mbHRel = "mst.mb.high.release";
inline constexpr const char* mbHCap = "mst.mb.high.cap";

inline constexpr const char* stOn = "mst.stereo.on";
inline constexpr const char* stMid = "mst.stereo.mid";
inline constexpr const char* stSide = "mst.stereo.side";
inline constexpr const char* stBal = "mst.stereo.balance";
inline constexpr const char* stHpfOn = "mst.stereo.hpf.on";
inline constexpr const char* stHpfHz = "mst.stereo.hpf.hz";
inline constexpr const char* stHpfBlend = "mst.stereo.hpf.blend";

inline constexpr const char* clipOn = "mst.clip.on";
inline constexpr const char* clipThr = "mst.clip.threshold";
inline constexpr const char* clipHard = "mst.clip.hard";
inline constexpr const char* clipComp = "mst.clip.compensation";
inline constexpr const char* finishTrim = "mst.finish.trim";
inline constexpr const char* limOn = "mst.lim.on";
inline constexpr const char* limMode = "mst.lim.mode";
inline constexpr const char* limLook = "mst.lim.lookahead";
inline constexpr const char* limRel = "mst.lim.release";
inline constexpr const char* limCeil = "mst.lim.ceiling";
inline constexpr const char* limDrive = "mst.lim.drive";
inline constexpr const char* guardOn = "mst.guard.on";
inline constexpr const char* guardCeil = "mst.guard.ceiling";
inline constexpr const char* dither = "mst.dither";
}
