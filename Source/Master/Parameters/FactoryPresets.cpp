#include "FactoryPresets.h"
#include "ParameterIds.h"

namespace bbm::master
{
const std::vector<PresetDef>& masterPresets()
{
    static const std::vector<PresetDef> all = {
        { "Early '90s Tape Print",
          "Clean line, a light 30 ips print, a small low shelf, and about 1 dB of VCA glue.",
          { { conOn, 1.f }, { conVoice, 0.f }, { conDrive, 0.22f }, { conBlend, 1.f },
            { tapeOn, 1.f }, { tapeSpeed, 1.f }, { tapeDrive, 0.28f }, { tapeBlend, 0.2f },
            { toneOn, 1.f }, { lowOn, 1.f }, { lowHz, 80.f }, { lowDb, 0.5f },
            { glueOn, 1.f }, { glueMode, 0.f }, { gluePos, 0.f }, { glueRatio, 2.f },
            { glueAtk, 30.f }, { glueRel, 100.f }, { glueHpf, 80.f }, { glueThr, -14.f }, { glueCap, 1.f } } },
        { "'90s Punch",
          "Half a dB at 80 Hz, a broad cut at 250 Hz, VCA glue, and a classic ceiling at -0.3 dBFS.",
          { { toneOn, 1.f }, { lowOn, 1.f }, { lowHz, 80.f }, { lowDb, 0.5f },
            { bell1On, 1.f }, { bell1Hz, 250.f }, { bell1Db, -0.5f }, { bell1Q, 0.7f },
            { glueOn, 1.f }, { glueMode, 0.f }, { glueRatio, 2.f }, { glueAtk, 30.f }, { glueRel, 100.f },
            { glueHpf, 80.f }, { glueThr, -14.f }, { glueCap, 1.f },
            { limOn, 1.f }, { limMode, 0.f }, { limLook, 1.5f }, { limRel, 100.f }, { limCeil, -0.3f } } },
        { "'96 Three-Band",
          "Gentle low, mid, and high compression with a classic ceiling.",
          { { mbOn, 1.f }, { mbLowHz, 110.f }, { mbHighHz, 3000.f },
            { mbLOn, 1.f }, { mbLRatio, 1.35f }, { mbLAtk, 45.f }, { mbLRel, 180.f }, { mbLCap, 1.f }, { mbLThr, -16.f },
            { mbMOn, 1.f }, { mbMRatio, 1.25f }, { mbMAtk, 25.f }, { mbMRel, 120.f }, { mbMCap, 1.f }, { mbMThr, -16.f },
            { mbHOn, 1.f }, { mbHRatio, 1.2f }, { mbHAtk, 12.f }, { mbHRel, 80.f }, { mbHCap, 1.f }, { mbHThr, -16.f },
            { limOn, 1.f }, { limMode, 0.f }, { limRel, 100.f }, { limCeil, -0.3f }, { limLook, 1.5f } } },
        { "2000 CD Punch",
          "A smooth discrete compressor and an adaptive limiter for a denser master.",
          { { glueOn, 1.f }, { glueMode, 1.f }, { glueRatio, 1.5f }, { glueAtk, 20.f }, { glueRel, 120.f },
            { glueThr, -14.f }, { glueCap, 1.f }, { glueHpf, 80.f },
            { limOn, 1.f }, { limMode, 1.f }, { limCeil, -0.3f }, { limRel, 120.f }, { limLook, 1.5f } } },
        { "SP Beat Tape",
          "Discrete glue with a sixteenth-note release at 90 BPM, a little air, and a classic ceiling.",
          { { glueOn, 1.f }, { glueMode, 1.f }, { glueRatio, 1.4f }, { glueAtk, 25.f }, { glueRel, 165.f },
            { glueThr, -14.f }, { glueCap, 1.f }, { glueHpf, 70.f },
            { toneOn, 1.f }, { highOn, 1.f }, { highHz, 9000.f }, { highDb, 0.5f },
            { limOn, 1.f }, { limMode, 0.f }, { limRel, 100.f }, { limCeil, -0.3f }, { limLook, 1.5f } } },
        { "Digital Release",
          "True-peak guard at -1.0 dBTP. Upstream stages stay off until you need them.",
          { { guardOn, 1.f }, { guardCeil, -1.f } } },
        { "Vinyl Premaster",
          "Unity image with the stereo checks available. Leave level and format to the cutting spec.",
          { { stOn, 1.f }, { stMid, 0.f }, { stSide, 0.f }, { stBal, 0.f } } },
    };
    return all;
}
}
