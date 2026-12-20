"""Perform Moonshift's cue sheets at build time.

The marks after a note give its length in sixteenths. A slash phrases a
breath, ! accents an attack, ~ connects without another attack and a dot
shortens the gate. A bar containing fewer than 16 pulses leaves air for
the answering part. No samples, MIDI files or synthesizer libraries.
"""
import re
from pathlib import Path

# Each song has a four-bar call, an altered answer, a bridge and a reprise.
# Cues have their own bass, counter-voice and drum vocabulary.
songs=[]
def song(title,bpm,band,chords,call,answer,bridge,returning):
    songs.append((title,bpm,band,chords.split(),call,answer,bridge,returning))
# Night Shift   "I'll KEEP a LIGHT ON / un-til DAWN."
# The minor-sixth chord underneath the question never quite comes home.
song('NIGHT SHIFT',96,'night',
'Am7 F9 C G Am7 F9 Dm7 G F9 Em7 Dm7 Am7 F9 G C G',
'G4:2 C5:5! B4:1 A4:3 G4:5~ | /2 E4:2 D4:2 C4:7 | E4:3 G4:1 C5:6 B4:2 A4:2 | G4:8~',
'/2 E4:2 D4:2 F4:6 G4:2 | A4:6! G4:2 D4:6',
'A4:6 C5:2 E5:5~ D5:2 | B4:7 G4:1 E4:4 | F4:3 A4:3 G4:2 D4:6 | E4:10~',
'E4:3 G4:1 C5:8! B4:2 | G4:6 D4:4 /4 G3:2')
# First Light   "Two boots, two seats / race you to the canteen."
song('TWO FOOTPRINTS',132,'skip',
'C G Am F C G Dm7 G F G Em7 Am F G C C',
'E4:3. G4:3. /2 E5:3! D5:3. | /2 B4:1 A4:1 G4:3 D4:1 E4:2 G4:4 | A4:3. C5:3. /2 E5:4 C5:2 | A4:4~ G4:2 F4:4',
'D5:3. C5:3. /2 A4:4 F4:2 | G4:5 D4:1 E4:2 G4:4!',
'C5:6 A4:2 G4:2 F4:2 A4:2 | B4:5~ /1 G4:2 B4:3 D5:3 | E5:4 G5:2 E5:2 B4:4 | C5:7~ /3 A4:2 G4:2',
'C5:3. G4:3. /2 E4:3. D4:3. | C4:8! /4 G3:2 B3:2')
# Rime Pass   "Wait for the kettle / wait for the sigh."
song('SILENT RIDGE',83,'snow',
'Dm9 Bb F C Dm9 Bb Gm7 A Bb C Dm9 Am Gm7 C F A',
'A4:6! G4:2 F4:2 E4:2 D4:3 | F4:6~ /4 A4:3 | C5:5 D5:1 C5:2 A4:6 | G4:10~',
'F4:4 A4:2 G4:6 D4:2 | E4:7 /3 C#4:3',
'F4:8 D4:2 F4:3 | G4:6 E4:4 /2 G4:2 | A4:3 D5:3 E5:2 F5:7~ | E5:5~ /3 C5:2 A4:3',
'C5:4 A4:2 G4:2 F4:6 | E4:8 /4 C#4:3')
# Glass Forest   "Tap tap. Hear that? / tap back!"
song('PERIDOT',145,'glass',
'Em7 A Em7 Bm7 Em7 A C B D A C B Em7 A C B',
'E5:2. G5:2. /4 F#5:3. D5:2. | /6 C#5:2 E5:4! | B4:2. E5:2. /4 G5:3. A5:2. | /3 F#5:2 D5:1 B4:4',
'G5:2. E5:2. /4 C5:2. G4:3 | /4 F#4:2 B4:5!',
'D5:5 F#5:2 A5:4 /1 F#5:2 | E5:5 C#5:3 A4:4 | G4:3 C5:3 E5:3 G5:3 | F#5:5 D#5:1 B4:4',
'E5:2. G5:2. /2 E5:2 C5:2 G4:4 | B4:3. /3 D#5:2 F#5:3.')
# Night Foundry   "Clock out! / no one stays for the whistle."
song('LOST FREQUENCY',122,'steel',
'Cm Ab Eb Bb Cm Ab Fm G Ab Bb Gm Cm Cm Ab G G',
'C4:3! G4:2. /5 Eb4:2. G4:2. | /2 C5:3 Bb4:1 Ab4:2 Eb4:2 C4:2 Eb4:2 | G4:4! Bb4:4 /2 G4:2 | F4:5~ D4:1 Bb3:4',
'Ab4:3. G4:3. F4:2 C4:3 | D4:3. /3 G3:5!',
'Ab4:4 C5:4 Eb5:6 | D5:9~ /3 Bb4:2 | G4:4 D5:4 Bb4:2 G4:2 | Eb4:8 C4:4',
'G4:3. B4:3. /2 D5:4 | G4:3! /5 G3:2. B3:2.')
# Blue Chasm   "Who dropped the sky / into the well?"
song('BENEATH THE ICE',74,'deep',
'Fm9 Db Ab Eb Fm9 Db Bbm7 C Db Eb Cm Fm Db Ab Bbm C',
'C5:6 Ab4:2 G4:2 F4:6~ | /4 Eb4:2 F4:2 Ab4:7~ | Eb5:6 C5:2 Bb4:6~ | G4:9',
'F4:6 Db4:2 C4:4 | G4:10~',
'Ab4:3 C5:3 Db5:6~ /2 C5:2 | Bb4:9 G4:3 | Eb4:4 G4:4 C5:6 | F5:7~ Eb5:2 C5:3',
'F4:3 Ab4:3 Db5:8~ | C5:10~ /4 G4:1')
# Cinder Vein   "Heavy boots / light feet / DON'T look down."
song('CINDERS',158,'metal',
'Em Em C D Em Em Am B C Am D B Em C D B',
'E4:2. E4:2. B4:4! /4 G4:2. | /2 B4:2! E5:3. /3 B4:3 | C5:5! G4:1 E4:4 | /4 D4:2 A4:3. F#4:2.',
'A4:4 C5:3 E5:4 | /2 D#5:3. B4:3. F#4:4',
'G4:3 E5:3 G5:6! E5:2 | A4:4 C5:2 E5:6 | F#5:4! D5:2 A4:6 | B4:8 /4 B3:2 D#4:2',
'F#5:4 D5:4 A4:3 F#4:3 | B4:3! /5 B3:3.')
# Fault Line   "Can you still hear me? / answer, answer."
song('RESONANCE',136,'wire',
'Bm7 G D A Bm7 G Em7 F# G A Bm7 F# G A Bm7 F#',
'B4:3 F#4:1 B4:3 C#5:1 D5:6 | /2 G4:2 B4:2 /3 G4:2 B4:2 | A4:4 D5:3 F#5:6 | E5:7~ C#5:2 A4:2',
'E4:4 G4:3 B4:6 | A#4:6~ /3 F#4:3.',
'G4:6! D5:6~ | C#5:3 E5:3 C#5:2 A4:5 | B4:5 D5:2 F#5:6 | C#5:6 A#4:4',
'B4:3. /1 D5:3. /1 F#5:5 | C#5:2 A#4:4 /4 F#4:2 A#4:2')
# Last Window   "Count them in / count them in / leave no empty light."
song('LAST WINDOW',150,'brass',
'Am G F E Am G Dm E F G C E Am F Dm E',
'A4:2! C5:2 E5:4 /2 A4:2 C5:2 | D5:6! /2 G4:2 B4:2 D5:2 | C5:3 A4:1 F4:3 A4:1 C5:7 | B4:8~ /4 E4:3',
'D5:3 C5:1 A4:3 F4:1 D4:6 | E4:6 G#4:3 B4:3',
'C5:5 F5:3 E5:4 C5:2 | D5:6 B4:2 G4:6 | E4:4 G4:2 C5:4 E5:4 | G#4:6 B4:2 E5:6',
'F5:4! E5:2 D5:4 A4:4 | B4:3 G#4:3 E4:6')
# Opening   "The last train / never came."
song('SEVERED LINE',69,'loss',
'Am9 Em F Em Am9 Em F E Dm7 Am G E F Em Dm E',
'E4:3 A4:5 B4:7~ | /6 G4:2 E4:4 | F4:4 A4:2 C5:9 | B4:9~',
'A4:4 C5:3 A4:7 | G#4:8',
'D4:4 F4:3 A4:6 | C5:6~ /4 A4:2 | B4:8 G4:4 | E4:9',
'D4:4 F4:2 A4:6 | G#4:7 E4:4')
# Evacuation   the call compressed into the last four seconds.
song('ALL ENGINES',168,'run',
'Am F C G Am F Dm E F G Am E F G C E',
'G4:2 C5:4! B4:2 A4:2 G4:4 | E4:2 D4:2 C4:6 /2 G4:2 B4:2 | C5:3 E5:3 G5:6 | D5:4 B4:2 G4:6',
'D5:2 F5:4! E5:2 D5:4 A4:4 | B4:3 E5:3 G#5:4',
'A4:3 C5:3 F5:7 | G5:3! D5:3 B4:4 | C5:3 E5:3 A5:6 | G#5:5~ E5:3 B4:6',
'G4:2 C5:4 B4:2 A4:2 G4:4 | G#4:6 E4:4')
# The Ending   "I can see the porch light / through the port of this old ship."
song('PORCH LIGHT',92,'waltz',
'C F9 Am G C F9 Dm G F9 Em7 Dm7 G C F9 G C',
'E4:3 G4:1 C5:6 B4:2 G4:2 | A4:8~ /2 C5:2 A4:2 | E4:3 G4:1 A4:2 C5:2 E5:6 | D5:7~ B4:1 G4:4',
'D4:3 F4:1 A4:3 C5:1 D5:6 | G4:9',
'A4:5 C5:1 E5:7 | G5:4 E5:2 B4:6 | F4:4 A4:4 D5:6 | B4:7~ G4:5',
'B4:4 D5:4 G4:5 | C5:12!')
# The constellation resolves the title's hanging phrase.
song('BORROWED STARS',108,'choir',
'C F9 C G C F9 G C F9 G Am Em F9 G C C',
'G4:2 C5:5! B4:1 A4:3 G4:5~ | E4:3 D4:3 C4:8 | G4:2 C5:5 E5:1 D5:3 C5:4 | B4:8 G4:4',
'D5:3 B4:3 G4:4 D4:2 | C4:10~',
'A4:3 C5:3 F5:5 E5:1 C5:2 | B4:4 D5:2 G5:5 D5:2 | E5:6 C5:2 A4:6 | B4:7 G4:5',
'E4:4 D4:4 C4:6! | C5:12~')

