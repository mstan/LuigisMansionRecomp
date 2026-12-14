# Luigi's Mansion

This private GameCube title uses [gcnllr](https://github.com/mstan/gcnllr)
and the shared recomp-ui launcher. It targets the original USA disc
(`GLME01`, revision 0). Select the matching disc image and GameCube IPL
in the launcher. The game starts with original framing and native timing.

## Developer build

Initialize the submodules recursively. Use the engine's Windows build
environment and keep the work and cache directories outside this checkout.
The firmware directory contains the original `ipl.bin`, `dsp_rom.bin` and
`dsp_coef.bin`. Set the paths below to your own inputs and output directories.

```powershell
git submodule update --init --recursive
python gcnllr/tools/title.py --title title.json build --quality release --disc "$disc" --bios "$firmware" --work-root "$work" --cache "$cache" --jobs $jobs
python gcnllr/tools/title.py --title title.json package --work-root "$work" --output "$output"
```

The engine verifies the disc and boot regions against `title.json` and
generates native code from the original executable. The pinned
[lm-decomp](https://github.com/SomeJakeGuy/lm-decomp) project by SomeJakeGuy
and contributors supplies structural annotations for the USA revision
under [CC0 1.0](https://github.com/SomeJakeGuy/lm-decomp/blob/90ab2337b59ed4bf16859be4de8e1e9b92a5188d/LICENSE).
Symbol names and source ranges describe the original program. They do
not establish a matching implementation. Generated code, extracted data,
firmware, recordings and memory cards stay outside this repository.

The native firmware module covers the exception handlers installed during
boot. The shared renderer prepares known effects before gameplay using
`shaders/pipelines.json`. The initial set covers the opening, the lab,
training, the foyer and the first Parlor visit. New effects can still
compile as you play. See the engine's [graphics preparation guide](gcnllr/docs/SHADER_PREPARATION.md)
for the portable recipe format and update procedure.
