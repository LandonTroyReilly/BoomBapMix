#include "Parameters/FactoryPresets.h"

#include "Parameters/ParameterIds.h"

namespace
{
using bbh::PresetDef;

void setSlot (PresetDef& preset, int slot, int type, int variant, float drive, float mix)
{
    preset.values.push_back ({ bbh::typeId[slot], (float) type });
    preset.values.push_back ({ bbh::variantId[slot], (float) variant });
    preset.values.push_back ({ bbh::driveId[slot], drive });
    preset.values.push_back ({ bbh::mixId[slot], mix });
}

void setBass (PresetDef& preset, int slot, int mode, float hz)
{
    preset.values.push_back ({ bbh::bassId[slot], (float) mode });
    preset.values.push_back ({ bbh::hzId[slot], hz });
}

void setTop (PresetDef& preset, int slot, float amount)
{
    preset.values.push_back ({ bbh::topId[slot], amount });
}

void setFocus (PresetDef& preset, int slot, int mode)
{
    preset.values.push_back ({ bbh::focusId[slot], (float) mode });
}
}

namespace bbh
{
const std::vector<PresetDef>& harmonicsPresets()
{
    static const std::vector<PresetDef> presets = []
    {
        std::vector<PresetDef> bank;
        bank.push_back ({ "Empty Rack", "Unity gain. No stages. Synthetic models, not measured hardware.", {} });

        {
            PresetDef preset { "Rounded & Fat", "Nickel transformer then 15 ips tape. Protect under 65 Hz. Light top shelf. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 1.5f, 65.f);
            setBass (preset, 0, 2, 65.f);
            setTop (preset, 0, 12.5f);
            setSlot (preset, 1, typeTape, 0, 1.5f, 55.f);
            setBass (preset, 1, 2, 65.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Knock", "Steel transformer into a soft clip. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 1, 3.f, 65.f);
            setSlot (preset, 1, typeClip, 0, 1.5f, 40.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Snare Paper", "BJT into 15 ips tape, with a little top round. Synthetic.", {} };
            setSlot (preset, 0, typeTransistor, 0, 3.f, 50.f);
            setSlot (preset, 1, typeTape, 0, 2.f, 45.f);
            setTop (preset, 1, 18.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Break Glue", "Nickel into 15 ips tape. Protect under 60 Hz. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 1.5f, 55.f);
            setBass (preset, 0, 2, 60.f);
            setSlot (preset, 1, typeTape, 0, 2.f, 55.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Hat Tamer", "30 ips tape on the high band, with a shelf. Synthetic.", {} };
            setSlot (preset, 0, typeTape, 1, 2.f, 55.f);
            setFocus (preset, 0, 3);
            setTop (preset, 0, 15.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Parallel Crush", "Asymmetric diode at a low mix into 7.5 ips tape. Protect under 85 Hz. Synthetic.", {} };
            setSlot (preset, 0, typeDiode, 1, 7.f, 22.f);
            setBass (preset, 0, 2, 85.f);
            setSlot (preset, 1, typeTape, 2, 2.f, 35.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "45 Hz Stays", "Triode above the fundamental. Protect under 65 Hz. Synthetic.", {} };
            setSlot (preset, 0, typeTriode, 0, 3.f, 40.f);
            setBass (preset, 0, 2, 65.f);
            setFocus (preset, 0, 2);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Small Speaker", "H2 and H3 above 90 Hz, then a JFET. Dry sub stays put. Synthetic.", {} };
            setSlot (preset, 0, typeHarmonic, 3, 4.f, 25.f);
            setBass (preset, 0, 2, 90.f);
            setSlot (preset, 1, typeTransistor, 1, 1.f, 40.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Soul Velvet", "Nickel, triode, then 15 ips tape, with top round. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 1.5f, 60.f);
            setSlot (preset, 1, typeTriode, 0, 2.f, 55.f);
            setSlot (preset, 2, typeTape, 0, 1.f, 45.f);
            setTop (preset, 2, 18.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Centre Weight", "Nickel into a triode. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 1.f, 55.f);
            setSlot (preset, 1, typeTriode, 0, 1.5f, 40.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Low-Key Glue", "Nickel into 30 ips tape. Protect under 65 Hz. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 0.75f, 60.f);
            setBass (preset, 0, 2, 65.f);
            setSlot (preset, 1, typeTape, 1, 0.75f, 45.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Final Touch", "Nickel and a soft clip at a low mix. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 0, 0.5f, 50.f);
            setSlot (preset, 1, typeClip, 0, 0.5f, 25.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Order Test A", "Steel then triode, same drives as Order Test B. Synthetic.", {} };
            setSlot (preset, 0, typeTransformer, 1, 3.f, 70.f);
            setSlot (preset, 1, typeTriode, 0, 2.f, 70.f);
            bank.push_back (std::move (preset));
        }
        {
            PresetDef preset { "Order Test B", "Triode then steel, same drives as Order Test A. Synthetic.", {} };
            setSlot (preset, 0, typeTriode, 0, 2.f, 70.f);
            setSlot (preset, 1, typeTransformer, 1, 3.f, 70.f);
            bank.push_back (std::move (preset));
        }
        return bank;
    }();
    return presets;
}
}
