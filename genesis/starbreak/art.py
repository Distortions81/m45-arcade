"""Build original 4bpp art, name tables and 9-bit Sega colors."""
from pathlib import Path
from struct import pack
from random import Random
from math import sin,cos,pi,sqrt
from PIL import Image,ImageDraw
out=Path('build')
def w(n): return pack('>H',n)
def palette(s):
    def convert(c):
        r,g,b=map(int,c)
        return w(2*r+32*g+512*b)
    assert len(s.split())==16
    return b''.join(map(convert,s.split()))
def image(width=320,height=224): return Image.new('L',(width,height))
def tile(im,x,y):
    a=im.crop((x,y,x+8,y+8)).tobytes()
    return bytes(16*i+j for i,j in zip(a[::2],a[1::2]))
header=open(out/'art.h','w')
def define(name,n): print(f'#define {name} {n}',file=header)
patterns=[bytes(32)]
def add(name,im):
    define(name,len(patterns))
    for x in range(0,im.width,8):
        for y in range(0,im.height,8):
            patterns.append(tile(im,x,y))

# Hand-set 5x7 alphabet, rows stored as bitmasks.
font={
' ': [0]*7, '!':[4,4,4,4,4,0,4], '+':[0,4,4,31,4,4,0],
'-':[0,0,0,31,0,0,0],'.':[0,0,0,0,0,6,6],'/':[1,1,2,4,8,16,16],
':':[0,6,6,0,6,6,0], '<':[1,2,4,8,4,2,1],'>':[16,8,4,2,4,8,16],
'0':[14,17,19,21,25,17,14], '1':[4,12,4,4,4,4,14],
'2':[14,17,1,2,4,8,31], '3':[30,1,1,14,1,1,30],
'4':[2,6,10,18,31,2,2], '5':[31,16,16,30,1,1,30],
'6':[14,16,16,30,17,17,14], '7':[31,1,2,4,8,8,8],
'8':[14,17,17,14,17,17,14], '9':[14,17,17,15,1,1,14],
'A':[14,17,17,31,17,17,17], 'B':[30,17,17,30,17,17,30],
'C':[15,16,16,16,16,16,15], 'D':[30,17,17,17,17,17,30],
'E':[31,16,16,30,16,16,31], 'F':[31,16,16,30,16,16,16],
'G':[15,16,16,23,17,17,15], 'H':[17,17,17,31,17,17,17],
'I':[14,4,4,4,4,4,14], 'J':[7,2,2,2,2,18,12],
'K':[17,18,20,24,20,18,17], 'L':[16,16,16,16,16,16,31],
'M':[17,27,21,21,17,17,17], 'N':[17,25,25,21,19,19,17],
'O':[14,17,17,17,17,17,14], 'P':[30,17,17,30,16,16,16],
'Q':[14,17,17,17,21,18,13], 'R':[30,17,17,30,20,18,17],
'S':[15,16,16,14,1,1,30], 'T':[31,4,4,4,4,4,4],
'U':[17,17,17,17,17,17,14], 'V':[17,17,17,17,17,10,4],
'W':[17,17,17,21,21,21,10], 'X':[17,17,10,4,10,17,17],
'Y':[17,17,10,4,4,4,4], 'Z':[31,1,2,4,8,16,31]}
def lettering(s):
    im=image(len(s)*8,8)
    for i,char in enumerate(s):
        for y,bits in enumerate(font.get(char,font[' '])):
            for x in range(5):
                if bits & (16>>x):
                    im.putpixel((8*i+1+x,y),15 if y<5 else 14)
    return im
add('FONT',lettering(''.join(chr(c) for c in range(32,91))))

def plot(im,rows):
    for y,row in enumerate(rows.split()):
        for x,c in enumerate(row): im.putpixel((x,y),int(c,16))
    return im
