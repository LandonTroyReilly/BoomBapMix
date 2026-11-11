#pragma once

#include <vector>

namespace bbm
{
struct ParamSet
{
    const char* id;
    float value;
};

struct PresetDef
{
    const char* name;
    const char* description;
    int mode;
    std::vector<ParamSet> values;
};

const std::vector<PresetDef>& factoryPresets();
int countPresetsForMode (int mode);
}
