# DSP design

Stereo in, optional stereo sidechain, stereo out. `processBlock` runs the selected mode only. A short crossfade covers a mode change. The dry path is delayed by the oversampler latency of the active quality setting, so wet/dry stays aligned and the reported delay stays stable for that quality. Quality Off reports zero latency.

No heap allocation, locks, or logging run on the audio thread. Preset recall and A/B happen on the message thread.

## Shared stages

Biquads are RBJ TDF-II. Drum and sample splits use Linkwitz–Riley 4th-order crossovers. The default split points are about 140 Hz and 2.5 kHz and the user can move them. A linked VCA compressor uses a high-passed detector, a soft knee, and a readable gain-reduction meter.

Saturation is four different transfers: tape with a short memory, an asymmetric transformer, a stronger odd-harmonic tube/console curve, and a parallel atan crush. Drive at zero returns the input. Nonlinear blocks sit inside JUCE oversampling at 2x or 4x. 8x is the offline quality choice. Sampler aliasing, reverb, and delay stay at the host rate so their character is not filtered away by the oversampler.

The sampler colour module is hold-and-reconstruct with a bit depth and a reconstruction low-pass. Warm and Dusty are different rate and reconstruction settings. Mix at zero, or mode Off, is a bypass.

## Magnetic Dynamics

Drum and Sample each own a Magnetic Dynamics stage. It is a linked VCA plus a flux rounder plus one output transformer. Ten timing steps run from Fast 1 (about 7 ms attack / 11 ms release) to Slow 10 (about 1.3 s / 4.5 s). The steps between those ends are an even log spacing. They are not published hardware times.

Flux windows are Eisen (40 ms), Kobalt (12 ms), and Nickel (4 ms). Intensity 0 leaves that rounder at unity. The transformer engages when makeup drives the stage. Drum routing is Replace Glue, Flux Only, or Stack Advanced. Flux Only keeps the rounder and skips the magnetic VCA.

## Sample

Bass Role is Separate Bass, Sample Has Bass, or Full. Full is the default and does not high-pass a full program. Tilt, body, and presence are ordinary EQ. Wow, flutter, and vinyl noise are opt-in. Vinyl noise uses a fixed xorshift seed so an offline render repeats.

Space is dry-first. Six feedback-delay-network reverbs (Crate Room, Rack Plate, Early Reflection, Dark Chamber, Gated, Spring) plus a causal Reverse Bloom envelope. Bloom does not read future audio. Six delays (Tape Head, Multi-Head, Rack Digital, Slap, Ping-Pong, Dub) filter inside the loop and cap feedback. Sync uses the host tempo and falls back when the host has no BPM. A 16-step rhythm mask can sit in front of the sends.

## Bass

Bass is an effect on the incoming audio. The source selector picks a starting low-pass cap. It does not detect an instrument. Harmonic weight, an envelope shaper, and a mono-low band follow. The kick duck stays at unity, and the editor can show NO SIDECHAIN CONNECTED, until the aux bus actually carries signal.

## Macros

Macros add a deterministic offset on top of the advanced controls inside `process`. They do not write the advanced parameters back into the value tree every block.
