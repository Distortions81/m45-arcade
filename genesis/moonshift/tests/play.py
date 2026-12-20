"""Run only inside a disposable Xvfb display. Send X11 keys to BlastEm."""
import ctypes as c
from pathlib import Path
import subprocess as sp
import os,re,time
from PIL import Image,ImageChops
if not os.environ.get('MOON_TEST_XVFB') or not os.environ['DISPLAY'].startswith(':'):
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
pal=os.environ.get('MOON_PAL')
def shot(name):
    if pal:name='pal-'+name
    sp.run(['import','-window','root','-crop','640x448+80+76','build/'+name+'.png'],check=True)
def windows():
    return sp.check_output(['xwininfo','-root','-tree'],text=True)
def focus(num):
    x.XSetInputFocus(d,int(num,16),2,0)
    x.XSync(d,0)
with open('build/blast.log','w') as out:
    p=sp.Popen(['../tools/blastem64-1.0.0/blastem',*(['-r','E'] if pal else []),os.environ.get('MOON_ROM','build/moonshift.bin'),'640','448'],stdout=out,stderr=out)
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
        if os.environ.get('MOON_IDLE'):
            # No game input. Wait for the opening reel, then look for
            # the title logo again during what used to be mission two.
            shot('idle-start')
            def logo(name):
                return Image.open('build/'+name+'.png').convert('RGB').crop((80,82,551,129)).tobytes()
            original=logo('idle-start')
            time.sleep(55)
            shot('idle-flight')
            assert logo('idle-flight')!=original
            for attempt in range(22):
                time.sleep(2);shot('idle-return')
                if logo('idle-return')==original:break
            assert logo('idle-return')==original
            print('PASS: unattended demo returned to title after First Light')
            raise SystemExit
        shot('title')
        if os.environ.get('MOON_CAPTURE'):
            from capture import capture
            capture(tap)
            raise SystemExit
        tap('Up');tap('Return');time.sleep(11 if pal else 9.4);shot('check')
        key('a',1);key('Right',1);time.sleep(.16);shot('pad');key('Right',0);key('a',0)
        tap('Return');time.sleep(.5)
        tap('Down');tap('Return');time.sleep(.45);shot('guide');tap('a');time.sleep(.4);shot('guide2');tap('s');time.sleep(.5)
        tap('d');time.sleep(.45);tap('Right');shot('jukebox')
        key('Up',1)
        for button in 'asadas':tap(button)
        key('Up',0);time.sleep(.3);shot('preset')
        tap('Return');time.sleep(.5)
        tap('Right');shot('veteran');tap('Left')
        tap('Up');tap('Up');tap('Return')
        time.sleep(.4);shot('gallery');tap('Right');time.sleep(.4);shot('gallery2')
        tap('Return');time.sleep(.4)
        tap('Return');time.sleep(2.9);shot('intro')
        time.sleep(2.1);shot('skip-hint')
        tap('Return');time.sleep(.55);shot('school')
        tap('Return');time.sleep(.5);shot('controls')
        tap('Return');time.sleep(.5);shot('resumed')
        tap('Return');time.sleep(.5);tap('Down');tap('Return');time.sleep(.55)
        tap('Return');time.sleep(.25);shot('sector')
        tap('Return');time.sleep(.3);shot('dock')
        key('a',1);time.sleep(.31);key('s',1);key('a',0);time.sleep(.25)
        key('Right',1);time.sleep(1.05);shot('play');key('Right',0)
        key('s',0);tap('Return');time.sleep(.2);shot('pause')
        tap('d');shot('flight-controls');tap('s');shot('pause-back')
        tap('Down');tap('Down');shot('volume')
        for _ in range(3):tap('Left')
        shot('mute')
        for _ in range(3):tap('Right')
        tap('Up');shot('star-choice');tap('Return');shot('book');tap('s');tap('s')
        key('d',1);time.sleep(.35);shot('descend');key('d',0)
        tap('Return');tap('Up');tap('Return');time.sleep(.65);shot('back')
        tap('s');time.sleep(17 if pal else 14);shot('demo')
        def panel(name):
            return Image.open('build/'+('pal-' if pal else '')+name+'.png').convert('RGB')
        def changed(a,b,box):
            return ImageChops.difference(panel(a),panel(b)).crop(box).getbbox() is not None
        assert p.poll() is None
        assert len(panel('title').getcolors(1<<24))>35
        assert changed('title','veteran',(220,300,420,371))
        assert changed('jukebox','preset',(200,338,440,364))
        assert changed('guide','guide2',(90,110,520,289))
        assert changed('gallery','gallery2',(130,125,506,310))
        assert changed('check','pad',(120,213,420,285))
        assert changed('intro','skip-hint',(48,40,354,80))
        assert changed('intro','skip-hint',(145,377,590,425))
        assert not changed('guide','controls',(90,110,520,220))
        assert changed('pause','flight-controls',(195,53,580,160))
        assert not changed('pause','pause-back',(195,53,580,160))
        assert changed('guide','controls',(70,395,575,435))
        assert not changed('school','resumed',(167,52,565,115))
        assert changed('school','sector',(20,20,480,120))
        assert changed('intro','sector',(80,100,470,210))
        assert changed('sector','dock',(43,55,390,135))
        assert changed('dock','play',(89,221,162,338))
        assert changed('play','pause',(150,80,485,142))
        assert changed('volume','mute',(358,108,450,132))
        assert changed('mute','star-choice',(142,59,485,140))
        assert changed('mute','book',(210,82,475,148))
        assert changed('descend','pause',(153,42,445,163))
        # The two logo glints reach scanline 85 in the PAL capture.
        assert not changed('title','back',(80,90,551,129))
        assert changed('back','demo',(80,82,551,129))
        tap('Return');time.sleep(.52)
        tap('d');time.sleep(.4)
        # The earlier bonus-preset check left the radio on 13. Wrap to 01.
        tap('Right')
        for button in ('Right','a','Left','a','Right','Right','Right','a'):tap(button)
        time.sleep(.6);shot('first-call')
        tap('Right');time.sleep(.3);shot('second-call')
        assert changed('first-call','second-call',(84,131,149,176))
        tap('s');time.sleep(.4);shot('cab-off')
        key('Down',1)
        for button in 'das':tap(button)
        key('Down',0);time.sleep(.25);shot('cab-on')
        assert changed('cab-off','cab-on',(372,88,437,136))
        tap('s');time.sleep(.4)
        for button in ('Up','Right','Down','Up','Left','Down'):tap(button)
        time.sleep(.45);shot('practice1')
        tap('Right');time.sleep(.5);shot('practice2')
        assert changed('practice1','practice2',(140,148,525,280))
        tap('s');time.sleep(.5);shot('from-practice')
        assert not changed('title','from-practice',(80,90,551,129))
        print('PASS: hidden transmissions, alternate cab and practice selector')
        print('PASS: menus, pad, gallery, intro, flight, pause, music, log and demo')
    finally:
        p.kill();p.wait()
