"""Accelerated NTSC demo. Compare the beacon tower to the source tiles."""
from pathlib import Path
from PIL import ImageGrab, Image, ImageChops, ImageStat
import time,os

def route(tap,p):
    out=Path('build')/os.environ['ION_ROUTE']
    out.mkdir(exist_ok=True)
    box=(100,102,219,172)
    goal=Image.open('build/END.png').convert('RGB').crop(box)
    if os.environ.get('ION_RUSH'):
        tap('Right');tap('Right')
    tap('s')
    time.sleep(.45)
    tap('4')
    previous=None
    start=time.monotonic()
    same=hits=0
    for i in range(240):
        assert p.poll() is None
        frame=ImageGrab.grab(bbox=(101,92,699,511),xdisplay=os.environ['DISPLAY'])
        im=frame.convert('RGB').resize((320,224),Image.Resampling.NEAREST)
        im.save(out/('%03d.png'%i))
        if previous is not None:
            same=same+1 if not ImageChops.difference(previous,im).getbbox() else 0
            assert same<5,'Stalled game'
        previous=im
        error=sum(ImageStat.Stat(ImageChops.difference(goal,im.crop(box))).mean)/3
        hits=hits+1 if error<19 else 0
        if hits>=2:
            print('Mission complete, ending matched twice at sample',i)
            return
        time.sleep(max(.02,start+.5*(i+1)-time.monotonic()))
    raise AssertionError('Ending not found')
