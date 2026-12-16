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
ROM=Path(os.environ.get('ION_ROM','build/ionwake.bin')).resolve()
LOGO='2b54a2cd2b550e3d8e82c296f44a1dbb1bf9d3e79508fb8f97aab7f3e86b09bb'
def controls():
    if not os.environ.get('ION_TEST_XVFB'):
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
            digest=hashlib.sha256(im.crop((0,24,320,71)).tobytes()).hexdigest()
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
            key('Return',1)
            for _ in range(3):frame()
            key('Return',0)
            for _ in range(14):im=frame()
            im.save('build/nuked-launch.png')
            assert im.crop((110,198,210,214)).getbbox()
            key('Up',1)
            for _ in range(9):moved=frame()
            key('Up',0)
            key('z',1)
            for _ in range(3):frame()
            key('z',0)
            for _ in range(4):launched=frame()
            moved.save('build/nuked-move.png')
            launched.save('build/nuked-fire.png')
            top=(20,8,195,20)
            assert im.crop(top).tobytes()==launched.crop(top).tobytes()
            def ship_y(im):
                ys=[y for y in range(44,138) for x in range(34,62)
                    if im.getpixel((x,y))[0]>195 and im.getpixel((x,y))[2]<60]
                assert len(ys)>3, 'ship not detected'
                return sum(ys)//len(ys)
            print('Courier Y',ship_y(im),ship_y(moved),ship_y(launched),flush=True)
            assert ship_y(moved)<ship_y(im)-8
            y=ship_y(launched)
            assert any(launched.getpixel((x,j))[0]<70 and launched.getpixel((x,j))[1]>170
                       and launched.getpixel((x,j))[2]>190
                       for x in range(78,180) for j in range(y-5,y+6)), 'no pulse bolt'
            print('Nuked-MD start, move and fire passed')
    finally:
        p.kill();p.wait()
with tempfile.TemporaryDirectory() as temp:test(temp)
