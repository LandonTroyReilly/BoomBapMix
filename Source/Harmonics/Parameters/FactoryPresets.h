#pragma once

#include <vector>

namespace bbh
{
struct ParamSet
{
    const char* id = nullptr;
    float value = 0.f;
};

struct PresetDef
{
    const char* name = nullptr;
    const char* description = nullptr;
    std::vector<ParamSet> values;
};

const std::vector<PresetDef>& harmonicsPresets();
}
