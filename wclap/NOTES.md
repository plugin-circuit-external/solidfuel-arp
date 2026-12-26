# solidArp

A WCLAP port of [solidArp](https://github.com/SolidFuel/Arp) by Solid Fuel (GPL-3.0-or-later, release v0.3.0). It is not an
official build.

Build: `scripts/build-port.sh ../solidfuel-arp` in `circuit-forge`. It needs the submodule `common`.

## What works

`check-port.sh` passes. Tried by script in the kit's test page: the three algorithms and their options, a new seed, sliders, the
About window, states with the editor open and after reopening, with the audio running and suspended.

The notes were compared with the original's, both built natively with the same JUCE and a fixed seed: five settings in 14 scenes
(without transport, stopped, playing, tempo changes, loops, jumps, states) at 44.1 to 192 kHz with blocks of 1 to 1000 samples.
They are the same but for the changes below.

As in the original, held keys are forgotten when the song starts, stops or jumps back: the host has to send them again.

## What was changed

In the engine:

- The end of a note is computed from a count of samples instead of the system's clock.
- Notes that sound are ended after a reset or a restart by the host. They kept sounding.
- Note-offs never get a negative position. That happened when the song stopped in a short block.
- Blocks of one or two samples play notes, too.
- Notes play at positions below 0, while the host counts in.
- The audio thread doesn't allocate. The random numbers are the same ones.
- Without a position from the host the plugin uses its own clock, as when the song is stopped.
- The options and the seed are `juce::Value`s that the audio thread read while the editor changed them. It gets copies in atomics
  now, and the three algorithms exist from the start.
- Unknown algorithms, directions and start positions in a damaged state are replaced.

The About window draws its own title bar, a page has none to give.

`createEditor()` returns nothing with `SOLIDARP_HEADLESS`: `module.wasm` plays and has no editor, `ui.wasm` holds a second
processor that is only edited and shown. There is no audio output, as in the original.