def icon(name,rows): add(name,plot(image(8,8),rows))
icon('BALL','''
00111100
01ffee10
1fffeee1
1fffeee1
1feeeed1
1eeeedd1
01eddc10
00111100''')
icon('TAIL','''
00000000
000cc000
00cddc00
0cdeedc0
0cdeedc0
00cddc00
000cc000
00000000''')
icon('DOT','''
00000000
00000000
000dd000
00dffd00
00dffd00
000dd000
00000000
00000000''')
icon('TWINKLE','''
000e0000
000e0000
00dfd000
eefffee0
00dfd000
000e0000
000e0000
00000000''')
icon('HEART','''
00000000
0aa00aa0
afa99afa
a999999a
099999a0
00899a00
00088000
00000000''')
for name,off in [('CYAN',4),('ROSE',8),('SUN',12),('CORE',12),('ARMOR',4)]:
    im=image(24,8)
    d=ImageDraw.Draw(im)
    d.rectangle((0,0,23,7),1)
    d.rectangle((1,0,22,6),off)
    d.rectangle((0,1,23,5),off)
    d.rectangle((1,1,22,5),off+1)
    d.line((1,0,22,0),off+2)
    d.line((1,1,1,4),off+2)
    d.line((2,0,6,0),15)
    d.line((2,1,3,1),off+3)
    d.line((2,5,21,5),off)
    d.line((3,6,20,6),off+1)
    d.line((17,3,19,1),off+2)
    d.line((19,3,21,1),off+2)
    if name=='ARMOR':
        for x in (3,18):
            d.rectangle((x,0,x+2,6),2)
            d.line((x+1,0,x+1,5),14)
    if name=='CORE':
        d.rectangle((1,1,22,5),1)
        for x in (3,19):
            d.line((x,2,x,4),13)
            d.point((x+1,3),15)
        d.rectangle((6,0,17,7),1)
        for y,row in enumerate(['0000f0000','000efe000','feefffeef','0efffffe0','00efffe00','00ee0ee00','0ed000de0']):
            for x,v in enumerate(row):
                if v!='0':d.point((x+7,y),int(v,16))
    add(name,im)
    if name=='CORE':
        d.line((1,0,22,0),14)
        d.line((1,6,22,6),13)
        d.line((6,0,17,0),1)
        d.line((6,6,17,6),1)
        d.point((11,0),15);d.point((8,6),15);d.point((14,6),15)
        for x in [2,20]:
            d.line((x,2,x+1,3,x,4),15)
        add('GLOW',im)
for mag in [0,1]:
    for width in (48,72):
        im=image(width,16)
        d=ImageDraw.Draw(im)
        mid=width//2
        d.polygon([(0,5),(5,1),(width-6,1),(width-1,5),(width-2,10),(width-8,12),(8,12),(1,10)],1)
        d.rectangle((7,2,width-8,9),3)
        d.rectangle((9,2,width-10,6),5 if mag else 12)
        d.line((8,1,width-9,1),15)
        d.line((9,2,width-10,2),7 if mag else 14)
        d.line((10,5,width-11,5),4 if mag else 11)
        d.line((11,8,width-12,8),12)
        for j in (-1,1):
            def pts(a):return [(mid+j*x-(j==1),y) for x,y in a]
            q=mid
            d.polygon(pts([(q-1,5),(q-6,1),(q-11,1),(q-7,10),(q-2,9)]),9)
            d.line(pts([(q-1,5),(q-6,1),(q-11,1)]),14)
            d.line(pts([(q-2,8),(q-6,9)]),8)
            d.line(pts([(q-7,3),(q-4,6)]),10)
            d.line(pts([(q-7,11),(q-12,11)]),6)
            d.line(pts([(q-9,12),(q-11,12)]),4)
            for k in range(2): d.line(pts([(6+k*3,3),(4+k*3,5)]),2)
        d.polygon([(mid-4,5),(mid,1),(mid+4,5),(mid,10)],1)
        d.polygon([(mid-2,5),(mid,3),(mid+2,5),(mid,8)],7 if mag else 15)
        add(('MAG' if mag else 'BAT')+str(width),im)
for name,c,ch in [('EXPAND',4,'W'),('SPLIT',8,'3'),('BLAZE',12,'F')]:
    im=image(16,16)
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((0,1,15,14),5,c,1)
    d.rounded_rectangle((1,2,14,12),4,1,c+2)
    d.line((4,2,8,2),15)
    d.line((4,13,11,13),c+1)
    t=lettering(ch)
    im.paste(t,(4,4),t.point(lambda v:255 if v else 0))
    add(name,im)
