"""Run only inside a disposable Xvfb display. Send X11 keys to BlastEm."""
import ctypes as c
from pathlib import Path
import subprocess as sp
import os,re,time
from PIL import Image,ImageChops
if not os.environ.get('ION_TEST_XVFB') or not os.environ['DISPLAY'].startswith(':'):
    raise SystemExit("Use make playtest on a private Xvfb display")
x=c.CDLL('libX11.so.6')
t=c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=c.c_void_p
d=c.c_void_p(x.XOpenDisplay(None))
def key(name,down):
    t.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,x.XStringToKeysym(name.encode())),down,0)
    x.XSync(d,0)
def tap(name):
    key(name,1);time.sleep(.07);key(name,0);time.sleep(.06)
pal=os.environ.get('ION_PAL')
def shot(name):
    if pal:name='pal-'+name
    sp.run(['import','-window','root','-crop','640x448+80+76','build/'+name+'.png'],check=True)
def windows():
    return sp.check_output(['xwininfo','-root','-tree'],text=True)
def focus(num):
    x.XSetInputFocus(d,int(num,16),2,0)
    x.XSync(d,0)
with open('build/blast.log','w') as out:
    p=sp.Popen(['../tools/blastem64-1.0.0/blastem',*(['-r','E'] if pal else []),os.environ.get('ION_ROM','build/ionwake.bin'),'640','448'],stdout=out,stderr=out)
    try:
        time.sleep(1.5)
        for _ in range(4):
            tree=windows()
            warn=re.search(r'(0x[0-9a-f]+) "BlastEm Warning"',tree)
            if not warn:break
            focus(warn[1]);tap('Return');time.sleep(.25)
        print(windows())
        focus(re.search(r'(0x[0-9a-f]+) ".*?".*\("blastem"',windows())[1])
        time.sleep(.9)
        shot('title')
        if os.environ.get('ION_ROUTE'):
            from route import route
            route(tap,p)
            raise SystemExit
        if os.environ.get('ION_CAPTURE'):
            from capture import capture
            capture(tap)
            raise SystemExit
        tap('Down');time.sleep(5.6 if pal else 4.8);shot('check')
        key('a',1);key('Right',1);time.sleep(.16);shot('pad');key('Right',0);key('a',0)
        tap('Return');time.sleep(.65)
        tap('a');time.sleep(.6);shot('guide');tap('a');time.sleep(.6)
        tap('d');time.sleep(.6);tap('Right');shot('jukebox');tap('Return');time.sleep(.6)
        tap('Right');shot('ace');tap('Left')
        tap('Return');time.sleep(.65);shot('sector')
        key('Right',1);key('Up',1);time.sleep(.22);key('Up',0);key('Right',0)
        key('a',1);time.sleep(2);shot('play');key('a',0)
        tap('Return');time.sleep(.2);shot('pause')
        tap('d');shot('mute');tap('d');tap('Return')
        key('s',1);time.sleep(1.2);shot('focus');key('s',0)
        tap('d');shot('pulse')
        tap('Return');tap('a');time.sleep(.65);shot('back')
        tap('s');time.sleep(5);shot('demo')
        def panel(name):
            name=('pal-' if pal else '')+name
            return Image.open('build/'+name+'.png').convert('RGB')
        def changed(a,b,box):
            return ImageChops.difference(panel(a),panel(b)).crop(box).getbbox() is not None
        assert p.poll() is None
        assert len(panel('title').getcolors(1<<24))>35
        assert changed('title','ace',(260,312,374,333))
        assert changed('guide','jukebox',(120,112,485,300))
        assert changed('check','pad',(280,235,384,257))
        assert changed('sector','play',(150,205,490,250))
        assert changed('play','pause',(150,216,515,258))
        assert changed('pause','mute',(250,207,480,234))
        assert changed('focus','pulse',(200,30,320,46))
        assert not changed('title','back',(70,54,566,141))
        assert changed('back','demo',(72,54,566,141))
        print('PASS: controls, menus, flight, pause, sound, pulse, demo')
    finally:
        p.kill();p.wait()
