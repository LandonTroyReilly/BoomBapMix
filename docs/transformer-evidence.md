# Transformer evidence

No TK Audio BC1-S, BC501, or TK-lizer was connected for this build. Nothing in this plugin is a measured clone. The panel says so.

## Claim tiers

| Stage | Tier | What the code does |
| --- | --- | --- |
| TX | Manufacturer-guided | Leaky flux, a small even term, a drive-reduced high-frequency cubic, and a 30 Hz bump that shrinks as Drive rises. Level around 1 kHz is kept roughly steady. |
| +20 dB Gain | Manufacturer-guided | Linear voltage gain, about ×10 at +20 dB, placed before Sat. |
| Sat | Manufacturer-guided | Symmetric tanh. Odd harmonics until Even is engaged. |
| Even | Manufacturer-guided | Adds bias and a slow DC block only while Sat is in circuit. Ignored when Sat is off. |
| Ge | Manufacturer-guided | Asymmetric tanh plus a one-pole that softens the top. |
| Trim | Manufacturer-guided | −20…0 dB on the wet path only, before Blend. |
| Blend | Manufacturer-guided | Linear mix of the dry encoded channel and the trimmed wet path. |
| Mid/Side | Manufacturer-guided | Unitary encode and decode, `1/sqrt(2)`. Each encoded channel has its own stage enables. |
| Class A | Creative | Runs after Mid/Side decode, on the physical left and right. Amount is that channel’s Class A switch times its channel enable. |
| HF | Creative | A small high shelf-like lift, about 8.5 kHz, and only while Class A amount is above zero. |
| Input / Output | Creative | Digital trims outside the channel bypass. They stay active in Compare. |
| Compare | Creative | Input monitor. Digital trims only. |

## Routing that the tests lock

- Direct quality reports zero latency. Unity with every stage off, Gain at 0 dB, Trim at 0 dB, and Blend at 100% matches the input within a small roundoff.
- Studio reports a fixed positive latency. Changing a stage does not change that latency.
- A bypassed physical channel returns its input, including when Class A was on.
- In Mid/Side, bypassing one encoded channel restores that encoded channel before decode. It does not mix the physical input back in, because that would erase the other channel.
- Class A still colours a signal when Blend is 0%. Trim does not scale that dry side.
- State schema is 1. Unknown properties in a saved tree are written back. Broken XML is ignored.

## What is not claimed

- A match within 1% THD of any TK measurement.
- Lundahl winding data, germanium part numbers, or a captured transformer impulse.
- That Direct is the table’s Studio default. Direct is the default so an untouched preset is a true bypass.
