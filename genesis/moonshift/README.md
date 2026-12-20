# Moonshift

M45 Arcade 03 · Genesis / Mega Drive · One player · December 2026 · Revision 1.2

The train bridge has folded into Shackleton Rift. The night shift is waiting
along the line. Take Lark 03 down into eight lunar valleys, pick up the two
people at each station and get back to the evacuation ship Lantern. Mica,
the harbor operator from Ionwake, is on the radio.

## First flight

Plug a three-button controller into port one. Press Left to select Cadet,
then Start. Each opening caption stays up for seven seconds. Tap A or Start
to skip the opening.

**Flight School.** Mica walks you through a practice crossing. The ship
waits between moves. Press **Start** to pause and see the controls.
Press Start again or B to resume. To skip, choose Skip Training and
press Start. After landing, press A to repeat or Start to fly. To train
again later, choose Guide at the title and press C.

Try Right alone and let go. The nose banks, then straightens. Now hold
**B + Right**. The ship holds a steady tilt and height as it flies across.
Release Right and keep B held to brake. Switch to C over the gold pad
and hold it through touchdown. In the valley, gravity and momentum keep
acting between moves.

**On the pad or in flight**, press **Start**, then **C** to check the
controls. B goes back to the pause menu. Press B again to resume.

Use Up and Down to select Start Game, Guide, Demo, Radio, Art or Test.
Left and Right change difficulty on Start Game and move across the
other choices. Confirm with Start or A. Leave Start Game highlighted
to see First Light after 20 seconds. Choose Demo for the entire story,
including the ending. B on Start Game also starts the tour.
A fresh button press leaves the demo.

Watch the gold button above the demo ship. On First Light, lift with A,
switch to B to hover, then add Right while keeping B held. Let go of
Right to brake over the pad and switch to C for touchdown. The bottom
line shows each hold and what it does. A dash means the pilot is coasting
with all buttons released.

The demo pilot holds each button and direction combination for at least
24 frames, including releases. Watch the second launch for a manual bank
with A and Right. For a steady, shallow cruise, hold B and a direction.

| Controller | What happens |
| --- | --- |
| A or Up | Lift. Hold to climb in the direction of the nose. |
| Left / Right | Bank. Release to rotate upright. Momentum stays with you. |
| B | Brake and hover. Add Left or Right to cruise. Back in menus. |
| C | Release the D-pad and hold C over a pad through touchdown. |
| Start | Confirm a choice, pause or advance a finished line. |
| Up / Down while paused | Choose Resume Flight, Star Log, Music or End Flight. Start confirms. |
| C in the pause menu | View controls. B or C returns to the menu. |
| Left / Right in Star Log | Choose a valley. A or C plays its recovered note. B returns. |

**Music.** Press Start and then Down twice. Left lowers the music volume,
Right raises it, and B returns to flight. At zero, voices and effects still
play. C in the radio room switches the music off or restores the previous level.

**First pickup.** Mica introduces the two crew members at each stop. During radio dialogue, A or
Start reveals the whole line. Press again to act. Start leaves the Lark
on its pad after the briefing. Hold A for about a third of a second to
lift, then hold B and Right to cruise. Over the gold pad, release the
D-pad and **hold C to land**. Watch for C LAND beneath the ship. Gold
glints in the brackets signal a soft approach. Every pad refills the tank.

**In flight.** The valley scrolls to the bottom of the screen. Watch the ship
for the landing cue. The lower edge shows brief notices for recovered songs,
low fuel, or a dangerous approach. The fuel gauge stays red until you refuel.
During the final evacuation the countdown takes the score’s place in flight.

**Boarding.** The miner walks to the hatch, then their portrait and message
appear. The portrait shows their face, name and job. Read at your own pace. The evacuation clock and hazards stop during
boarding. A or Up lifts off, Start dismisses the card and leaves you parked.
Pressing thrust during the walk can hurry the departure. Holding C never
advances the message.

**Going home.** Striped rails and inward chevrons mark the ends of a valley.
They stop sideways movement. After pad two, head left to the blue H.
If one seat is empty, choose Go Back for One or Leave Now and press Start.
With both miners home, wait for them to walk off and read Mica’s reply.
Start or A advances the report. On the last flight, Start confirms departure.

## Difficulty and scoring

| Mode | Spare craft | Fuel | Final window at 60 Hz |
| --- | ---: | ---: | ---: |
| Cadet | 6 | 2,400 | 60 seconds |
| Pilot | 4 | 2,010 | 40 seconds |
| Veteran | 2 | 1,700 | 29 seconds |

