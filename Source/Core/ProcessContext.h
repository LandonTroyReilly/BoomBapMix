#pragma once

namespace bbm
{
struct HostClock
{
    double bpm = 90.0;
    double ppq = 0.0;
    bool hasPpq = false;
};

struct BlockMeters
{
    float gr = 0.f;
    float fluxVu = 0.f;
    float low = 0.f;
    float mid = 0.f;
    float high = 0.f;
    float reverb = 0.f;
    float delay = 0.f;
    int sidechain = 0;
};

inline int oversamplingFactorFromIndex (int index) noexcept
{
    switch (index)
    {
        case 1: return 2;
        case 2: return 4;
        case 3: return 8;
        default: return 1;
    }
}
}
