<div align="center">

# 🔥 Fournaise

**PS4 stress test for checking a console after a repair** · fat · Slim · Pro

[**English**](README.md) · [Français](README.fr.md) · [Español](README.es.md)

![PlayStation 4](https://img.shields.io/badge/PlayStation_4-fat_Slim_Pro-003791?style=for-the-badge&logo=playstation&logoColor=white)
![Tested on PS4 Slim](https://img.shields.io/badge/tested_on-PS4_Slim-2ea44f?style=for-the-badge)
![GoldHEN](https://img.shields.io/badge/homebrew-GoldHEN-ffb000?style=for-the-badge)

![tech stack](https://skillicons.dev/icons?i=c,cpp,py)

</div>

An original homebrew that checks whether a PS4 holds up under load after a repair
(thermal paste, fan, cleaning). It loads the processor, the graphics chip and the memory
at the same time, checks every result, watches the temperature, and tells you at the end
whether the console held.

![Test screen](docs/preview-test.png)

> **Project status: confirmed on a PS4 Slim (firmware 14.02, GoldHEN).** A full 15-minute test
> passed with no error on the processor, the graphics chip or the memory. The temperature was
> read through GoldHEN and peaked at 82 °C with a stable plateau. The fat and Pro packages share
> the same code but have not been run on those models yet. The pictures on this page are drawn
> on a PC with sample values. Reports from any model are welcome (issues).

## Download

One package per model, in [`dist/`](dist):

| Console | File | Title ID |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

All three share the same code and adapt to the console by themselves. What changes: the ID,
the title and the model shown on screen. A warning appears when a Pro package runs on another
model, or the reverse.

You need a console that can run homebrew. On a console with stock firmware the package
will not install. If an older version is installed, delete it first.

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
   - **Square**: diagnostics (sensors, start-up log)
   - **X**: start
3. During the test, **O** stops it. To quit the app, use the PS button.
4. The final screen shows the verdict, the reason, and the report path.

| Verdict | Meaning |
|---|---|
| **PASSED** | full duration held, no error, temperature under the limit |
| **PARTIAL** | no error, but something could not be tested; the screen says what |
| **FAILED** | wrong result, chip that stopped answering, or temperature at the limit |
| **STOPPED** | stopped by hand, no error up to that point |

![Menu](docs/preview-menu.png)

## What is tested

| Part | Method | Fails if |
|---|---|---|
| Processor | one thread per core left to apps (6 or 7): integer and floating-point work compared with a reference value | a result differs |
| Memory | up to 4 GB written then read back with three patterns (address, complement, pseudo-random) | a word reads back differently |
| Graphics chip | batches of calculations that fill every compute unit, each result compared with the one the processor finds | a result differs, or the chip gives no answer for 5 seconds |
| Temperature | read every second, plotted on screen | two readings in a row reach the limit |

The graphics speed (GFLOPS) is a good point of comparison between two consoles of the same
model, or before and after a repair. The theoretical peak is about 1,840 on fat and Slim,
4,200 on Pro.

## Reading the temperature

The system can refuse to give the temperature to an ordinary app. In that case Fournaise asks
GoldHEN for extended rights, through the call documented in its
[plugin SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), and only uses them to read the
sensors. Without a reading, the automatic stop does not work (the menu says so) and the
verdict is **PARTIAL** at best, except for the memory test alone.

## Files written

- `fournaise/boot.log`: start-up steps, also shown on the diagnostics screen. Attach it, or a photo of that screen, to an issue.
- `fournaise/fournaise_<model>_<date>.txt`: one line every 10 seconds (temperature, graphics speed, errors).
  Each line is flushed to disk right away: if the console powers off by itself, the last line gives the temperature just before.

## Known limits

- The default limit (85 °C) is a cautious starting point, not a manufacturer value. Calibrate it on a healthy console of the same model.
- The memory test covers what the system leaves to an app (up to 4 GB), not the full 8 GB.
- The graphics load tests the compute units, not the parts that draw pictures or decode video.
- fat and Slim cannot be told apart in software. Only Pro hardware is detected.

## Building

Requirements: clang, lld, llvm (for `llvm-mc`), make, Python 3 with Pillow and numpy, and the
[OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis/PS4Toolchain
make test     # tests on a PC, with a simulated graphics chip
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
| `src/gpu.cpp` | graphics load: calibration, checking, speed |
| `src/burn.s` | the program run by the graphics chip |
| `src/gpudrv_ps4.cpp` | hands the batches to the graphics driver |
| `src/platform_ps4.cpp` | sensors, rights, cores, memory blocks |
| `src/video_ps4.cpp` | screen output |
| `src/canvas.cpp` | interface drawing (text, panels, graph) |
| `src/report.cpp`, `src/bootlog.cpp` | report and start-up log |
| `src/profile.h` | per-model settings |
| `host/` | PC tests, with a graphics chip that can be made to fail, and the README pictures |
| `tools/` | generation of the font, the icon, the reference value and the graphics program |

## Credits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compiling, packaging, and the `libc.prx`, `libSceFios2.prx`, `right.sprx` modules included in the packages.
- DejaVu Sans Mono Bold font, embedded in `src/font_data.h`.

This project is not affiliated with Sony Interactive Entertainment. "PlayStation" and "PS4"
are trademarks of their owner. It contains no Sony code or files and only runs a load test.
