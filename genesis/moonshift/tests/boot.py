"""Check the live NTSC video output and stereo chip audio from Nuked-MD."""
import array
import ctypes as c
import hashlib
import os
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile
import time
from PIL import Image
PLAY = '--play' in sys.argv
WIDTH,HEIGHT=400,300
SIZE=WIDTH*HEIGHT*3
ROM=Path(os.environ.get('MOON_ROM','build/moonshift.bin')).resolve()
LOGO='2a4c26fc50049a37361e51b5dada3daeb64ff447e17eaa2a4826357bb7616a3a'
def controls():
    if not os.environ.get('MOON_TEST_XVFB'):
        raise SystemExit('Run make chiptest on an isolated Xvfb display')
    x=c.CDLL('libX11.so.6')
    t=c.CDLL('libXtst.so.6')
    x.XOpenDisplay.restype=c.c_void_p
    display=c.c_void_p(x.XOpenDisplay(None))
    windows=sp.check_output(['xwininfo','-root','-tree'],text=True)
    wid=re.search(r'(0x[0-9a-f]+) "Nuked MD',windows)[1]
    x.XSetInputFocus(display,int(wid,16),2,0)
    def key(name,down):
        code=x.XKeysymToKeycode(display,x.XStringToKeysym(name.encode()))
        t.XTestFakeKeyEvent(display,code,down,0)
        x.XSync(display,0)
    return key
def test(temp):
    video=Path(temp)/'video'
    audio=Path(temp)/'audio'
    env=dict(os.environ,SDL_AUDIODRIVER='dummy')
    if not PLAY:env['SDL_VIDEODRIVER']='dummy'
    args=[Path('../tools/nuked').resolve(),'-v',video,'-a',audio,ROM]
    p=sp.Popen(args,cwd=temp,env=env)
    start=time.monotonic()
    count=0
    def frame():
        nonlocal count
        while not video.exists() or video.stat().st_size<(count+1)*SIZE:
            if p.poll() is not None:raise RuntimeError('Emulator stopped')
            if time.monotonic()-start>600:raise TimeoutError('Nuked-MD')
            time.sleep(.08)
        with video.open('rb') as f:
            f.seek(count*SIZE)
            im=Image.frombytes('RGB',(WIDTH,HEIGHT),f.read(SIZE))
        count+=1
        return im.crop((39,34,359,258))
    try:
        hits=0
        while count<20:
            im=frame()
            digest=hashlib.sha256(im.crop((10,34,310,62)).tobytes()).hexdigest()
            hits=hits+1 if digest==LOGO else 0
            im.save('build/nuked.png')
            if hits>=2:break
        assert hits>=2,'Title mismatch, see build/nuked.png'
        print(f'Title logo matched twice by frame {count}',flush=True)
        for _ in range(5):frame()
        samples=array.array('h',audio.read_bytes())
        stereo=sum(l!=r for l,r in zip(samples[::2],samples[1::2]))
        assert stereo>100 and max(samples)-min(samples)>1000,'Missing stereo FM output'
        print(f'Stereo active ({stereo} different L/R samples)',flush=True)
        if PLAY:
            key=controls()
            def press(name,down,up,label):
                key(name,1)
                for _ in range(down):im=frame()
                key(name,0)
                for _ in range(up):im=frame()
                im.save('build/nuked-'+label+'.png')
                print(label,'at frame',count,flush=True)
                return im
            intro=press('Return',4,26,'intro')
            press('Return',4,26,'school')
            press('Return',4,26,'training-pause')
            press('Down',3,5,'skip-training')
            brief=press('Return',4,26,'brief')
            press('Return',3,5,'read')
            dock=press('Return',3,5,'dock')
            moved=press('z',16,1,'launch')
            hover=press('x',13,1,'hover')
            assert intro.crop((100,32,205,76)).tobytes()!=brief.crop((100,32,205,76)).tobytes()
            assert brief.crop((25,31,61,59)).tobytes()!=dock.crop((25,31,61,59)).tobytes()
            def ship_y(im):
                # The blinking rail arrows share the foil palette. Track the
                # two adjacent wide bands on the lander, clear of the rail.
                ys=[y for y in range(85,166) if sum(
                    im.getpixel((x,y))==(255,182,72) for x in range(41,59))==9]
                assert len(ys)==2 and ys[1]==ys[0]+1,'lander foil not detected'
                return ys[0]
            y0,y1,y2=map(ship_y,(dock,moved,hover))
            print('Lark gold foil Y:',y0,y1,y2,flush=True)
            assert 158<=y0<=164 and y1<y0-9 and y2<y1
            for view in (dock,moved,hover):
                assert view.crop((15,169,86,184)).tobytes()==dock.crop((15,169,86,184)).tobytes()
            print('Nuked-MD intro, radio, dock, thrust and brake passed')
    finally:
        p.kill();p.wait()
with tempfile.TemporaryDirectory() as temp:test(temp)
