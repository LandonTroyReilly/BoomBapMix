#!/bin/bash
# Package the arm64 Release VST3s into one selectable installer.
# Called by Scripts/build-macos.sh. Run it on a Mac after that build.
set -euo pipefail

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
build="$root/build/macos-arm64"
stage="$build/installer/payload"
pkgs="$build/installer/packages"
dist="$build/installer/distribution.xml"
out="$build/installer/LandonReillyPlugins.pkg"
install_to="/Library/Audio/Plug-Ins/VST3"

rm -rf "$stage" "$pkgs" "$dist"
mkdir -p "$stage" "$pkgs"

add_pkg() {
    local id="$1"
    local bundle="$2"
    local src="$build/$bundle"
    local payload="$stage/$id"
    if [[ ! -d "$src" ]]; then
        echo "Missing plugin bundle: $src" >&2
        exit 1
    fi
    mkdir -p "$payload"
    cp -R "$src" "$payload/"
    pkgbuild \
        --root "$payload" \
        --identifier "com.landonreilly.plugins.$id" \
        --version "1.0.0" \
        --install-location "$install_to" \
        "$pkgs/$id.pkg"
}

add_boombap() {
    local id="boombap"
    local payload="$stage/$id"
    local bundle src
    mkdir -p "$payload"
    for bundle in \
        "BoomBapDrums_artefacts/Release/VST3/BoomBap Drums.vst3" \
        "BoomBapSamples_artefacts/Release/VST3/BoomBap Samples.vst3" \
        "BoomBapLowEnd_artefacts/Release/VST3/BoomBap Low End.vst3" \
        "BoomBapLofi_artefacts/Release/VST3/BoomBap Lo-fi.vst3" \
        "BoomBapEcho_artefacts/Release/VST3/BoomBap Echo & Space.vst3" \
        "BoomBapLoop_artefacts/Release/VST3/BoomBap Loop & Performance.vst3"
    do
        src="$build/$bundle"
        if [[ ! -d "$src" ]]; then
            echo "Missing plugin bundle: $src" >&2
            exit 1
        fi
        cp -R "$src" "$payload/"
    done
    pkgbuild \
        --root "$payload" \
        --identifier "com.landonreilly.plugins.boombap" \
        --version "1.0.0" \
        --install-location "$install_to" \
        "$pkgs/$id.pkg"
}

add_pkg mix "BoomBapMix_artefacts/Release/VST3/Boom Bap Mix.vst3"
add_pkg scratch "BoomBapScratch_artefacts/Release/VST3/Boom Bap Scratch.vst3"
add_pkg drumpunch "BoomBapDrumPunch_artefacts/Release/VST3/Boom Bap Drum Punch.vst3"
add_pkg spectrum "BoomBapSpectrum_artefacts/Release/VST3/Boom Bap Master Spectrum.vst3"
add_pkg noise "BoomBapNoise_artefacts/Release/VST3/Boom Bap Noise.vst3"
add_pkg magnetismus "BoomBapMagnetismus_artefacts/Release/VST3/Magnetismus.vst3"
add_pkg bassline "BoomBapBassline_artefacts/Release/VST3/Boom Bap Bassline.vst3"
add_pkg samplesynth "BoomBapSampleSynth_artefacts/Release/VST3/Boom Bap Sample Synth.vst3"
add_boombap
add_pkg lab "BoomBapLab_artefacts/Release/VST3/Boom Bap Lab.vst3"
add_pkg saturator "SoundSaturator_artefacts/Release/VST3/Sound Saturator.vst3"

cleanup_scripts="$pkgs/cleanup-scripts"
mkdir -p "$cleanup_scripts" "$stage/cleanup"
touch "$stage/cleanup/.keep"
cat > "$cleanup_scripts/preinstall" <<'EOF'
#!/bin/bash
plugindir="/Library/Audio/Plug-Ins/VST3"
for name in \
    "Boom Bap Harmonics.vst3" \
    "Boom Bap Master.vst3" \
    "Boom Bap Sample Match.vst3"
do
    rm -rf "$plugindir/$name"
done
exit 0
EOF
chmod 755 "$cleanup_scripts/preinstall"
pkgbuild \
    --root "$stage/cleanup" \
    --scripts "$cleanup_scripts" \
    --identifier "com.landonreilly.plugins.cleanup" \
    --version "1.0.0" \
    --install-location "/private/tmp/landonreilly-plugins-cleanup" \
    "$pkgs/cleanup.pkg"

cat > "$dist" <<'EOF'
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Landon Reilly Plugins</title>
    <organization>Landon Reilly</organization>
    <domains enable_localSystem="true"/>
    <options customize="always" require-scripts="false" hostArchitectures="arm64"/>
    <choices-outline>
        <line choice="mix"/>
        <line choice="scratch"/>
        <line choice="drumpunch"/>
        <line choice="spectrum"/>
        <line choice="noise"/>
        <line choice="magnetismus"/>
        <line choice="bassline"/>
        <line choice="samplesynth"/>
        <line choice="boombap"/>
        <line choice="lab"/>
        <line choice="saturator"/>
        <line choice="cleanup"/>
    </choices-outline>
    <choice id="mix" title="Boom Bap Mix" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.mix"/>
    </choice>
    <choice id="scratch" title="Boom Bap Scratch" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.scratch"/>
    </choice>
    <choice id="drumpunch" title="Boom Bap Drum Punch" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.drumpunch"/>
    </choice>
    <choice id="spectrum" title="Boom Bap Master Spectrum" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.spectrum"/>
    </choice>
    <choice id="noise" title="Boom Bap Noise" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.noise"/>
    </choice>
    <choice id="magnetismus" title="Magnetismus" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.magnetismus"/>
    </choice>
    <choice id="bassline" title="Boom Bap Bassline" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.bassline"/>
    </choice>
    <choice id="samplesynth" title="Boom Bap Sample Synth" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.samplesynth"/>
    </choice>
    <choice id="boombap" title="Boom Bap Plugin" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.boombap"/>
    </choice>
    <choice id="lab" title="Boom Bap Lab" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.lab"/>
    </choice>
    <choice id="saturator" title="Sound Saturator" start_selected="true">
        <pkg-ref id="com.landonreilly.plugins.saturator"/>
    </choice>
    <choice id="cleanup" title="Remove retired plugins" start_selected="true" visible="false">
        <pkg-ref id="com.landonreilly.plugins.cleanup"/>
    </choice>
    <pkg-ref id="com.landonreilly.plugins.mix" version="1.0.0">mix.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.scratch" version="1.0.0">scratch.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.drumpunch" version="1.0.0">drumpunch.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.spectrum" version="1.0.0">spectrum.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.noise" version="1.0.0">noise.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.magnetismus" version="1.0.0">magnetismus.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.bassline" version="1.0.0">bassline.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.samplesynth" version="1.0.0">samplesynth.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.boombap" version="1.0.0">boombap.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.lab" version="1.0.0">lab.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.saturator" version="1.0.0">saturator.pkg</pkg-ref>
    <pkg-ref id="com.landonreilly.plugins.cleanup" version="1.0.0">cleanup.pkg</pkg-ref>
</installer-gui-script>
EOF

productbuild \
    --distribution "$dist" \
    --package-path "$pkgs" \
    "$out"

echo "Wrote $out"
