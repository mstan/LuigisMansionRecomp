# Luigi’s Mansion

> [!WARNING]
> **Early preview — playtesters wanted**
>
> This game boots and appears to run well, but hasn’t been tested from start to finish.
>
> We’re sharing the source to show what [gcnllr](https://github.com/mstan/gcnllr) can do and find early playtesters. Build from source or [join RAID](https://discord.gg/Ad9BwSzctP) to request a playtest build.

![Luigi’s Mansion gameplay](docs/preview/01-exploring-the-foyer.jpg)

<a href="docs/preview/02-the-locked-door.jpg"><img src="docs/preview/02-the-locked-door.jpg" width="49%" alt="Luigi’s Mansion — the locked door"></a> <a href="docs/preview/03-looking-upstairs.jpg"><img src="docs/preview/03-looking-upstairs.jpg" width="49%" alt="Luigi’s Mansion — looking upstairs"></a>

This GameCube title uses [gcnllr](https://github.com/mstan/gcnllr)
and the shared recomp-ui launcher. It targets the original USA disc
(`GLME01`, revision 0). Select the matching disc image and GameCube IPL
in the launcher. Open Mods to change the presentation and controls.

## Playing

Fresh profiles use Fit to screen and 60 fps presentation. The game still
updates at 30 fps. Choose a fixed 16:9, 21:9 or 32:9 window inside the
display, or disable Widescreen for the original framing. Frame interpolation
offers native timing, 60 fps, 120 fps and display refresh.

For mouse aiming, select Keyboard for Player 1 in Controls and enable
Mouse + Keyboard in Mods. Click inside the game to capture the pointer.
Press Escape to release it and open sensitivity settings. You can also
adjust sensitivity, invert vertical aim and change bindings in Mods.
Flick toward the direction you want Luigi to face. He turns through the
shorter arc and slows as he lines up. Flick up to face the back of the
room. Hold the tilt binding to keep facing the
same direction while raising or lowering the beam. Inversion affects
only this tilt gesture.

| Action | Default |
| --- | --- |
| Move relative to the room camera | W A S D |
| Face a direction on screen | Mouse flick |
| Tilt the flashlight or nozzle | Hold Left Shift or middle mouse and move up or down |
| Vacuum / gentle suction | Left mouse / Left Ctrl |
| Fire element / gentle spray | Right mouse / R |
| Keep the flashlight off | Hold F, release to turn it back on |
| Interact / call Mario | E or Space |
| Inspect / map / inventory | Q / Tab / I |
| Start or pause | Enter or P |
| Confirm / back in menus | E, Space or left click / Backspace or right click |

Select a gamepad for Player 1 to return to controller play.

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

---

<p align="center">
  <sub><b>R.A.I.D. — Retro AI Development</b> · a Discord for AI-assisted retro reverse-engineering, decomp &amp; recomp</sub>
</p>

<p align="center">
  <a href="https://discord.gg/Ad9BwSzctP"><img src=".github/raid-discord.png" alt="Join the Retro AI Development (R.A.I.D.) Discord" width="200"></a>
</p>
