# UI census

Shared drawing lives in `Source/UI/Theme.h`, `Source/UI/Chassis.h`, and `Source/UI/LookAndFeel.cpp`. Paper is `#F8EDCF`. Ink is `#24304A`. Coral is the accent that older call sites knew as copper. Lemon, turquoise, cobalt, plum, and grass are the remaining inks. Warning red is `#C62828` and is not used as decoration.

Knobs, buttons, combo boxes, popups, tooltips, scrollbars, and the focus ring go through `BoomLookAndFeel`. There is no stock combo popup.

## Effects

| Product | Panel | Honest about its controls |
| --- | --- | --- |
| Transformer | New bench. Two channels, path caption, meters, stepped drive detents. | Every stage is its own control. Stepped is optional. |
| Boom Bap Mix | Existing layout, paper chassis, update badge. | Full control set. |
| Drum Punch | Existing hero punch knob, redrawn. | One musical control plus the trims that were already there. |
| Master Spectrum | Existing analyzer, paper chrome, badge. | Display plus the controls it already had. |
| Noise | Existing four layers, paper chrome, badge. | Full control set. |
| Magnetismus | Existing dynamics panel, paper chrome, badge. | Full control set. |
| Drums, Samples, Low End, Lo-fi, Echo, Loop | Shared suite editor, paper look, badge. | Full control set. |
| Sound Saturator | Existing chain, paper and ink colours, illustrated knobs, badge. | Full control set. |
| Boom Bap Lab | Existing repair surface, ink on a light card, badge. | Full control set. |

One-knob products were not given a fake second row of parameters.

## Update badge

Every shipped effect shows the same badge. It starts a check on a worker thread, never from `processBlock`. Download opens the exact release asset URL in the browser. The plugin does not install anything.
