# Starbreak verification

Release checksum **4785**. The SHA-256 manifest in build identifies the exact three images.

- The host test completed a five-sector run and the Sun Crown in 6,197 frames, with 68 catches, 18 pickups and 72,425 points.
- The demo cleared Arcade and Rush at 50 Hz and 60 Hz. The seeded stress test ran 1,245,331 active play frames under AddressSanitizer and UndefinedBehaviorSanitizer.
- BlastEm 1.0.0 passed the NTSC and PAL menu, pad, serve, launch and pause checks. Both displayed 4785 PASS. A recorded NTSC demo of the 4 MiB high-byte-first image reached ALL CLEAR with 72,425 points.
- Nuked-MD revision 594ca2a booted the 4 MiB high-byte-first image using its built-in dummy TMSS. Two consecutive logo crops matched the reference. The stereo samples differed between channels. Start, Right, and A produced a serve, paddle motion and a launched ball.
- The programmer images contain exactly 2,097,152 words. The verification tool matched both encodings including the FF tail and caught a deliberately changed byte in each test copy.
- A rebuild of the extracted archive using the same local toolchain reproduced all three SHA-256 hashes.

After these software checks, Starbreak was programmed onto an M27C322 and verified. It ran on a physical Genesis connected to a [Samsung CRT](../../docs/images/starbreak-crt.jpg).
