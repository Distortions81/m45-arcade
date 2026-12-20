# Moonshift verification record

## Current playtest 2998

- Flight School uses Start for pause and shows the controls immediately.
  Down alone leaves the lesson running. A 45-second pause held the ship's
  position, speed and tilt. Resume, Skip Training and Back to Guide passed.
- Dock and flight pause menus show controls on C. Host tests confirmed
  the pause selection, clock and fuel survived opening and closing the card.
- Both NTSC and PAL input runs passed in BlastEm, including the controls
  screens and the return to flight. The recorded tutorial reached the first
  briefing. Nuked-MD passed the title and stereo checks.
- Renderer checks passed for 167,714 frames, stress tests for 2.5 million
  frames, and geometry checks for all eight valleys and 21 scene palettes.

## Previous playtest 8DC0

- Flight School runs between the opening and the first mission. Host tests
  completed the lesson on all three difficulties at 50 and 60 Hz, including
  a 45-second wait, a held opening skip, retry, skip and replay from Guide.
- Right alone reached full bank and releasing it returned the ship upright.
  B with Right held the cruise angle at 10 internal units with zero vertical
  speed. B braked and C captured the first pad. No score or lives were spent.
- Both demos bypassed training. The 24-flight routes and controller limits
  remained unchanged. Renderer tests covered 167,686 frames. All 21 scene
  palette ramps and the eight valley collision profiles passed.
- BlastEm passed the NTSC and PAL input suites. A recorded BlastEm run
  completed all seven steps and reached the first mission briefing.
  Nuked-MD matched the title twice by frame 13 and confirmed stereo output.

## Previous playtest 2288

Run `make playrom test rendercheck` to build the 1 MiB ROM at
`build/moonshift-playtest.bin` and exercise the controls and renderer.

- The demo completed all 24 flights on all three difficulties at 50 and 60 Hz.
  A separate player-controlled simulation replayed each leg from the dock.
  Position, velocity, tilt, fuel and flight state matched on every frame.
- There were 160 changes of controller state per tour, including releases.
  The shortest hold was 24 frames (400 ms at 60 Hz, 480 ms at 50 Hz).
  The pilot continues to cruise for 16 frames after reaching the approach
  marker, brakes for 30 frames and holds C through touchdown.
- All tours rescued 16 people and collected eight songs without a crash.
  The renderer checked 167,074 frames, including full-height scrolling,
  alerts and menu transitions. Its peaks were 57 sprites per frame,
  16 sprites per scanline and 272 sprite pixels per scanline.
- BlastEm recorded the first rescue, including the second launch with A and Right.
  Nuked-MD matched the title twice and detected stereo output.
- This is a source playtest. The checks for older builds below are historical.
  No Moonshift build has been verified on a physical cartridge.

## Previous playtest 2642

- Controller tests at both refresh rates entered practice, finished a
  simulated rescue in each valley, checked the score boundary, replayed
  all 16 calls and switched the Night Cab on and off. The earlier radio
  preset still restores the song.
- BlastEm at 50 and 60 Hz reached the hidden tape from track 13, switched
  callers, called the cab and moved from First Light to Rime Pass in
  practice. The demonstration video starts from a fresh boot on track 01.
- The renderer test covered 123,926 frames. Palette tests read the
  generated ROM and checked 20 ramps for legal colors, increasing or
  constant summed brightness and exact recovery of the full palette.
- Nuked-MD checked the title and stereo output. The new gameplay and
  transitions have been exercised in emulation only.

## Previous playtest 75F1

The title and
pause tests and 118,806 rendered frames passed. The ROM contains 16 distinct
passenger images. A BlastEm controller recording covers the opening,
turning music down to zero, two pickups with voices and effects, restoring
music and reaching Rime Pass. The checks below apply to the archived
release. The new playtest has not been programmed onto a cartridge.

## Packaged release

M45 Arcade 03 · 16 December 2026 UTC · Genesis checksum **CBB4**

## Host and image tests

`make check` compiles the freestanding game, validates the cartridge files
and runs the following checks.

- Menu tests open all six title choices and check cursor wrapping, holding
  a direction, changing difficulty, toggling sound and leaving a submenu.
- Eight missions completed with both the demo and simulated normal controller
  input on Cadet, Pilot and Veteran. Each demo reached credits with 16 soft
  pickups, 8 stars, 0 crashes and no best-score change. A full attract run
  back to the title took 23,825 simulation steps after the opening button tap.
