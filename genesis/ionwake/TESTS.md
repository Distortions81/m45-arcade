# Ionwake 1.0 verification record

Built 16 December 2026 UTC. Genesis header checksum **955B**, program 262,144 bytes. The SHA-256 manifest under build identifies all three cartridge files.

## Physical EPROM

The new ST M27C322 in the XGecu T56 returned ID 0x20003400 and passed the blank test. MiniPro 0.7.2 used the M27C322@DIP42 profile on T56 firmware 0x148. MiniPro warns this T56 support is experimental. The programmer wrote the first 262,144 bytes of the low-byte-first image and reported Verification OK. Its file length warning is expected for a partial write. The rest of the device remained erased.

A separate, full 4,194,304-byte USB read matched every byte of ionwake-m27c322-le.bin, including the unused space. The SHA-256 of that independent read was `c0c362f41f8eb1dc50cf9153312b3d2a1d92f7f4af03f388b724996cb9200aa0`. Converting it back to big-endian words reproduced ionwake-m27c322-be.bin byte for byte. Only this new device was programmed. The separate Starbreak release hashes still match.

This is a verified programmer readback. A playtest on the owner's console and CRT is a separate test.

## Simulation and renderer

GCC 13 for m68k built the freestanding 68000 program. The scripted demos use the same game_step as manual play. The following counts exclude transitions that disable the display to load a new map.

| Mode | Simulation frames | Points | Rescues | Continues |
| --- | ---: | ---: | ---: | ---: |
| Cruise | 16,868 | 344,150 | 4 | 0 |
| Arcade | 17,279 | 353,100 | 4 | 0 |
| Ace | 18,099 | 328,250 | 4 | 0 |
| Boss Rush | 4,339 | 33,850 | 0 | 0 |

All four defeated all guardians and reached the ending. Separate tests exercise loss, continue, game over, pause, pickups, grazing, pulse, controls, score retention and demo exit. A seeded AddressSanitizer and UndefinedBehaviorSanitizer run passed 2,400,000 mixed-input steps.

The host renderer exercised the sprite list builder across the demos and additional mixed input. Observed peaks were 50 sprites per frame, 20 per line and 312 sprite pixels per line. No sampled frame exceeded the H40 limits. This sampling cannot exhaust every possible controller sequence.

An early 68000 address error on pulse activation was fixed by disabling store merging. The final binary also passes a static check for suspect odd field accesses. The image test rejects deliberate checksum corruption, one-bit mutations in game and unused space in either byte order, a blank chip and a short dump.

## Emulator checks

BlastEm 1.0.0 ran the high-byte-first padded ROM from launch to the four-crew ending in Arcade. The final score matched the host simulation. The reconstructed readback passed the NTSC and PAL title, menus, movement, firing, pause, mute, pulse and demo checks. The title screen's Down diagnostic reads the cartridge header and independently recomputes the checksum on the 68000.

Nuked-MD revision 594ca2a uses its built-in dummy TMSS. The NTSC boot test compares the title logo on consecutive frames and measures both FM channels. The extended test injects Start, Up and A to check the flight scene, vertical displacement and projectile output.

The chip readback booted in Nuked-MD. The logo matched twice by frame 9, stereo audio was present, the courier moved from Y 113 to Y 77 and the first shot was visible. BlastEm also completed Boss Rush from the readback, matching the ending twice. The NTSC and PAL cartridge screens each showed 955B PASS.

An extracted copy was rebuilt in a temporary directory using the same compiler and Pillow. The program and both padded images reproduced byte for byte. The separate preview and full-flight MP4s were decoded end to end with FFmpeg.