def phrases(song):
    """The same written bars feed the cartridge and the printed parts."""
    _,_,band,_,call,answer,bridge,returning=song
    split=lambda s:[b.strip() for b in s.split('|')]
    opening=split(call)
    bars=opening+opening[:2]+split(answer)+split(bridge)+opening[:2]+split(returning)
    assert len(bars)==16
    if band=='wire':
        # The line breaks. The second G-B never comes back this time.
        bars[13]='/2 G4:2 B4:2'
    return bars

def midi(note):
    n,acc,octave=re.fullmatch('([A-G])([#b]?)([0-9])',note).groups()
    return 12*(int(octave)+1)+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[n]+{'#':1,'b':-1,'':0}[acc]

def voice(phrase):
    for bar in phrase.split('|'):
        events=[(0,0)]*16
        at=0
        for syllable in bar.split():
            name,duration,art=re.fullmatch(r'([A-G][#b]?[0-9]:|/)([0-9]+)([!.~]?)',syllable).groups()
            count=int(duration)
            if name!='/':
                gate=max(1,count//2 if art=='.' else count-1 if count>3 and art!='~' else count)
                events[at]=(midi(name[:-1]),gate+{'!':16,'.':32,'~':64,'':0}[art])
            at+=count
        assert at<=16,(at,bar)
        yield events

# Voices 0-9: round bass, pick bass, glass, reed, brass, warm pad,
# electric piano, wire, organ and flute. Bass rhythm uses r for root,
# f for fifth and o for octave. * and + are accented and quiet kicks,
# s and x are snare and hat. The melody gets its own stereo answer.
bands={
 'night':((0,2,3,5,5),'r.....f.r...o...','*...x...+...x...', [2,6,9,12,14],[0,10]),
 'skip': ((1,4,6,6,5),'r..o..f.r..o..f.','*.x.s.x.*.+.s.x.', [3,6,11,14],[2,6,10,14]),
 'snow': ((0,6,9,5,5),'r.......f.......','*.......x.......', [6,10,12,14],[0]),
 'glass':((1,6,2,8,6),'r..o..f...o..f..','*.x.s.+.*.x.s..x', [4,7,11,13,15],[2,10,14]),
 'steel':((1,7,4,8,4),'r..r..o.r.f.o.r.','*..+s.x.*.x.s.++', [4,6,9,14],[0,3,7,10,14]),
 'deep': ((0,2,3,5,9),'r.........f.....','*.......s.......', [3,9,12],[0]),
 'metal':((1,4,7,7,8),'r.r.rr..r.r.or..','*.x.s..+*.+.s.x.', [3,7,10,14],[0,2,6,8,12]),
 'wire': ((0,7,9,6,6),'r..f..o.r..f.o..','*.x.s.x.*..+s.+.', [1,3,7,9,11,15],[2,6,10,14]),
 'brass':((1,3,4,4,8),'r..o..f.r.r..o..','*.x.s.+.*.x.s.x.', [4,8,10,14],[0,6,8,14]),
 'loss': ((0,2,9,5,5),'r...............','................', [6,14],[0]),
 'run':  ((1,7,4,4,5),'r.r.ofr.r.r.off.','*.+.s.x.*.+.s.+.', [1,5,9,13],[0,3,6,8,10,14]),
 'waltz':((0,2,6,5,9),'r.....f...o.....','*.....x...+...x.', [3,6,10,12],[0,8]),
 'choir':((0,6,3,5,4),'r...f...o...f...','*...x...+...x...', [3,6,9,12,14],[0,6,10])}
def compose(song):
    title,bpm,band,chords,call,answer,bridge,returning=song
    patches,bass,drums,reply,pads=bands[band]
    assert len(bass)==len(drums)==len(chords)==16,(title,len(bass),len(drums))
    melody=list(voice('|'.join(phrases(song))))
    assert len(melody)==16
    data=[]
    for bar,chord in enumerate(chords):
        letter,color=re.fullmatch(r'([A-G][#b]?)(m?[79]?)',chord).groups()
        root=midi(letter+'2')
        if root>44:root-=12
        third=3 if color.startswith('m') else 4
        shade=10 if 'm7' in color else 14 if '9' in color else 12
        tones=[0,third,7,shade,12+third,19]
        breathe=0
        for at,(note,gate) in enumerate(melody[bar]):
            if note:breathe=gate&15
            drumsign=drums[at]
            low=bass[at]
            if bar%4==3 and at>=12 and band not in ('loss','deep','snow'):
                if at in (12,14,15):drumsign='s' if at==12 else '+'
                if at==14:low='f'
            punch=0 if low=='.' else root+{'o':12,'r':0,'f':7}[low]
            bell=0
            if at in reply:
                turn=(reply.index(at)+(bar&1)*2)%5
                interval=tones[([2,4,3,1,0] if bar in (3,7,11,15) else [0,2,3,4,2])[turn]]
                bell=root+24+interval
                if band=='deep':bell-=12
            hit=at in pads
            # Middle section breathes. End the fourth phrase with everyone
            # except the soloist resting for half a bar.
            if 8<=bar<12 and band not in ('run','brass'):
                hit=at==0
                if at%4==2 and not breathe:bell=root+24+tones[at//4+1]
                if at in [6,10,14]:punch=0
            if band=='wire' and bar==13 and at>=8:
                punch=bell=hit=0;drumsign='.'
            if bar==15 and at>=8 and band in ('choir','waltz','night','snow'):
                punch=bell=hit=0;drumsign='.'
            padgate=13 if len(pads)==1 or 8<=bar<12 else 6 if len(pads)==2 else 2
            # Eighth-note pickups on slower tracks get a gentler attack.
            frame=[punch,(5 if band in ('deep','snow','night','loss') else 2)+(16 if not at else 0),
                   bell,2+(48 if breathe else 0),note,gate,
                   root+12+third if hit else 0,padgate+32,
                   root+12+(shade if shade!=12 else 7) if hit else 0,padgate+32,
                   {'*':2,'+':1,'.':0,'x':3,'s':4}[drumsign]]
            assert all(33<=n<=96 or not n for n in frame[:10:2])
            data.append(frame)
            breathe=max(0,breathe-1)
    return data

def export():
    fmt=lambda a:'{'+','.join(map(str,a))+'}'
    target=Path('build/score.h')
    with target.open('w') as out:
        assert songs[11][:2]==('PORCH LIGHT',92)
        print('static const char *const titles[] __attribute__((unused))={'+','.join('"'+s[0]+'"' for s in songs)+'};',file=out)
        print('static const u8 tempos[TRACKS]='+fmt([s[1] for s in songs])+';',file=out)
        print('static const u8 bands[TRACKS][5]='+fmt([fmt(bands[s[2]][0]) for s in songs])+';',file=out)
        print('static const u8 score[TRACKS][256][11]={',file=out)
        for s in songs:
            print('/*',s[0],'*/\n{',file=out)
            for event in compose(s):print(fmt(event)+',',file=out)
            print('},',file=out)
        print('};',file=out)
        print('static const u16 fnum[192]='+fmt([round(541*2**(i/192)) for i in range(192)])+';',file=out)
    Path('build/titles.h').write_text('#define TITLES {'+','.join('"'+s[0]+'"' for s in songs)+'}\n')
if __name__=='__main__':export()
