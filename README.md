# M45 Arcade

[![Moonshift — Lark 03 takes off above a lunar settlement under a ringed planet](docs/images/moonshift.png)](genesis/moonshift/)

## [Moonshift](genesis/moonshift/) · Sega Genesis / Mega Drive

**The last train never came.** The rail bridge has collapsed into Shackleton Rift, and sixteen people are waiting for a ride home. You fly Lark 03, a ferry with two seats. Mica talks you through the first crossing. The next seven valleys are yours.

**[Download Moonshift ROM](https://github.com/Distortions81/m45-arcade/releases/download/v1.2.2/moonshift.bin)** · [Field guide](https://github.com/Distortions81/m45-arcade/releases/download/v1.2.2/Moonshift-Field-Guide.pdf) · [Build from source](#build-and-play-moonshift) · [Flight controls](genesis/moonshift/#first-flight) · [Music](genesis/moonshift/MUSIC.md) · [Unofficial lyrics](genesis/moonshift/lyrics/) · [Test results](genesis/moonshift/TESTS.md)

| First Light · The crossing | Nell · First passenger |
| --- | --- |
| ![Lark 03 lifts off, collects a gold star and lands beside Nell](docs/images/moonshift-crossing.gif) | ![Nell boards the ferry and tells the pilot “My tea is still hot.”](docs/images/moonshift-nell.png) |

The night shift used to sing on the train. Each valley holds one gold star and one note of their song. Collect all eight and finish the rescue to hear **Borrowed Stars**.

### Your first flight

Choose **Cadet** with Left and press **Start** for Flight School. To watch the demo instead, press **B** on Start Game.

- **Lift** with A. Hold **B + Left** or **B + Right** to cruise at a steady height.
- **Brake** by releasing the direction while holding B. Hold **C** over a gold pad to land. Bring your passengers back to the blue **H**.
- **Check the controls** with Start during training, or Start then C during a mission.

## Also in the arcade

Starbreak and Ionwake are available as 256 KiB ROMs. All three games use a three-button controller and include a demo, an FM soundtrack and a cartridge test.

| 01 · Starbreak | 02 · Ionwake |
| --- | --- |
| [![Starbreak title](docs/images/starbreak-title.png)](genesis/starbreak/) | [![Ionwake title](docs/images/ionwake-title.png)](genesis/ionwake/) |
| Catch the ball, line up a trick shot and break the gold stars in five sectors. The Sun Crown is waiting. | Fly Courier 07 through four sectors. Relight the beacons and bring the stranded crews home. |
| ![The paddle and gold star targets over Jade Twin](docs/images/starbreak-play.png) | ![Courier 07 facing Mariner above the ice field](docs/images/ionwake-play.png) |
| [Download ROM](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/starbreak.bin) · [Controls](genesis/starbreak/) · [Gameplay video](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/Starbreak.mp4) | [Download ROM](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/ionwake.bin) · [Flight manual](docs/print/Ionwake-Field-Guide.pdf) · [48-second preview](https://github.com/Distortions81/m45-arcade/releases/download/v1.0.0/Ionwake.mp4) |

Open a ROM in [BlastEm](https://www.retrodev.com/blastem/) or copy it to a compatible flash cartridge. In Starbreak and Ionwake, press **Start** to play, **A** for the guide, **B** for a demo or **Down** for the cartridge check.

- **Starbreak** · Move with Left and Right. Launch with A. Hold B to catch the ball, tap Up or Down to adjust the angle and release B to fire.
- **Ionwake** · Move with the D-pad. Hold A for fast flight or B for focused fire. Tap C when the meter turns gold to release a pulse. Each rescued crew joins the final flyover.

[Starbreak and Ionwake downloads and checksums](https://github.com/Distortions81/m45-arcade/releases/tag/v1.0.0) include standalone source bundles, both EPROM byte orders, gameplay recordings and print files. Use the ordinary ROMs above for emulation.

## Build and play Moonshift

For an emulator or flash cartridge, download **moonshift.bin** (1 MiB) from [Moonshift v1.2.2](https://github.com/Distortions81/m45-arcade/releases/tag/v1.2.2). The release also includes the source bundle, EPROM images, labels and checksums.

The commands below build the game, run its controller and rendering tests, then launch it in BlastEm.

The game code is freestanding C and Motorola 68000 assembly. Python and Pillow draw the original pixel art, then pack tiles and palettes into each ROM. The FM sequences and PSG cues are in each game's `src/audio.c`. No commercial ROMs or SDKs are required.

On Ubuntu 24.04 x86-64, start with Git, curl, make, GCC, Python 3, Pillow, the SDL2 runtime and configured apt indexes. The setup scripts download tools into the shared `genesis/tools` directory.

```sh
git clone https://github.com/Distortions81/m45-arcade.git
cd m45-arcade
bash genesis/moonshift/setup.sh
make -C genesis/moonshift playrom test rendercheck
genesis/tools/blastem64-1.0.0/blastem genesis/moonshift/build/moonshift-playtest.bin
```

To play on a compatible flash cartridge, copy `genesis/moonshift/build/moonshift-playtest.bin` to the cartridge. The released ROM was verified in emulators. Choose **Test** on the title screen and look for **2998 / PASS**.

### Build Starbreak and Ionwake

From the same repository root, run the commands for either game.

```sh
bash genesis/starbreak/setup.sh
make -C genesis/starbreak verify stress
make -C genesis/starbreak run

bash genesis/ionwake/setup.sh
make -C genesis/ionwake check
make -C genesis/ionwake run
```

See the [Starbreak tests](genesis/starbreak/TESTS.md) and [Ionwake tests](genesis/ionwake/TESTS.md) for the host simulations, BlastEm checks and Nuked-MD tests.

## From a one-hour challenge to two cartridges

Distortions81 and OpenAI Codex made the first two games in two one-hour challenges. The first brief was wide open. Make something fun that would fit on an M27C322 and run on a real Genesis. Starbreak earned a permanent spot on the first chip after a playtest on a Samsung CRT.

The next chip went to a side-scrolling shooter. Ionwake kept the startup code and build tools, then added scrolling landscapes, mechanical guardians and Mica, the harbor radio operator. The little gaps in the lettering on the second chip came from the thermal label printer.

| Starbreak on a CRT | Starbreak cartridge | Ionwake cartridge |
| --- | --- | --- |
| [![Starbreak title on a Samsung CRT](docs/images/starbreak-crt.jpg)](docs/images/starbreak-crt.jpg) | [![Starbreak EPROM on a Genesis board](docs/images/starbreak-cart.jpg)](docs/images/starbreak-cart.jpg) | [![Ionwake EPROM with the printed wordmark](docs/images/ionwake-cart.jpg)](docs/images/ionwake-cart.jpg) |

## Physical copies

Starbreak and Ionwake use a linear cartridge with no save RAM. The release includes 4 MiB M27C322 images in high-byte-first and low-byte-first order. Choose one to match the programmer and board wiring. The tested T56 and MiniPro setup used the **LE** image with no further swap.

| Cartridge | Expected on-console checksum | Image hashes |
| --- | --- | --- |
| Starbreak | `4785` | [SHA-256](genesis/starbreak/SHA256SUMS) |
| Ionwake | `955B` | [SHA-256](genesis/ionwake/SHA256SUMS) |

Press Down at the title screen and wait for **PASS**. The console checks the game payload. Each game's `verify.py` can also compare a full programmer readback, including the header and erased tail.

The [print folder](docs/print/) contains the Ionwake field guide and monochrome artwork for a 40 mm thermal label. The guide includes cut-out chip labels, cartridge artwork and a scale check.
