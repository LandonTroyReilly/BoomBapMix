#!/bin/bash
# Remove the Boom Bap effect VST3s so they can be installed again.
# Double-click this file, or run it from Terminal. Quit MPC and any other host first.
set -u

bundles=(
    "BoomBap Mix.vst3"
    "BoomBap Drum Punch.vst3"
    "BoomBap Master Spectrum.vst3"
    "BoomBap Noise.vst3"
    "BoomBap Magnetismus.vst3"
    "BoomBap Transformer.vst3"
    "BoomBap Drums.vst3"
    "BoomBap Samples.vst3"
    "BoomBap Low End.vst3"
    "BoomBap Lo-fi.vst3"
    "BoomBap Echo & Space.vst3"
    "BoomBap Loop & Performance.vst3"
    "BoomBap Sound Saturator.vst3"
    "BoomBap Lab.vst3"
    "Boom Bap Mix.vst3"
    "Boom Bap Drum Punch.vst3"
    "Boom Bap Master Spectrum.vst3"
    "Boom Bap Noise.vst3"
    "Magnetismus.vst3"
    "Transformer.vst3"
    "Sound Saturator.vst3"
    "Boom Bap Lab.vst3"
    "Boom Bap Scratch.vst3"
    "Boom Bap Bassline.vst3"
    "Boom Bap Sample Synth.vst3"
)

locations=(
    "$HOME/Library/Audio/Plug-Ins/VST3"
    "/Library/Audio/Plug-Ins/VST3"
)

echo "This removes the Boom Bap effect plugins from:"
printf '  %s\n' "${locations[@]}"
echo "It also deletes BoomBap Drum Punch, BoomBap Drums, BoomBap Loop & Performance, BoomBap Lab, BoomBap Samples, Boom Bap Scratch, Boom Bap Bassline, and Boom Bap Sample Synth."
echo "Those plugins are no longer part of this suite. Other plugins are left alone."
echo "Quit MPC before continuing."
if [[ -t 0 ]]; then
    read -r -p "Press Return to uninstall, or Ctrl-C to cancel. "
fi

removed=0
missing=0
failed=0

for dir in "${locations[@]}"; do
    if [[ ! -d "$dir" ]]; then
        echo "No plugin folder: $dir"
        continue
    fi
    for name in "${bundles[@]}"; do
        target="$dir/$name"
        if [[ ! -e "$target" ]]; then
            missing=$((missing + 1))
            continue
        fi
        if rm -rf "$target"; then
            echo "Removed $target"
            removed=$((removed + 1))
        else
            echo "Could not remove $target" >&2
            failed=$((failed + 1))
        fi
    done
done

echo "Removed $removed. Already absent: $missing. Failed: $failed."
if [[ "$failed" -ne 0 ]]; then
    echo "A system copy may need an administrator. Run this file from Terminal with sudo." >&2
    exit 1
fi
echo "Drum Punch, Drums, Loop & Performance, Lab, Samples, Scratch, Bassline, and Sample Synth stay uninstalled. Restart the host, then install the effect plugins again."
