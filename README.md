**English** · [Français](README.fr.md) · [Español](README.es.md)

# Fournaise — PS4 stress test (fat, Slim, Pro)

An original homebrew that checks whether a PS4 holds up under load after a repair
(thermal paste, fan, cleaning). It loads the processor, the graphics chip and the memory
at the same time, watches the temperature, and tells you at the end whether the console
held.

![Test screen](docs/preview-test.png)

> **Project status: never run on a real console.** The code is compiled, packaged, and its
> logic is tested on a PC. The pictures on this page come from a software render on a PC,
> not from a PS4 capture. Reports from real hardware are welcome (issues).

## Download

One package per model, in [`dist/`](dist):

| Console | File | Title ID |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

All three share the same code. What changes: the ID, the title, the starting graphics load
and the size of the memory block under test (1.5 GB on Pro, 1 GB otherwise).

You need a console that can run homebrew. On a console with stock firmware the package
will not install.

## Languages

The interface is available in English, French and Spanish. It follows the console's system
language (English for any other language), and **Triangle** on the menu switches it.
The report is written in the language selected when the test starts.

## Usage

1. Plug in a USB drive (FAT32 or exFAT) to collect the report. Without one it goes to `/data/fournaise/`.
2. Start the app and choose:
   - **Up / Down**: full test, processor only, graphics chip only, memory only
   - **Left / Right**: duration (5, 15, 30 or 60 minutes)
   - **L1 / R1**: temperature stop limit
   - **Triangle**: language
   - **X**: start
3. During the test, **O** stops it. To quit the app, use the PS button.
4. The final screen shows **PASSED**, **FAILED** or **STOPPED**, the reason, and the report path.

![Menu](docs/preview-menu.png)

## What is tested

| Part | Method | Fails if |
|---|---|---|
| Processor | 8 threads (7 when the graphics chip is loaded too): integer and floating-point work compared with a reference value | a result differs |
| Memory | a block written then read back with three patterns (address, complement, pseudo-random) | a word reads back differently |
| Graphics chip | stacked full-screen translucent planes; their count adapts to stay between 25 and 33 frames/s | the graphics library reports an error |
| Temperature | read every second, plotted on screen | two readings in a row are above the limit |

The number of graphics layers held is a good point of comparison between two consoles of
the same model, or before and after a repair.

## Files written

- `fournaise/boot.log`: start-up steps. Attach it to an issue if the screen stays black or the menu says "GPU: unavailable".
- `fournaise/fournaise_<model>_<date>.txt`: one line every 10 seconds (temperature, frames/s, load, errors).
  Each line is flushed to disk right away: if the console powers off by itself, the last line gives the temperature just before.

## Known limits

- The default limit (85 °C) is a cautious starting point, not a manufacturer value. Calibrate it on a healthy console of the same model.
- The memory test is partial (1 to 1.5 GB), not the full 8 GB.
- The graphics load goes through the console's OpenGL ES library and its precompiled shaders. If it cannot start, the app falls back to a basic display: processor and memory only.
- fat and Slim cannot be told apart in software. Only Pro hardware is detected, with a warning when the package does not match.
- If the temperature cannot be read, the automatic stop does not work (the menu says so).

## Building

Requirements: clang, lld, make, Python 3 with Pillow and numpy, and the
[OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis/PS4Toolchain
make test     # logic tests on a PC
make all3     # builds dist/stresstest-fat.pkg, -slim.pkg and -pro.pkg
```

On a recent distribution the toolchain's packaging tool needs OpenSSL 1.1 and
`DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`.

### Code layout

| File | Role |
|---|---|
| `src/app.cpp` | menu, test flow, screens, verdict |
| `src/lang.cpp` | interface texts (English, French, Spanish) |
| `src/stress.cpp` | processor and memory loads with checking |
| `src/gfx.cpp` | rendering and graphics load |
| `src/swvideo.cpp` | fallback display and boot log |
| `src/canvas.cpp` | interface drawing (text, panels, graph) |
| `src/report.cpp` | report on USB or `/data` |
| `src/profile.h` | per-model settings |
| `host/` | PC tests and render preview without a console |
| `tools/` | generation of the font, the artwork and the reference value |

To replace a picture, drop a `sprite3.bin` file in `assets_override/`
(format: `FSPR`, width and height as uint32, then premultiplied RGBA pixels).

## Credits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compiling, packaging, and the `libc.prx`, `libSceFios2.prx`, `right.sprx` modules included in the packages.
- DejaVu Sans Mono Bold font, embedded in `src/font_data.h`.

This project is not affiliated with Sony Interactive Entertainment. "PlayStation" and "PS4"
are trademarks of their owner. It contains no Sony code or files and only runs a load test.