- Each of the three opening captions lasts seven seconds on both PAL
  and NTSC. The renderer checks all three captions and the four-second
  delay before the player and demo prompts. Both A and Start
  skip to the first briefing on a new press. The test covers both timing
  modes and checks that holding the button leaves the briefing visible.
- Idle playback stops after First Light in 3,885 frames. The deliberate
  B-button tour still runs through credits. Neither changes best scores.
- 11,880 simulated C approaches start 45 pixels above the pad with zero
  vertical speed. The cases cover each pixel across each pad, all three
  difficulties and horizontal motion at rest or cruise speed in either
  direction. All touched down safely. A centered descent from ALT 92
  took 142 frames in First Light, compared with 230 in revision 1.0.
- Tests held C for 45 seconds through each pickup at both video rates,
  confirmed all 17 speaker IDs, and checked that fuel, hazard clocks and
  evacuation time stayed fixed. The same hold at home preserved the report.
  A fresh press completed a partial line. The next press dismissed it.
  Every outer rail stopped a cruise and allowed a C landing on the nearby pad.
- A fresh thrust input during boarding can also expedite departure. A valid radio code restored track 13 after reset.
  A wrong final button kept the track locked. Renderer tests cover the
  first approach hint, soft glints and withholding the code in either demo
  or after a run with fewer than eight notes.
- Both orders of rescue shut down Night Foundry. Cinder Vein tests
  distinguish the bucket, stream and gap, check each vent limit and
  verify pause freezes the cycle. The eight ending chimes follow the
  92 BPM sequencer on both PAL and NTSC timing.
- Pilot controller replays of Cinder Vein collected the note and landed
  softly twice. Sol first took 1,483 frames for 6,951 points. Wren first
  took 1,269 frames for 7,684 points and cleared the grate at cycle 94.
- The scrolling sky pulse stayed within four pixels, paused cleanly and
  ended on impact or expiry. Across all eight maps, 193 camera positions
  and every legal sky offset, the packed planes covered the playfield.
- Fixture landings cover every final crew count from 8 through 16, the choice
  to leave or go back, tilt and speed failures, timeouts, continues, pause,
  audio toggle, the logbook, the gallery and the bonus track. The renderer
  test checks the pause cursor against each of its three choices.
- AddressSanitizer and UndefinedBehaviorSanitizer exercised 2,500,000 seeded
  mixed-input frames and 118,805 renderer frames. The observed sprite peaks
  were 57 per frame, 16 per scanline and 272 pixels per scanline.
- Packed cartridge map and tile data agree with the collision silhouettes
  in all eight missions at nine scroll offsets. This checks the floor,
  ceiling, pad surfaces and open corridor separately from gameplay.
- The static word-access guard stops at the linker’s code boundary to
  exclude literal strings. It found no suspect direct odd-address field
  instructions. That check alone cannot prove all runtime pointer alignment.
- The header, initial vectors, region, address ranges, additive checksum,
  full 4 MiB word order and SHA-256 digests matched. Corrupt payloads,
  one-bit differences in either image's erased tail, short reads and an
  all-FF read failed the negative tests as intended.

## Emulators

BlastEm 1.0.0 ran the regular 1 MiB ROM. NTSC and PAL Xvfb sessions exercised
the title, guide, difficulty change, controller display, radio, bonus preset, gallery,
opening, delayed skip prompt, mission dispatch, launch, translation, pause, mute, star log,
descent and demo. The cartridge check displayed CBB4 and PASS. The complete
NTSC demonstration was recorded through the evacuation and closing credits.
A separate unattended run returned to the title after the first mission.
The First Flight recording used scripted keyboard input on Cadet, including
a visit to the pause menu, both pickups and the handoff to Rime Pass.
The key strip below the video shows the keys sent to the emulator.

Nuked-MD revision `594ca2a494104df559a907db7c8f5602a93b2078` runs the
4 MiB high-byte-first image for the chip-level test. The script checks a
stable logo region twice, stereo audio, the opening and briefing, the gold
panel's vertical movement after A, and the pad position during braking.
The tracker identifies two wide gold bands on the lander. This excludes
flashing arrows that use the same gold on the valley boundary.
The full campaign run uses BlastEm. The Nuked-MD test covers startup and
the first flight.

## Scope

These checks validate software images and emulated behavior. They cannot
establish reliable contact in a programmer, cartridge timing or CRT overscan
on an individual console. The release files include no hardware readback.
