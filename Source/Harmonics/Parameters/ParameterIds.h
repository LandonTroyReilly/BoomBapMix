#pragma once

#include <cstring>

namespace bbh
{
inline constexpr int slotCount = 6;

inline constexpr const char* inGain = "hm.in";
inline constexpr const char* outGain = "hm.out";
inline constexpr const char* quality = "hm.quality";

inline constexpr const char* typeId[slotCount] = {
    "hm.s0.type", "hm.s1.type", "hm.s2.type", "hm.s3.type", "hm.s4.type", "hm.s5.type"
};
inline constexpr const char* variantId[slotCount] = {
    "hm.s0.var", "hm.s1.var", "hm.s2.var", "hm.s3.var", "hm.s4.var", "hm.s5.var"
};
inline constexpr const char* driveId[slotCount] = {
    "hm.s0.drive", "hm.s1.drive", "hm.s2.drive", "hm.s3.drive", "hm.s4.drive", "hm.s5.drive"
};
inline constexpr const char* mixId[slotCount] = {
    "hm.s0.mix", "hm.s1.mix", "hm.s2.mix", "hm.s3.mix", "hm.s4.mix", "hm.s5.mix"
};
inline constexpr const char* trimId[slotCount] = {
    "hm.s0.trim", "hm.s1.trim", "hm.s2.trim", "hm.s3.trim", "hm.s4.trim", "hm.s5.trim"
};
inline constexpr const char* bypassId[slotCount] = {
    "hm.s0.by", "hm.s1.by", "hm.s2.by", "hm.s3.by", "hm.s4.by", "hm.s5.by"
};
inline constexpr const char* contextId[slotCount] = {
    "hm.s0.ctx", "hm.s1.ctx", "hm.s2.ctx", "hm.s3.ctx", "hm.s4.ctx", "hm.s5.ctx"
};
inline constexpr const char* bassId[slotCount] = {
    "hm.s0.bass", "hm.s1.bass", "hm.s2.bass", "hm.s3.bass", "hm.s4.bass", "hm.s5.bass"
};
inline constexpr const char* hzId[slotCount] = {
    "hm.s0.hz", "hm.s1.hz", "hm.s2.hz", "hm.s3.hz", "hm.s4.hz", "hm.s5.hz"
};
inline constexpr const char* topId[slotCount] = {
    "hm.s0.top", "hm.s1.top", "hm.s2.top", "hm.s3.top", "hm.s4.top", "hm.s5.top"
};
inline constexpr const char* focusId[slotCount] = {
    "hm.s0.focus", "hm.s1.focus", "hm.s2.focus", "hm.s3.focus", "hm.s4.focus", "hm.s5.focus"
};
inline constexpr const char* stereoId[slotCount] = {
    "hm.s0.st", "hm.s1.st", "hm.s2.st", "hm.s3.st", "hm.s4.st", "hm.s5.st"
};

inline constexpr int typeBypass = 0;
inline constexpr int typeClip = 1;
inline constexpr int typeDiode = 2;
inline constexpr int typeTransformer = 3;
inline constexpr int typeTape = 4;
inline constexpr int typeTriode = 5;
inline constexpr int typeTransistor = 6;
inline constexpr int typeHarmonic = 7;

inline const char* typeName (int type) noexcept
{
    switch (type)
    {
        case typeClip: return "Clip";
        case typeDiode: return "Diode";
        case typeTransformer: return "Transformer";
        case typeTape: return "Tape";
        case typeTriode: return "Triode";
        case typeTransistor: return "Transistor";
        case typeHarmonic: return "Harmonic";
        default: return "Bypass";
    }
}

inline bool knownTypeName (const char* name) noexcept
{
    if (name == nullptr || name[0] == 0)
        return true;
    const char* known[] = { "Bypass", "Clip", "Diode", "Transformer", "Tape", "Triode", "Transistor", "Harmonic" };
    for (const char* item : known)
        if (std::strcmp (item, name) == 0)
            return true;
    return false;
}

inline const char* variantName (int type, int variant) noexcept
{
    switch (type)
    {
        case typeClip:
            return variant <= 0 ? "Soft knee" : variant == 1 ? "Hard clip" : "Foldback";
        case typeDiode:
            return variant <= 0 ? "Symmetric" : "Asymmetric";
        case typeTransformer:
            return variant <= 0 ? "Nickel" : "Steel";
        case typeTape:
            return variant <= 0 ? "15 ips" : variant == 1 ? "30 ips" : "7.5 ips";
        case typeTriode:
            return variant <= 0 ? "Single-ended" : "Starved";
        case typeTransistor:
            return variant <= 0 ? "BJT" : variant == 1 ? "JFET" : "MOSFET";
        case typeHarmonic:
            return variant <= 0 ? "H2" : variant == 1 ? "H3" : variant == 2 ? "H4" : "H2+H3";
        default:
            return "Off";
    }
}

inline int variantCount (int type) noexcept
{
    switch (type)
    {
        case typeClip: return 3;
        case typeDiode:
        case typeTransformer:
        case typeTriode: return 2;
        case typeTape:
        case typeTransistor: return 3;
        case typeHarmonic: return 4;
        default: return 1;
    }
}

inline const char* contextName (int type) noexcept
{
    switch (type)
    {
        case typeClip: return "Knee";
        case typeDiode: return "Memory";
        case typeTransformer: return "Bias";
        case typeTape: return "Bias";
        case typeTriode: return "Bias";
        case typeTransistor: return "Degeneration";
        case typeHarmonic: return "Weight";
        default: return "Context";
    }
}
}
