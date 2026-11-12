#pragma once

#include <vector>

namespace bbm::master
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
    std::vector<ParamSet> values;
};

const std::vector<PresetDef>& masterPresets();
}
