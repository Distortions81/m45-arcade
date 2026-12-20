"""Record the same 68000 score and YM2612 driver in a test cartridge."""
import sys, time, subprocess as sp
from struct import pack_into, iter_unpack
from pathlib import Path
sys.path.insert(0,'.')
from score import songs
rom=Path('build/session.bin')
if '--header' in sys.argv:
    data=bytearray(rom.read_bytes())
    data.extend(b'\xff'*((1<<(len(data)-1).bit_length())-len(data)))
    pack_into('>I',data,0x1a4,len(data)-1)
    pack_into('>H',data,0x18e,sum(i[0] for i in iter_unpack('>H',data[512:]))&65535)
    rom.write_bytes(data)
    sys.exit()
audio=Path('build/session.raw')
lengths=[((256*900+bpm-1)//bpm)/59.92275 for _,bpm,*_ in songs]
if '--export' not in sys.argv:
    audio.unlink(missing_ok=True)
    with open('build/session.log','w') as out:
        proc=sp.Popen(['../tools/blastem64-1.0.0/blastem',rom,'640','448'],stdout=out,stderr=out)
        try:
            time.sleep(1.5)
            # Same private display and window handling as make playtest.
            exec(Path('tests/play.py').read_text().split("with open('build/blast.log'")[0],globals())
            for _ in range(4):
                warn=re.search(r'(0x[0-9a-f]+) "BlastEm Warning"',windows())
                if not warn:break
                focus(warn[1]);tap('Return');time.sleep(.35)
            target=sum(lengths)+len(songs)+7
            stop=time.monotonic()+2*target
            while not audio.exists() or audio.stat().st_size<target*48000*8:
                if time.monotonic()>stop or proc.poll()!=None:raise SystemExit('capture failed')
                time.sleep(.4)
        finally:
            proc.kill();proc.wait()

import re
from zipfile import ZipFile
from PIL import Image,ImageDraw
dest=Path('release');dest.mkdir(exist_ok=True)
folder=Path('build/album');folder.mkdir(exist_ok=True)
# Use only artwork from our own cartridge.
def layer(file,palette):
    im=Image.open("build/"+file+".png")
    mask=im.point(lambda v:255 if v else 0)
    im.putpalette([int(c)*36 for rgb in palette.split() for c in rgb]);return im.convert("RGB"),mask
title,_=layer("clean-sky","001 002 103 114 225 425 636 756 777 546 435 324 213 102 377 777")
fg,mask=layer("clean-front","000 001 112 223 335 557 667 777 410 720 752 775 037 067 741 775")
title.paste(fg,(0,0),mask)
cover=Image.new('RGB',(320,320),(0,0,36))
cover.paste(title.crop((0,0,320,184)),(0,21))
header=(Path('build')/'art.h').read_text()
font=int(header.split('#define FONT ')[1].splitlines()[0])
tiles=Path('build/art.bin').read_bytes()
d=ImageDraw.Draw(cover)
def label(msg,y,color):
    for i,c in enumerate(msg):
        start=(font+ord(c)-32)*32
        for j,byte in enumerate(tiles[start:start+32]):
            for k,px in enumerate([byte>>4,byte&15]):
                if px:d.point((160-len(msg)*4+i*8+j%4*2+k,y+j//4),color)
label('BORROWED STARS',205,(254,216,122))
label('ORIGINAL SOUNDTRACK',225,(88,221,255))
for i,h in enumerate([7,12,11,9,7,4,2,0]):
    x,y=55+30*i,280-h*2
    if i:d.line((a,b,x,y),(34,88,144))
    a,b=x,y
    d.line((x-2,y,x+2,y),(255,210,125));d.line((x,y-2,x,y+2),(255,225,165))
cover=cover.resize((960,960),Image.Resampling.NEAREST)
cover.save(folder/'Cover.png')
raw=['-f','f32le','-ar','48000','-ac','2','-i',str(audio)]
log=sp.run(['ffmpeg','-hide_banner',*raw,'-af','highpass=f=30,silencedetect=n=-55dB:d=0.4','-f','null','-'],stderr=sp.PIPE,text=True,check=True).stderr
starts=[float(n) for n in re.findall(r'silence_end: ([0-9.]+)',log)]
expected=starts[0]
playlist=[]
for j,s in enumerate(songs):
    t=min(starts,key=lambda n:abs(n-expected))
    assert abs(t-expected)<.18,(s[0],t,expected)
    seconds=lengths[j]
    expected=t+seconds+60/59.92275
    name=f'{j+1:02d} - {s[0].title()}.mp3'
    print(f'{name} at {t:.3f} seconds',flush=True)
    playlist.append(name)
    sp.run(['ffmpeg','-loglevel','error','-y','-ss',str(t-.04),*raw,
            '-i',str(folder/'Cover.png'),'-map','0:a','-map','1:v',
            '-t',str(seconds+.42),'-af','highpass=f=25,volume=1.55',
            '-c:a','libmp3lame','-b:a','224k','-c:v','copy','-disposition:v','attached_pic',
            '-metadata','title='+s[0].title(),'-metadata','album=Moonshift / Borrowed Stars',
            '-metadata','artist=M45 Arcade','-metadata','track='+str(j+1),
            '-metadata','date=2026',str(folder/name)],check=True)
(folder/'Moonshift.m3u').write_text('\n'.join(playlist)+'\n')
(folder/'Liner notes.txt').write_text(Path('MUSIC.md').read_text())
from songbook import songbook
lyric_files=songbook(folder,dest)
with ZipFile(dest/'Moonshift-Soundtrack.zip','w') as z:
    for name in playlist+lyric_files+['Moonshift.m3u','Cover.png','Liner notes.txt']:
        z.write(folder/name,'Moonshift/'+name)