B and C use three units of fuel per frame, A uses two. The last mission's
clock starts at your first pickup and runs during flight and while docked.
After a crash, read the advice and press Start to spend a spare and retry. A timeout sends
you back to the beginning of that valley. It undoes that valley’s pickup
points but keeps any note you collected. With no spare left, Start retries
the current mission with three spares and a fresh score. Scores, mute state
and the bonus song live in work RAM until the console resets or loses power.

Pickups earn 1,000 each. An especially slow, level approach earns another
500. Stars are worth 800. At home, add the fuel remaining on approach and
500 for one passenger or 2,500 for both. 1CC marks a run without continues.

## Two crossings to watch

In Night Foundry, pass under the drill. Once both workers punch out, the
machines stop. In Cinder Vein, lifting off with your first passenger starts
the ladle. Wait for the stream to stop and fly below the hot bucket. Leave
room to climb past the vent. The gap is widest on Cadet. Try picking up
Wren first and see if you can beat the pour on the return flight.

## Borrowed Stars

The miners used to sing on the train. Each valley kept one note. Recover
all eight gold stars and finish a run to hear the whole song and unlock
track 13. Wait a few seconds at the credits and write down the radio
code. After a reset, enter it in Mica’s radio to get the song back.
Each star sends a ripple through the sky. The log builds a tiny poem. See [the liner notes](MUSIC.md)
and [unofficial lyric sheets](lyrics/). The cartridge music is instrumental.

Select Guide for instructions or Art for the three-game gallery. In Radio,
Left and Right change songs, A chimes, C toggles mute and B exits.

## A note in the case

Let the cartridge test finish and look below the controller display.
There’s a second clue in the opening scene. Try tuning the radio to the
time of the accident. [Mica’s folded note](NIGHT-SHIFT.txt) has hints
first, then the answers. The practice selector lets you revisit any
valley without changing the campaign high score or unlocking its ending.

## Cartridge

The standard big-endian ROM is 1 MiB. The linear 4 MiB M27C322 images
represent the same words followed by erased space. The BE image stores
the high byte first, LE stores the low byte first. The T56 setup used for
Starbreak and Ionwake takes LE without a second swap. Check the board
and programmer's byte convention before writing. No mapper or save RAM
is required. No command in this project programs a chip or prints a label.

At the title, choose Test for the ROM checksum, color ramps and controller
display. Wait for **PASS**. The Genesis checks the declared payload after
the header. For an independent comparison of the header and the unused
tail as well, save a full programmer readback and run
`python3 verify.py /path/to/readback.bin`. It accepts either byte order.

## Build and reproduce

On Ubuntu 24.04 x86-64, use GNU Make, GCC, Python 3, Pillow, curl, Git,
the SDL2 runtime and configured apt package indexes. The build uses
GCC 13 for m68k and GNU binutils. The recorded art build used Pillow 12.2.0.
The setup scripts keep their tools under `genesis/tools`.

```sh
cd genesis/moonshift
bash setup.sh
make -j2
make check
make run
```

For day-to-day changes, `make playrom` writes the standalone
`build/moonshift-playtest.bin` without updating the cartridge images or
release folder. Use `make test` or `make rendercheck` for focused checks.

Run `make playtest` and `make paltest` for controller input and frame checks.
Use `make idletest` for the short unattended reel.
Use `MOON_ROM=build/moonshift-m27c322-be.bin make chiptest` for Nuked-MD.
Those targets require Xvfb, xauth, xwininfo, XTest and ImageMagick.
Use `make capture` then `python3 tests/preview.py` for video. `make album`
records each cue from a dedicated playback ROM with the same FM driver.
Both recording targets also require FFmpeg and several minutes.

`make label` generates the monochrome D11 label and write-in radio slip. `make manual` needs
ReportLab plus Space Grotesk and IBM Plex Mono under
`/usr/share/fonts/truetype`. Set PDFPY to an interpreter with those
Python packages if needed. `make leadsheets` also needs pypdf and
LilyPond 2.24. Set LILYPOND to the executable if it is outside PATH.
The same bars in score.py generate both the lead sheets and the cartridge.
`make package` includes the guide and music book when present. See [tests and limitations](TESTS.md).

## Source map

- `src/boot.s` initializes the hardware and implements three-button input.
- `src/game.c` handles flight, collisions, rescue state and the demo pilot.
- `src/main.c` builds sprite lists, scrolling planes, portraits and instruments.
- `world.py` provides both the contact profiles and the rocky silhouettes.
- `art.py` packs pixel art and two earlier M45 gameplay stills from `assets/`.
- `score.py` and `src/audio.c` pair cue sheets with live FM and PSG synthesis.
- `scorebook.py` engraves the melodies and pairs them with two-bar lyric cues.
- `songbook.py` times the optional lyric sheets against each phrase.

Made by Distortions81 and OpenAI Codex. For everyone who keeps a light on
for the last shift.