# Opaque panel lettering keeps the instructions legible over the scene.
solid=lettering(''.join(chr(c) for c in range(32,91)))
add('SOLID',solid.point(lambda v:v or 1))
for name in ['PANEL_TOP','PANEL_BOTTOM','PANEL_LEFT','PANEL_RIGHT']:
    im=image(8,8)
    d=ImageDraw.Draw(im)
    d.rectangle((0,0,7,7),1)
    if name=='PANEL_TOP':d.line((0,1,7,1),12);d.line((0,2,7,2),3)
    if name=='PANEL_BOTTOM':d.line((0,5,7,5),3);d.line((0,6,7,6),12)
    if name=='PANEL_LEFT':d.line((1,0,1,7),12);d.line((2,0,2,7),3)
    if name=='PANEL_RIGHT':d.line((6,0,6,7),12);d.line((5,0,5,7),3)
    add(name,im)
im=image(32,16)
d=ImageDraw.Draw(im)
for x in range(4,32):
    y=14-(x-4)*2//5
    d.point((x,y),12 if x<14 else 13)
    if x<12:d.point((x,y+1),14)
d.line((0,12,6,12),14)
d.line((3,9,3,15),14)
d.rectangle((2,11,4,13),15)
add('METEOR',im)
bars=image(15*8,8)
for i in range(15):ImageDraw.Draw(bars).rectangle((i*8,0,i*8+7,7),i+1)
add('RAMP',bars)
# The Sun Crown consists of two independently bobbing wing assemblies
# and a central face with a separately tracked jewel.
def wing():
    im=image(32,32)
    d=ImageDraw.Draw(im)
    d.polygon([(0,0),(19,8),(31,8),(31,29),(14,29),(6,23),(14,23),(4,15),(11,15),(2,8)],1)
    for j in range(3):
        x=2+j*4
        y=2+j*9
        d.polygon([(x,y),(20,y+7-j),(31,y+6-j),(31,y+9-j),(x+9,y+9-j)],12)
        d.line((x,y,20,y+6-j,31,y+5-j),14)
        d.line((x+3,y+3,19,y+8-j,27,y+7-j),13)
        d.line((x+1,y+1,x+7,y+3),15)
        d.line((x+10,y+10-j,28,y+10-j),8)
    d.polygon([(22,8),(31,6),(31,29),(27,31),(20,22),(20,14)],1)
    d.polygon([(23,10),(31,9),(31,27),(28,29),(22,22),(22,15)],3)
    d.line((23,10,21,15,21,20),10)
    d.polygon([(26,13),(30,18),(26,23),(23,18)],8)
    d.line((26,15,24,18,26,21),10)
    d.point((26,17),15)
    return im
def face():
    im=image(32,48)
    d=ImageDraw.Draw(im)
    # Gold crest.
    d.polygon([(1,5),(10,12),(16,0),(22,12),(30,5),(27,22),(4,22)],1)
    d.polygon([(3,8),(11,15),(16,3),(21,15),(28,8),(25,20),(6,20)],12)
    d.line((3,8,10,15,16,2,22,15,28,8),14)
    d.line((16,4,16,17),15)
    d.polygon([(16,9),(19,14),(16,18),(13,14)],8)
    d.line((16,10,15,14,16,16),10)
    # Cheek armor and lower vanes.
    d.polygon([(2,17),(16,20),(29,17),(31,34),(23,42),(16,47),(8,42),(0,34)],1)
    for k in range(6):
        d.line((3+k,22+k,4+k,35+k,15,44-k),[8,9,10,8,12,13][k])
        d.line((28-k,22+k,27-k,35+k,16,44-k),[8,9,10,8,12,13][k])
    d.ellipse((4,17,27,40),12,1)
    d.ellipse((6,18,25,37),13,14)
    d.ellipse((7,20,24,36),1,2)
    d.line((4,19,13,22),15)
    d.line((27,19,18,22),15)
    d.ellipse((11,24,20,33),8,9)
    d.ellipse((12,25,19,32),10)
    d.ellipse((13,26,18,31),15)
    return im
