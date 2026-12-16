# IONWAKE

M45 Arcade 02 · Genesis / Mega Drive · One player · December 2026

The harbor lights have gone out. Fly Courier 07 through four sectors, catch the stranded crews and cut through the four mechanical guardians. Every crew you save joins the flight home. Mica is on the radio.

## Play

Open [ionwake.bin](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/ionwake.bin) in BlastEm or use `make run`. The game supports an ordinary three-button pad in port one. It uses the original 68000, VDP, YM2612 and PSG. No mapper, special controller, RAM cartridge or save battery is needed. Scores are per mode and last until reset or power off.

| Controller | BlastEm default | Action |
| --- | --- | --- |
| D-pad | Arrow keys | Fly in eight directions |
| A | A | Fast movement and automatic fire. Drones fan outward. |
| B | S | Slower precision flight. Drones concentrate fire ahead. |
| C | D | Release a pulse when the C gauge turns gold. Press again after refilling. |
| Start | Enter | Launch, pause, resume or spend a continue after losing the ship |
| Paused A / C | A / D | Exit to title / toggle sound |

On the title screen press Left or Right for a mode, A for the guide, B for an autonomous run, C for the ten-track jukebox, or Down for cartridge diagnostics. The demo uses normal movement, collision, pickups, damage and pulse rules. Press a button to leave. Demo runs cannot set a best score. In the jukebox use Left and Right for music, A and B for effects, C for mute and Start to return.

| Mode | Hull | Continues | Flight |
| --- | ---: | ---: | --- |
| Cruise | 7 | 5 | Slower incoming shots and lighter boss armor |
| Arcade | 5 | 3 | The standard campaign |
| Ace | 3 | 1 | Faster fire, aggressive formations and reinforced guardians |
| Boss Rush | 5 | 3 | Four consecutive guardians with both drones already equipped |

The upper bar shows hull, pulse energy, multiplier or demo status, rescued crews and score. The lower bar tracks sector progress, then guardian health. Focus on the bright eye. A dashed lane telegraphs danger. The dotted amber marker over an escape pod points to a rescue, worth 5,000 points, one hull point up to capacity and a full pulse. Missing a pod never blocks the ending.

Cyan cells add a drone up to two. Gold crosses repair one point. Excess pickups grant 500 points and energy. Dodging very close to a shot awards 50 points and feeds C once per shot. Defeating enemies within 110 simulation frames builds a chain. Every four raises the multiplier up to x5. Taking a hit breaks the chain, removes one drone if present and gives a brief recovery window. A continue preserves sector progress.

## Cartridge files

Use the same byte order and wiring as the working Starbreak setup. These are three encodings of the same program.

| File in build | Bytes | Intended use |
| --- | ---: | --- |
| ionwake.bin | 262,144 | Normal flat Genesis ROM |
| ionwake-m27c322-le.bin | 4,194,304 | XGecu T56 with the existing MiniPro workflow, low byte first within each word |
| ionwake-m27c322-be.bin | 4,194,304 | Full-size logical high-byte-first reference, also suitable for the emulators |

Revision 1.0 has the header checksum **955B**. The stack starts at 00FFFF00 and the entry point is 00000200. The device holds 2,097,152 words. The game occupies the first 131,072 words, with FFFF throughout the remaining capacity. The LE file is already byte-swapped. Its first four physical words are 00FF FF00 0000 0200 and the raw byte string at file offset 100 hex starts ESAG. Avoid any additional swap.

Use a separate blank M27C322. Keep the original Starbreak chip aside. Check the device ID and blank status before programming. The bundled Python tools never access USB. After building or unpacking the release bundle, run the following to verify the supplied files and then an independently saved full-chip dump.

```sh
python3 verify.py
python3 verify.py /path/to/readback.bin
```

On the console press Down at the title. Wait for READ 955B PASS, inspect the color ramps and try the controller. Start returns to the title. This test sums the declared game after the header. Use the full readback comparison for the vectors, header and erased tail as well.

## Build and validation

Keep the extracted genesis directory intact. From genesis/ionwake on Ubuntu 24.04 x86-64, install the standard host build tools, Python 3 with Pillow, SDL2 runtime, Git and curl. The local setup script downloads a cross compiler, assembler and emulators under the sibling tools directory. It needs network access and configured Ubuntu apt indexes. No proprietary SDK, ROM dump, external art, fonts or music are required to build the game.

```sh
bash setup.sh
make
make check
make run
```

Use make debug for the BlastEm debugger and make nuked to play in Nuked-MD. Its controller defaults are arrows, Z, X, C and Enter. The following graphical checks require Xvfb, xauth, xwininfo, ImageMagick import, libXtst and a Pillow build with X11 capture. The scripts use a private test display.

- `make playtest` and `make paltest` exercise the controls and menus.
- `make route` samples a complete accelerated NTSC demo through the ending. Set ION_RUSH=1 for the short course.
- `make boot` checks title pixels and stereo in headless Nuked-MD. `make chiptest` also checks Start, movement and fire. Both are software tests.
- `ION_ROM=build/ionwake-m27c322-be.bin make capture` records an NTSC demo with FFmpeg. It takes several minutes and about 1 GiB of temporary storage. Use ION_SECONDS to change the duration.
- `make manual` is optional and uses ReportLab, Pillow, IBM Plex Mono and Space Grotesk. Set PDFPY to the desired Python interpreter. The [field guide](../../docs/print/Ionwake-Field-Guide.pdf) is ready to print at actual size on US Letter paper.
- `make package` assembles the ZIP. If the field guide was rebuilt it is included alongside the source.

The NTSC game advances once per video frame. PAL uses the same simulation at 50 Hz with adjusted FM timing. Timing and apparent speed differ by region.

## Code map

- src/boot.s initializes the machine, handles pad reads and transfers tiles during blanking.
- src/game.c implements the simulation, four encounters, stage progression and demo pilot.
- src/main.c prepares sprites, HUD, scrolling, diagnostics and radio scenes.
- src/audio.c contains six FM instruments, ten original sequences and PSG cues.
- art.py draws all indexed pixel art and packs tile maps, palettes and sprite data.
- pack.py exports the program, checksum, padded word orders and SHA-256 manifest.
- tests contains standalone simulation, renderer, image and emulator tests.

Keep the compiler's strict-alignment and store-merging settings. An odd word access that works on a development PC raises an address error on the 68000.
