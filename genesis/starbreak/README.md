# Starbreak

A one-player arcade game for Sega Genesis and Mega Drive. Break the gold stars
in five sectors, then defeat the Sun Crown. The other bricks are optional.
The cartridge needs no save memory, mapper or external assets.

## Quick start

Open [starbreak.bin](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/starbreak.bin) in BlastEm or use
`make run` from this directory. Choose **Arcade** or **Rush** with Left/Right
and press Start. You can also press B to watch a complete demonstration.

| Title screen | Genesis pad | BlastEm default |
| --- | --- | --- |
| Start selected mode | Start | Enter |
| Switch mode | Left / Right | Left / Right |
| Flight manual | A | A |
| Demonstration | B | S |
| Sound on/off | C | D |
| Cartridge check | Down | Down |

During a demo, Start begins a new game. Other buttons return to the title.
After 30 seconds of inactivity the title starts a demo automatically.
Demo points never change your best score.

| In flight | Genesis pad | BlastEm default |
| --- | --- | --- |
| Move paddle | Left / Right | Left / Right |
| Set angle while carrying the ball | Tap Up / Down | Tap Up / Down |
| Launch | A or C | A or D |
| Catch a returning ball | Hold B as it touches the paddle | Hold S |
| Fire a caught ball | Release B | Release S |
| Pause or resume | Start | Enter |
| Toggle sound while paused | C | D |
| Return to title while paused | A + B | A + S |

**Trick shot.** Hold B as a ball returns. Move underneath a gold star. Tap Up
or Down until the dotted line is vertical, then release B. For a faster return,
let the ball bounce normally. The contact point and paddle speed set its angle.

## Modes and scoring

* Arcade begins with four lives. A cleared sector grants another life, up to six.
* Rush begins with 120 seconds. Clear a sector for 20 more. Losing your last
  active ball costs three seconds. Serving and aiming use the clock. Pausing
  stops it. At victory each remaining second earns 50 points.
* Both modes have five sectors and a boss. Top scores are independent and
  stay in RAM until reset or power-off. Each stage keeps its broken bricks
  when you lose a ball.
* Successive breaks score 50 points times the chain, up to 9x. A star adds
  500 more. A return from the paddle resets the chain. Steel takes two hits.
* Catch a capsule for 250 points. **W** widens the paddle for ten seconds.
  **3** splits the ball into up to three. **F** grants six seconds of fire
  that pierces bricks. The paddle can hold one ball at a time.
* Five hits defeat the Sun Crown. Aim for its center to score 2,000 per hit
  instead of 1,000. The small stars above the Crown show its remaining health.

## M27C322 cartridge

The two programmer files contain the same 256 KiB game, padded to 4 MiB
with FF. Use **one** file at offset zero. These instructions assume a
linear 2M x 16 board with standard data wiring. Select the device that
matches the chip and follow its socket diagram. Check chip ID and blank
status first. Stop on any ID or contact error. Do not enable another swap
if using the pre-swapped image.

| How the programmer assembles each 16-bit word | File with byte swap off |
| --- | --- |
| First byte becomes bits 15–8 | [High byte first](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/starbreak-m27c322-be.bin) |
| First byte becomes bits 7–0 | [Low byte first](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/starbreak-m27c322-le.bin) |

Before writing, check the buffer in **word view**. Word addresses 0000–0003
must read `00FF FF00 0000 0200`. Words 0080–0081 must read `5345 4741`
(SEGA). Byte offsets are twice the word addresses. If the preview is wrong,
resolve the ordering before programming. Verify after writing and save a raw
4 MiB readback. Check it against this release with the included tool.

```sh
python3 verify.py /path/to/readback.bin
```

The tool detects either byte order, compares every byte, and reports the
first mismatch. It does not communicate with the programmer. A matching
file confirms the readback contents in that order. Board wiring and socket
orientation must still be correct.

**On the console**, press Down on the title screen. Cart Check sums the
16-bit words from byte 0200 through the declared ROM end. It shows the
header and measured checksum, 4785 for this release. Wait for PASS.
The check excludes the header and the unused EPROM padding. The screen
also shows PAL/NTSC, color ramps and live pad input. Left/Right cycles
eight music tracks. A and B audition effects, C mutes, Start exits.
Use an opaque label over the EPROM window after verification.

## Development

The code targets the base 68000. The build uses an Ubuntu 24.04 x86-64 host,
Python 3 with Pillow, make 4.3+, gcc, pkg-config, curl, git, apt-get,
dpkg-deb and the SDL2 runtime. From the unpacked genesis/starbreak directory,
`bash setup.sh` prepares local tools in ../tools. No system install is needed
if the prerequisites are present. The emulator and compiler are downloaded
separately from the release archive.

| Command | Purpose |
| --- | --- |
| `make` | Generate art, assemble, compile, link, and pack |
| `make run` / `make debug` | Launch BlastEm 1.0.0 or its debugger |
| `make test` | Run controller-driven host campaign and state tests |
| `make stress` | Run both demo modes at 50/60 Hz and fuzz collisions with ASan/UBSan |
| `make verify` | Validate header, checksum, images, hashes and host playthrough |
| `make boot` | Check Nuked-MD title pixels and stereo samples headlessly |
| `make nuked` | Interactive Nuked-MD. Arrows, Z/X/C and Enter |
| `make chiptest` | Exercise Start, movement and launch in Nuked-MD on private Xvfb |
| `make playtest` | Capture BlastEm menus, controller input, pause and play in Xvfb |
| `make paltest` | Repeat the controller and display checks in European mode |
| `make capture` | Record the automatic demo with audio using FFmpeg and Xvfb |
| `make package` | Build a portable source and ROM archive |

Graphical tests also need Xvfb, xauth, libXtst, xwininfo, and ImageMagick.
Video capture uses Pillow XCB and FFmpeg with libx264. Tests run in a
dedicated display. Nuked-MD uses its built-in dummy TMSS and is very slow.

The renderer uses two 64x32 planes at C000/E000, sprites at F000 and line
scroll at FC00. The 68000 owns the sound bus and sequences six FM channels,
PSG sound effects and noise percussion. The simulation runs one step per
displayed frame. The PAL game moves more slowly. Time bonuses and the
countdown use the detected refresh rate.

Start with [game.c](src/game.c) for level layouts and movement,
[main.c](src/main.c) for the VDP and cartridge check,
[audio.c](src/audio.c) for the FM patches and sequencer,
[boot.s](src/boot.s) for startup and controller reads, and
[art.py](art.py) for the original pixel art and tile maps. The build
assembles artwork directly into ROM. No commercial game data is required.