add('WING',wing())
head=face()
add('CROWN_TOP',head.crop((0,0,32,24)))
add('CROWN_BASE',head.crop((0,24,32,48)))
icon('PUPIL','''
00000000
00011000
00111100
0011f100
00111100
00111100
00011000
00000000''')
define('SHARED',len(patterns))
# A whole screen is deduplicated into one additional bank of patterns.
# The first palette is scenery. 1 is chrome. 2/3 are two sets of jewels.
chrome='001 001 113 225 136 157 377 677 502 724 756 246 357 467 577 777'
gems='001 001 224 335 034 066 177 577 402 714 746 757 520 751 773 777'
cool='001 001 224 335 024 137 357 567 304 515 647 767 041 063 375 777'
logo_pal='001 001 102 215 416 625 724 746 742 753 764 776 137 357 577 777'
skies=[
'001 002 103 114 225 436 635 754 774 777 557 324 213 112 102 001',
'001 002 012 013 024 035 057 277 577 767 347 046 025 014 013 001',
'001 102 202 303 403 514 635 753 775 777 746 624 413 302 212 101',
'001 002 012 022 033 044 065 374 675 777 466 074 044 033 023 001',
'001 002 102 103 114 225 346 537 757 777 547 426 315 214 113 001',
'001 101 201 302 402 503 622 741 765 777 754 632 421 311 211 001',
'001 002 013 024 136 257 577 776 774 777 667 247 135 124 113 001']
def star(d,x,y,c,r=2):
    d.line((x-r,y,x+r,y),c)
    d.line((x,y-r,x,y+r),c)
    d.point((x,y),9)
def planet(im,cx,cy,r,ring,bright=False):
    d=ImageDraw.Draw(im)
    def ellipse(lo,hi):
        for i in range(lo,hi):
            a=pi*i/600
            x,y=r*1.68*cos(a),r*.21*sin(a)
            for offset,c in [(-3,11),(-2,10),(-1,7 if bright else 11),(1,11)]:
                d.point((round(cx+x),round(cy+y-.28*x)+offset),c)
    if ring: ellipse(600,1200)
    for y in range(-r,r+1):
        for x in range(-r,r+1):
            if x*x+y*y>r*r: continue
            z=sqrt(r*r-x*x-y*y)
            v=(-x*.56-y*.68-z*.44)/r
            strip=(y+x*.2+z*.13+1.2*sin(x*.12+y*.07))
            bands=sin(strip*.45)+.3*sin(strip*1.18)
            c=14 if v<-.35 else 13 if v<-.1 else 12 if v<.2 else 11
            if v>.15 and bands>.42: c=5
            if v>.45: c=6 if bright else 5
            if v>.65: c=7 if bright else 6
            if v>.74: c=8 if bright else 10
            if x*x+y*y>(r-1)**2 and v>.2:c=9 if bright else 10
            d.point((cx+x,cy+y),c)
    if ring: ellipse(0,600)

