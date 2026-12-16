"""Run only inside a disposable Xvfb display. Send X11 keys to BlastEm."""
import ctypes as c
from pathlib import Path
import subprocess as sp
import os,re,time
from PIL import Image,ImageChops
if not os.environ.get('STARB_TEST_XVFB') or not os.environ['DISPLAY'].startswith(':'):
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
pal=os.environ.get('STARB_PAL')
def shot(name):
    if pal:name='pal-'+name
    sp.run(['import','-window','root','-crop','640x448+80+76','build/'+name+'.png'],check=True)
def windows():
    return sp.check_output(['xwininfo','-root','-tree'],text=True)
def focus(num):
    x.XSetInputFocus(d,int(num,16),2,0)
    x.XSync(d,0)
with open('build/blast.log','w') as out:
    p=sp.Popen(['../tools/blastem64-1.0.0/blastem',*(['-r','E'] if pal else []),os.environ.get('STARB_ROM','build/starbreak.bin'),'640','448'],stdout=out,stderr=out)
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
        tap('Down');time.sleep(4.5 if pal else 3.5);shot('check')
        key('a',1);tap('Right');shot('pad');key('a',0)
        tap('Return');time.sleep(.65)
        shot('title')
        if os.environ.get('STARB_CAPTURE'):
            from capture import capture
            capture(tap)
            raise SystemExit
        tap('a');time.sleep(.5);shot('guide');tap('a');time.sleep(.55);tap('Right');shot('rushmode');tap('Left')
        tap('Return');time.sleep(.6);shot('serve')
        tap('Up');tap('Up');key('Right',1);time.sleep(.2);key('Right',0)
        shot('aim')
        tap('a');time.sleep(.37);shot('play')
        tap('Return');time.sleep(.25);shot('pause')
        tap('d');tap('Return');time.sleep(1.2);shot('later')
        def panel(name):
            name=('pal-' if pal else '')+name
            return Image.open('build/'+name+'.png').convert('RGB')
        def changed(a,b,box):
            return ImageChops.difference(panel(a),panel(b)).crop(box).getbbox() is not None
        assert len(panel('title').getcolors(1<<24))>40
        assert changed('check','pad',(300,225,360,268))
        assert changed('title','rushmode',(255,225,375,268))
        assert changed('serve','aim',(50,250,575,319))
        assert changed('serve','aim',(40,390,604,413))
        assert changed('play','pause',(150,261,485,315))
        assert changed('pause','later',(150,261,485,315))
        print('PASS: title, music selection, mode, paddle, aim, pause and resume')
    finally:
        p.kill();p.wait()
