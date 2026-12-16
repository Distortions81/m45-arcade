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
ROM=Path(os.environ.get('STARB_ROM','build/starbreak.bin')).resolve()
LOGO='2165562ca4becadb0ea53c062ba54df79bf8c68b1e29ce7736a7fb50a975e459'
def controls():
    if not os.environ.get('STARB_TEST_XVFB'):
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
            digest=hashlib.sha256(im.crop((0,45,320,110)).tobytes()).hexdigest()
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
            for _ in range(9):im=frame()
            im.save('build/nuked-serve.png')
            assert im.crop((110,198,210,214)).getbbox()
            key('Right',1)
            for _ in range(7):moved=frame()
            key('Right',0)
            key('z',1)
            for _ in range(3):frame()
            key('z',0)
            for _ in range(8):launched=frame()
            launched.save('build/nuked-launch.png')
            # The score and block field should persist while the bat moves
            # and the instruction panel vanishes on launch.
            top=(20,8,195,20)
            assert im.crop(top).tobytes()==launched.crop(top).tobytes()
            def bat(im):
                pts=[x for x in range(16,304) if im.getpixel((x,203))[0]>190]
                assert len(pts)>=4
                return sum(pts)//len(pts)
            print('Bat X:',bat(im),bat(moved),bat(launched))
            assert bat(moved)>bat(im)+4
            assert im.crop((32,120,288,168)).tobytes()!=launched.crop((32,120,288,168)).tobytes()
            print('Nuked-MD start, move, and launch passed')
    finally:
        p.kill();p.wait()
with tempfile.TemporaryDirectory() as temp:test(temp)