def sky(level):
    rng=Random(840+level)
    im=image()
    d=ImageDraw.Draw(im)
    title=level in (0,6)
    for i,h in enumerate([0,29,76,115,139,156,169,176]):
        d.rectangle((0,h,319,223),i if title else max(0,i-2))
    # Stippled bands of nebula, kept dark behind the play area.
    for x in range(320):
        y=int(70+sin(x*.022+level)*24-.22*x)
        for k in range(rng.randrange(6)):
            d.point((x,rng.randint(y-12,y+12)),2 if title else 1)
    for _ in range(165):
        x,y=rng.randrange(320),rng.randrange(172)
        d.point((x,y),rng.choice([3,4,5,10] if title else [2,3,4,12]))
    for x,y in [(15,24),(96,38),(271,42),(256,111),(34,130),(136,122),(298,93)]:
        star(d,x,y,10 if title else 4,2 if title else 1)
    if title:
        planet(im,167,87,63,True,True)
        for x,y,n in [(54,35,18),(274,16,14),(285,110,19),(64,111,12)]:
            d.line((x,y,x+n,y-n//2),5)
            d.line((x,y,x+4,y-2),8)
            d.point((x,y),9)
    else:
        cx=[0,226,78,162,241,162][level]
        r=[0,32,36,40,32,49][level]
        planet(im,cx,144,r,level in (1,4))
        if level in (2,3,5):planet(im,255 if level!=5 else 72,128,11,False)
    # Layered silhouettes and an ocean below the horizon.
    for row in range(3):
        y=166+row*8
        x=-5
        while x<320:
            span=rng.randint(27,72)
            peak=rng.randint(7,span-4)
            h=rng.randint(5,22)
            if level in (2,4):
                for j in range(x,x+span,8):
                    top=y-rng.randint(7,26)
                    d.rectangle((j,top,j+7,190),12+row)
                    d.line((j+4,top,j+4,top-5),12+row)
                    for k in range(top+3,y,4):
                        if rng.randrange(3)==0: d.line((j+2,k,j+4,k),6)
            else:
                d.polygon([(x-3,190),(x-3,y),(x+peak,y-h),(x+span,y),(x+span,190)],12+row)
                d.polygon([(x-3,y),(x+peak,y-h),(x+peak//2,y-1)],11+row)
            x+=span
    d.rectangle((0,185,319,223),14)
    for i in range(120):
        x,y=rng.randrange(320),rng.randrange(185,224)
        d.line((x,y,x+rng.randrange(2,21),y),rng.choice([11,12,13,13]))
    if not title:
        for y in range(186,224):
            if rng.randrange(4)==0: continue
            x=cx+rng.randint(-12,12)
            span=rng.randrange(1,16)
            d.line((x-span,y,x+span,y),rng.choice([4,5,11,11,13]))
        d.rectangle((0,0,319,23),0)
        d.line((8,22,311,22),5)
        d.line((8,23,311,23),11)
        for x in (9,301):
            d.rectangle((x,20,x+9,23),6)
            d.line((x,20,x+7,20),8)
    return im

# Draw a slanted arcade marquee, with stepped extrusion and a chrome edge.
def logo(text,scale,top):
    im=image()
    d=ImageDraw.Draw(im)
    mask=image()
    m=ImageDraw.Draw(mask)
    x0=(320-(len(text)*6-1)*scale)//2
    for i,ch in enumerate(text):
        for y,bits in enumerate(font[ch]):
            for x in range(5):
                if bits & (16>>x):
                    for j in range(scale):
                        h=scale*y+j
                        u=x0+(6*i+x)*scale+(3*scale-h)//4
                        m.line((u,top+h,u+scale,top+h),255)
    for depth in range(8,-1,-1):
        for dx,dy in [(0,-2),(-2,0),(2,0),(0,2),(-1,-1),(1,-1),(1,1),(-1,1),(0,0)]:
            im.paste(1,(dx-depth//2,dy+depth),mask)
    for depth in range(6,0,-1):im.paste(3 if depth>2 else 4,(-depth//2,depth),mask)
    for dx,dy in [(0,-1),(-1,0),(1,0),(0,1)]:im.paste(1,(dx,dy),mask)
    for y in range(7*scale):
        c=[15,14,14,13,13,12,12,12,12,13,13,14,14,14,15,15,15,5,6,6,8,8,9,9,9,10,10,10,10,11,11,11,11,11,15][y*5//scale]
        for x in range(320):
            h=top+y
            if mask.getpixel((x,h)):
                if not mask.getpixel((x,h-1)) or not mask.getpixel((x-1,h)):c2=15
                elif not mask.getpixel((x+1,h)) or not mask.getpixel((x,h+1)):c2=6 if y>scale*3 else 12
                else:c2=c
                d.point((x,h),c2)
    for x,y in [(x0+5,top),(x0+103,top+scale*3),(320-x0-12,top+scale*7-1)]:
        d.line((x-5,y,x+5,y),14)
        d.line((x,y-6,x,y+6),14)
        d.rectangle((x-1,y-1,x+1,y+1),15)
    return im
def caption(im,row,s,c=15):
    left=(320-len(s)*8)//2
    t=lettering(s)
    mask=t.point(lambda v:255 if v else 0)
    for x,y in [(-1,0),(1,0),(0,-1),(0,1),(0,2)]:
        im.paste(1,(left+x,row*8+y),mask)
    im.paste(c,(left,row*8),mask)
def overlay(level):
    if level not in (0,6):
        im=image()
        d=ImageDraw.Draw(im)
        for x in (8,304):
            d.rectangle((x,23,x+7,223),0)
            d.rectangle((x+1,23,x+6,223),12)
            d.rectangle((x+2,23,x+5,223),14)
            for y in range(25,224,16):
                d.line((x+1,y,x+6,y),11)
                d.line((x+2,y+2,x+5,y+2),0)
                d.line((x+3,y+6,x+3,y+11),6)
        return im
    im=logo('STARBREAK' if not level else 'ALL CLEAR',5,56)
    d=ImageDraw.Draw(im)
    for y,wid in [(24,46),(120,55)]:
        for x in (30,290-wid):
            d.line((x,y+3,x+wid,y+3),13)
            d.line((x+6,y+5,x+wid-6,y+5),4)
    caption(im,3,'M45   A R C A D E',14)
    if not level:
        caption(im,17,'PRESS START',11)
        caption(im,20,'BREAK EVERY GOLD STAR',15)
        caption(im,22,'A GUIDE  B DEMO  C SOUND  DOWN TEST',14)
    else:
        caption(im,15,'FIVE WORLDS SAFE',11)
        caption(im,18,'FLIGHT COMPLETE',15)
        caption(im,22,'START FOR TITLE',14)
    return im

def manual():
    im=image()
    d=ImageDraw.Draw(im)
    d.rectangle((12,8,307,215),1,13)
    d.rectangle((14,10,305,213),1,3)
    caption(im,2,'- FLIGHT MANUAL -',11)
    caption(im,4,'BREAK THE STARS THEN BEAT THE CROWN',15)
    caption(im,6,'LEFT/RIGHT   MOVE PADDLE',14)
    caption(im,7,'UP/DOWN      ADJUST AIM ',14)
    caption(im,8,'A OR C       LAUNCH     ',14)
    caption(im,9,'HOLD B       CATCH BALL ',14)
    caption(im,10,'RELEASE B    LAUNCH     ',14)
    caption(im,12,'CHAIN HITS FOR UP TO 9X POINTS',11)
    caption(im,14,'W  WIDE    3  SPLIT    F  FIRE',15)
    caption(im,16,'ARCADE   FOUR LIVES TO START',14)
    caption(im,17,'RUSH     120 SECONDS TO START',14)
    caption(im,18,'EACH CLEAR ADDS A LIFE OR 20S',14)
    caption(im,19,'IN RUSH A MISS COSTS 3 SECONDS',14)
    caption(im,21,'START PAUSES   C MUTES IN PAUSE',15)
    caption(im,24,'A  TITLE          START  PLAY',11)
    return im
data=bytearray(b''.join(patterns))
offsets=[]
for level,s in enumerate(skies+[skies[0]]):
    offsets.append(len(data))
    bg,fg=(sky(0),manual()) if level==7 else (sky(level),overlay(level))
    pal=palette(s)+palette(logo_pal if level in (0,6,7) else chrome)+palette(gems)+palette(cool)
    extra={}
    tables=bytearray()
    rgb=Image.new('RGB',(320,224))
    for p,im in enumerate((bg,fg)):
        for y in range(0,224,8):
            for x in range(0,320,8):
                t=tile(im,x,y)
                if t==bytes(32): tables+=w(0)
                else: tables+=w((8192 if p and level in (0,6,7) else 0)+extra.setdefault(t,len(patterns)+len(extra)))
            # Wrap the visible edges on the 64-wide plane for the sea scroll.
            start=tables[-80:-78];end=tables[-2:]
            tables+=start+bytes(44)+end
        for y in range(224):
            for x in range(320):
                v=im.getpixel((x,y))
                if v or not p:
                    i=(p*32 if level in (0,6,7) else 0)+2*v
                    n=int.from_bytes(pal[i:i+2],'big')
                    rgb.putpixel((x,y),tuple(round(255*((n>>k)&7)/7) for k in (1,5,9)))
    rgb.save(out/f'scene{level}.png')
    print('Scene',level,':',len(extra)+len(patterns),'of 1536 patterns')
    assert len(extra)+len(patterns)<=1536
    data+=pal+tables+w(len(extra)*16)+b''.join(extra)
print('#define SCENES {'+','.join(str(n//2) for n in offsets)+'}',file=header)
header.close()
(out/'art.bin').write_bytes(data)
