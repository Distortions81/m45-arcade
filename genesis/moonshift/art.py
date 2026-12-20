"""Build original 4bpp art, name tables and 9-bit Sega colors."""
from pathlib import Path
from struct import pack
from random import Random
from math import sin,cos,pi,sqrt
from PIL import Image,ImageDraw
out=Path('build')
def word(n): return pack('>H',n)
def palette(s):
    def convert(c):
        r,g,b=map(int,c)
        return word(2*r+32*g+512*b)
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
'?':[14,17,1,2,4,0,4],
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

def poly(d,c,*p): d.polygon(p,c)
def rect(d,c,*p): d.rectangle(p,c)
def line(d,c,*p): d.line(p,c)
def orb(d,x,y,r,c):d.ellipse((x-r,y-r,x+r,y+r),c)
def glint(d,x,y,r=3):
    line(d,14,x-r,y,x+r,y);line(d,14,x,y-r,x,y+r);orb(d,x,y,1,15)
def label(im,y,msg,c=15,x=None):
    f=lettering(msg)
    if x==None:x=(320-f.width)//2
    im.paste(c,(x,y,x+f.width,y+8),f.point(lambda v:255 if v else 0))
def box(w,h):
    i=image(w,h)
    return i,ImageDraw.Draw(i)
def mica(happy):
    im,d=box(40,40)
    rect(d,1,0,0,39,39)
    for y in range(1,40,3):line(d,2,0,y,39,y)
    orb(d,19,21,18,3)
    for x in (0,39):line(d,13,x,0,x,39)
    poly(d,1,3,20,4,1,8,1,16,7,24,7,33,1,36,1,36,24,29,34,22,38,14,37,5,30)
    poly(d,9,5,19,5,2,7,2,16,9,23,9,33,2,35,2,35,20)
    poly(d,10,5,16,6,3,16,11,25,10,34,3,34,20)
    poly(d,8,7,6,14,13,8,17)
    poly(d,8,32,6,25,13,31,17)
    # Visor, rim and fur
    d.ellipse((4,7,35,35),9)
    d.ellipse((6,8,33,33),10)
    poly(d,11,9,16,14,11,25,10,30,16,26,24,13,26)
    for i in (12,18,24):
        poly(d,8,i,10,i+4,10,i+2,16 if i==18 else 13)
    for x in (8,23):
        poly(d,7,x,23,x+8,22,x+9,30,x+5,32,x-1,28)
    poly(d,7,12,27,19,22,25,27,27,31,20,34,14,32)
    for x in (12,26):
        if happy:line(d,1,x-3,22,x-1,19,x+1,19,x+3,22)
        else:
            orb(d,x,21,3,1);rect(d,12,x-1,21,x+1,23)
            line(d,14,x,22,x+1,22);line(d,7,x-1,19,x,19)
        line(d,1,x-2,17,x+2,16)
    for i in range(2):
        line(d,8,4,23+i*3,8,24+i*2);line(d,8,31,24+i*2,35,23+i*3)
    poly(d,1,17,25,21,25,19,27)
    line(d,2,15,28,17,29,19,28,21,29,23,28)
    if happy:poly(d,8,16,29,22,29,20,31,18,31)
    # Radio headset and mic
    for x in (1,32):
        d.rounded_rectangle((x,15,x+6,26),2,1)
        rect(d,4,x+1,16,x+5,24);rect(d,5,x+2,17,x+4,23)
        line(d,14,x+3,18,x+3,21)
    line(d,1,36,24,33,31,27,31)
    line(d,5,35,24,32,30,26,30)
    orb(d,26,30,2,1);orb(d,26,30,1,14)
    poly(d,1,6,39,10,33,19,36,29,33,34,39)
    poly(d,13,9,39,11,34,19,37,28,34,31,39)
    line(d,7,11,34,18,37,28,34)
    return im
for i in range(2):add('MICA'+str(i),mica(i))
import world
pilot='000 001 112 224 336 557 667 777 410 720 741 763 035 057 377 777'
hull='000 001 112 223 335 557 667 777 410 720 752 775 037 067 741 775'
add('TYPE',lettering(''.join(chr(c) for c in range(32,91))).point(lambda v:v or 1))
bars=image(15*8,8)
for i in range(15):rect(ImageDraw.Draw(bars),i+1,i*8,0,i*8+7,7)
add('RAMP',bars)
for i,c in enumerate([13,10,9,3]):
    im,d=box(8,8)
    rect(d,1,0,0,7,7);rect(d,c,0,1,6,5);line(d,7 if i<3 else 4,0,1,6,1)
    add('BAR'+str(i),im)

# Lark, the two-seat surface ferry. Drawn in a 24px cell so the struts
# can swing through a full bank without dropping a pixel at the edge.
def lark():
    im,d=box(24,24)
    line(d,7,14,6,14,1);line(d,9,14,1,16,1)
    for s in (-1,1):
        x=11 if s<0 else 12
        line(d,1,x+s*4,11,x+s*9,21)
        line(d,6,x+s*3,11,x+s*8,20)
        line(d,10,x+s*3,15,x+s*8,19)
        line(d,1,x+s*6,21,x+s*10,21)
        line(d,7,x+s*7,20,x+s*10,20)
    poly(d,1,9,14,14,14,16,19,7,19)
    rect(d,5,10,16,13,17);line(d,13,9,18,14,18)
    poly(d,1,4,14,4,9,8,4,15,4,19,9,19,14)
    poly(d,7,5,13,5,9,9,5,14,5,18,9,18,13)
    poly(d,5,14,6,18,9,18,13,14,13)
    rect(d,1,8,7,15,11);rect(d,12,9,8,14,10)
    line(d,13,9,8,13,8);line(d,7,9,9,11,8)
    rect(d,1,3,12,20,16);rect(d,8,4,13,19,15)
    for x in [4,10,16]:
        rect(d,10,x,13,x+3,15);line(d,11,x,13,x+2,13);line(d,9,x+2,15,x+3,14)
    line(d,7,3,12,5,12);line(d,9,18,12,20,12)
    return im
for i in range(7):add('LARK'+str(i),lark().rotate(-11.25*i))
for k in range(2):
    im,d=box(8,16)
    poly(d,12,1,0,6,0,6,4,4,15-k*4,1,5)
    poly(d,13,2,0,5,0,4,10-k*4,2,5);poly(d,7,3,0,5,0,4,6-k*2)
    add('JET'+str(k),im)
    im,d=box(16,16)
    rect(d,1,5,7,11,14);rect(d,6,6,7,10,12);rect(d,7,6,9,7,11)
    line(d,1,6,14,10,14);rect(d,7,5,12,7,14);rect(d,5,9,12,10,14)
    rect(d,1,3,8,5,12);rect(d,9,4,8,5,11)
    orb(d,8,5,4,1);orb(d,8,5,3,7)
    rect(d,8,6,4,10,6);line(d,10,6,4,9,4);line(d,11,6,5,7,4)
    line(d,1,11,10,14,9,14,6+k*2);line(d,7,11,9,13,8,13,5+k*2)
    # The first and second seats match the visor and pack stripe.
    add('CREW'+str(k),im)
    add('MATE'+str(k),im.point(lambda v:{8:12,9:13,10:13,11:15}.get(v,v)))
    im,d=box(16,16)
    poly(d,1,1,0,14,0,14,7,8,15,1,7)
    for y in range(3):
        w=6-2*y
        rect(d,9,8-w,y*4,7+w,y*4+2)
        line(d,11,8-w+3*k,4*y,10-w+3*k,4*y+1)
        line(d,8,7+w,4*y,6+w,4*y+2)
    line(d,7,7,12,8,12);d.point((8,13),9)
    add('BIT'+str(k),im)
    im,d=box(16,32)
    for j in range(5):
        x=j*3+2;y=[10,5,0,7,14][j]+(k*5 if j%2==0 else -k*5)
        poly(d,9,x,31,x-2,y,x+2,y+10,x+1,31)
        line(d,10,x,31,x,y+6);line(d,11,x,31,x,y+13)
    add('GAS'+str(k),im)
im,d=box(16,16)
poly(d,1,1,6,6,0,11,1,15,8,12,14,4,15,0,10)
poly(d,8,1,6,6,1,11,2,14,8,11,13,5,14,1,10)
poly(d,9,1,6,6,1,11,2,14,8,11,6,6,10,3,9)
line(d,10,2,5,7,1,11,3);line(d,11,3,5,6,3)
orb(d,9,6,2,8);orb(d,5,11,1,1)
add('STONE',im)
im,d=box(8,32);rect(d,1,1,0,6,31);rect(d,4,2,0,5,31)
for j in range(0,32,4):line(d,6,2,j,5,j+1)
add('SHAFT',im)
# High contrast beacons remain distinct against ice and industrial lights.
for i in range(2):
    im,d=box(16,16)
    for y in (1,7):
        for color,w in [(1,6),(10 if i else 13,4),(7,1)]:
            d.line([(2,y+1),(7,y+5),(8,y+5),(13,y+1)],color,width=w)
    add('MARK'+str(i),im)
im,d=box(16,16)
for x in (1,7):
    d.line([(x,2),(x+4,6),(x+4,9),(x,13)],1,width=5)
    d.line([(x,2),(x+4,6),(x+4,9),(x,13)],14,width=3)
    d.line([(x,2),(x+4,6),(x+4,9),(x,13)],7)
add('SIGNAL',im)
im,d=box(8,8);glint(d,3,3);add('GLINT',im)
im,d=box(8,8);orb(d,4,4,2,9);orb(d,4,4,1,11);add('EMBER',im)
im,d=box(8,8);line(d,7,3,3,4,3);add('DUST',im)
im,d=box(8,8);rect(d,13,0,1,6,6);line(d,7,0,1,6,1);add('VU',im)
def ark():
    im,d=box(96,64)
    for i in (18,41,66):
        poly(d,1,i,44,i+9,44,i+14,61,i-4,61)
        poly(d,5,i,46,i+8,46,i+12,60,i-2,60)
        rect(d,3,i+3,48,i+7,60);line(d,13,i-2,60,i+12,60)
        line(d,7,i,60,i+10,60)
    for x in (8,66):
        line(d,7,x+11,24,x+11,2);orb(d,x+11,2,1,9)
        poly(d,1,x,45,x,23,x+9,7,x+15,7,x+21,24,x+21,45)
        poly(d,5,x+2,43,x+2,23,x+10,8,x+14,8,x+20,24,x+20,43)
        line(d,7,x+2,32,x+2,23,x+10,8,x+13,8)
        rect(d,3,x+13,18,x+17,32)
        rect(d,9,x+1,22,x+20,25);line(d,11,x+1,22,x+11,22)
    poly(d,1,28,30,34,17,60,17,67,30)
    poly(d,6,29,30,35,18,59,18,66,30)
    rect(d,1,36,20,58,24)
    for j in range(37,58,4):rect(d,13,j,21,j+2,22)
    poly(d,1,0,39,14,29,81,29,95,39,88,50,8,50)
    poly(d,5,2,39,14,30,81,30,93,39,87,48,9,48)
    poly(d,7,2,39,14,30,81,30,72,36,16,36)
    rect(d,3,13,39,82,48);rect(d,1,14,39,81,46)
    for j in range(16):
        x=16+4*j
        rect(d,10,x,40,x+2,44);rect(d,11,x,40,x+1,42)
    line(d,6,16,47,79,47)
    for x in (6,84):rect(d,9,x,38,x+5,41)
    line(d,4,20,33,75,33)
    line(d,4,36,33,39,36,56,36,59,33)
    return im
a=ark()
for i in range(3):
    for j in range(2):
        add('ARK'+str(i)+str(j),a.crop((i*32,j*32,i*32+32,j*32+32)))
# stars
for n in range(2):
    a,d=box(16,16)
    for r,c in [(8,1),(7,9),(6,10),(4,11),(2,7)]:
        d.polygon([(7+round(cos(-pi/2+i*pi/5)*r*(.5 if i%2 else 1)*(1-.23*n)),
                    8+round(sin(-pi/2+i*pi/5)*r*(.5 if i%2 else 1))) for i in range(10)],c)
    add('STAR'+str(n),a)
a,d=box(8,8)
poly(d,10,0,2,2,2,3,0,4,0,5,2,7,2,5,4,6,7,3,5,1,7,2,4)
orb(d,3,3,1,11);add('TINY',a)
for j in range(2):
    a,d=box(8,8)
    ink=13 if j else 10
    for c,w in [(1,4),(ink,2),(7,1)]:d.line([(5,1),(2,1),(2,6),(5,6)],c,width=w)
    add('LOCK'+str(j),a)
a,d=box(8,8)
d.line([(5,0),(1,0),(1,7),(5,7)],1,width=3)
d.line([(5,1),(1,1),(1,6),(5,6)],13,width=1)
poly(d,10,5,1,6,3,7,3,6,4,5,6,4,4,3,3,4,3)
line(d,7,5,2,5,4)
add('SOFT',a)
a,d=box(8,8)
for c,w in [(1,3),(11,1)]:d.line([(3,5),(3,1),(6,2),(6,3)],c,width=w)
d.ellipse((0,3,4,7),1);d.ellipse((1,4,3,6),10);d.point((2,4),7)
add('NOTE',a)
a,d=box(32,8)
for x in [-1,0,1]:
    for y in [-1,0,1]:
        ink=lettering('+800').point(lambda v:1 if v else 0)
        a.paste(ink,(x,y),ink.point(lambda v:v*255))
ink=lettering('+800');a.paste(ink,(0,0),ink.point(lambda v:255 if v else 0))
add('STARPTS',a)
# Fireproof bucket, visible chain, incandescent rim and tilting mouth.
for k in range(3):
    a,d=box(32,24)
    for x in (10,18):
        line(d,1,x,0,x,11);line(d,5,x+1,0,x+1,10)
        for y in range(1,10,4):line(d,7,x,y,x+1,y)
    b,e=box(32,24)
    poly(e,1,2,5,28,5,25,19,22,21,9,21,5,18)
    poly(e,4,3,6,27,6,24,18,21,20,9,20,6,18)
    poly(e,2,8,6,25,6,21,19,10,19)
    for x in range(8,23,5):line(e,5,x,11,x+1,15)
    line(e,6,6,17,24,17);line(e,1,6,16,24,16)
    e.ellipse((1,3,29,10),6,1)
    e.ellipse((3,4,27,9),9,8)
    e.ellipse((5,4,26,7),10);line(e,11,10,5,24,6)
    line(e,9,8,19,21,19)
    for x in range(9,23,4):line(e,11,x,18,x+1,19)
    orb(e,14,13,4,1);orb(e,14,13,3,5);orb(e,14,13,1,7 if not k else 9)
    b=b.rotate(-k*23,center=(14,12))
    a.paste(b,(0,0),b.point(lambda x:255 if x else 0))
    if k==2:
        poly(d,9,23,10,28,15,27,23,20,23,21,16)
        line(d,10,22,10,26,15,25,23);line(d,11,22,11,24,17,24,23)
    add('POT'+str(k),a)
for k in range(2):
    a,d=box(16,32)
    rng=Random(940+k)
    for y in range(32):
        half=rng.randint(4,6)
        line(d,8,7-half,y,7+half,y)
        line(d,9,8-half,y,6+half,y)
        line(d,10,5,y,10,y)
        line(d,11,7,y,8,y)
        if y%4==0:line(d,7,7,y,8,y+2)
        if y%3==0:d.point((rng.choice([0,1,14,15]),y),10)
    for j in range(7):
        x=rng.choice([4,6,9,11]);y=rng.randint(0,28)
        line(d,rng.choice([11,9]),x,y,x,y+rng.randint(1,6))
    add('FLOW'+str(k),a)
# Loose chips drift under an unstable stone. Gold chevrons are pads only.
for k in range(2):
    a,d=box(8,8)
    for x,y in [(1,1),(5,3+k),(2,5+k)]:
        rect(d,1,x-1,y-1,x+1,y+1)
        line(d,6 if k else 10,x-1,y-1,x,y)
    add('CHIPS' if k else 'CRUMBLE',a)
# VRAM staging area. Each new passenger fills it during the walk.
add('PASSENGER',image(32,32))
# Overscan-safe double chevrons point back into the playable tunnel.
im,d=box(16,16)
for x in (1,8):
    for color,width in [(1,6),(10,4),(7,1)]:
        d.line([(x+5,2),(x,7),(x+5,12)],color,width=width)
add('TURN',im)
im,d=box(40,8)
rect(d,1,0,0,39,7)
for i,c in enumerate("C LAND"):
    for y,bits in enumerate(font[c]):
        for x in range(5):
            if bits&(16>>x):d.point((2+6*i+x,y),10 if not i else 7)
add('LANDKEY',im)
define('SHARED',len(patterns))
print('shared',len(patterns))
raw=bytearray(b''.join(patterns))
scenes=[]
def scene(name,b,a,pal,pb=0,pa=1,props=()):
    scenes.append(len(raw)//2)
    define('SC_'+name,len(scenes)-1)
    raw.extend(b''.join(palette(s) for s in pal))
    unique={bytes(32):0}
    extra=[]
    # One-scene sprites travel with the maps. The VDP reclaims their tile
    # numbers for scenery in the next valley.
    for key,im in props:
        define(key,len(patterns)+len(extra))
        for x in range(0,im.width,8):
            for y in range(0,im.height,8):extra.append(tile(im,x,y))
    define(name+'_SPRITE_END',len(patterns)+len(extra))
    preview=Image.new('RGB',(512,224))
    def layer(im,bank):
        for y in range(0,224,8):
            p=bank if isinstance(bank,int) else bank[y//8]
            for x in range(0,512,8):
                v=tile(im,x,y)
                if v not in unique:
                    unique[v]=len(patterns)+len(extra)
                    extra.append(v)
                # Falling debris passes behind the launch captions.
                front=0x8000 if name=='LAUNCH' and im is a and y>=176 else 0
                raw.extend(word(front|(p<<13)|unique[v]))
        rgb=image(512,224)
        rgb.paste(im,(0,0))
        pixels=preview.load()
        for y in range(224):
            p=bank if isinstance(bank,int) else bank[y//8]
            colors=[tuple(int(channel)*36 for channel in c) for c in pal[p].split()]
            for x in range(512):
                c=rgb.getpixel((x,y))
                if c:pixels[x,y]=colors[c]
    layer(b,pb);layer(a,pa)
    print(name,len(extra)+len(patterns))
    assert len(extra)+len(patterns)<=1536
    raw.extend(word(16*len(extra)))
    raw.extend(b''.join(extra))
    preview.save(out/(name+'.png'))

# The back plane drifts at a third of the valley speed. A pair of
# independent ramps keeps the flight corridor separate from the scenery.
skies=[
'001 002 013 024 035 056 167 477 667 355 235 124 113 012 376 777',
'001 012 023 034 045 056 267 477 677 456 346 235 124 113 657 777',
'001 012 022 033 043 054 265 476 676 255 145 034 023 112 467 777',
'100 101 202 302 412 523 643 754 775 534 424 313 212 101 752 777',
'001 002 003 014 015 026 047 267 477 227 225 114 113 102 457 777',
'100 201 302 402 513 623 743 764 776 532 421 311 201 101 741 777',
'001 102 113 214 325 436 547 657 767 536 425 314 213 112 367 777',
'001 102 202 303 414 525 735 754 776 635 424 313 212 101 774 777']
rocks=[
'000 001 112 223 334 445 567 677','000 001 112 123 234 356 477 677',
'000 001 012 023 134 255 376 677','000 100 211 322 433 644 763 775',
'000 001 112 123 235 346 467 577','000 100 211 322 432 653 752 775',
'000 001 112 213 324 536 657 767','000 101 212 323 434 645 756 777']
rocks=[s+' 410 720 752 775 035 067 477 777' for s in rocks]
def sky(k,width=384,horizon=151):
    im,d=box(width,224)
    rng=Random(87+k)
    for i,at in enumerate([0,54,84,103,120,132,142]):
        y=max(0,at+horizon-151)
        rect(d,i+1,0,y,width,223)
        if i:
            for j in range(0,width,2):d.point((j,y-1),i+1)
    for i in range(130):
        x,y=rng.randrange(width),rng.randrange(horizon-10)
        if i%24==1:glint(d,x,y,2)
        else:d.point((x,y),rng.choice([4,5,6,10,14,15]))
    return im,d

def planet(im,cx,cy,r,k,ring=False,quiet=False):
    tracks=(-4,-2,0,1,5) if quiet else (-4,-2,-1,0,1,3,6)
    colors=(6,4,5) if quiet else (7,5,8)
    d=ImageDraw.Draw(im)
    if ring:
        for off in tracks:
            pts=[(cx+int(2*r*cos(i/40)),cy+int(r*(.27*sin(i/40)-.44*cos(i/40)))+off) for i in range(127,254)]
            d.line(pts,colors[off%3])
    for j in range(-r,r+1):
        w=int(sqrt(r*r-j*j))
        for i in range(-w,w+1):
            z=sqrt(r*r-i*i-j*j)
            t=int((j+.29*i+.09*z)*58/r)
            light=(-i*.88-j*.5-z*.21)/r
            stripe=sin(t*.36)+sin(t*.78)*.38+sin(t*.19)
            if k in (0,2,5):
                gyre=sin((i+3*sin(j*.4))*.18)+cos((j+2*cos(i*.45))*.27)+sin((i+j)*.11)
                stripe+=gyre*1.1
            value=1+int(5.5*max(0,light+.24)+(1 if stripe>1.4 else 0))
            if stripe>2 and light>.2:value=8
            if z<.24*r:value=max(4,min(8,value+3))
            if k in (3,7):value=1 if z>.19*r else 8
            d.point((cx+i,cy+j),min(8,value))
    if k in (3,7):
        d.ellipse((cx-r-1,cy-r-1,cx+r+1,cy+r+1),outline=7)
        glint(d,cx-int(r*.8),cy-int(r*.6),5)
    if ring:
        for off in tracks:
            d.line([(cx+int(2*r*cos(i/40)),cy+int(r*(.27*sin(i/40)-.44*cos(i/40)))+off) for i in range(127)],colors[off%3])
def ridge(im,k,base,width=384,city=True):
    d=ImageDraw.Draw(im);rng=Random(474+k)
    for j in range(3):
        x=-26
        y=base
        while x<width:
            dx=rng.randrange(24,78)
            top=base+19*j-rng.randrange(11,36)
            left=x+dx//2;u=left+rng.randrange(2,11)
            end=base+19*j+rng.randrange(-8,9)
            poly(d,10+j,x,y,left,top,u,top,x+dx,end,x+dx,224,x,224)
            poly(d,9+j,x,y,left,top,u,top,left-5,top+7,left-2,top+8,x+6,y+3)
            line(d,8 if not j else 10+j,left-8,top+6,left,top,u,top)
            x+=dx;y=end
        if not j and city:
            for x in range(22,width,39):
                y=base+rng.randint(0,10)
                for i in range(rng.randint(2,6)):
                    u=x+i*4;v=y-rng.randint(5,22)
                    rect(d,11,u,v,u+5,y+11);line(d,9,u,v,u,v+6)
                    line(d,12,u+4,v,u+4,y)
                    if i==1:
                        line(d,11,u,v-9,u,v)
                        d.point((u,v-9),15)
                    for a in range(v+2,y,4):line(d,14,u+1,a,u+2,a)
                d.arc((x-11,y-9,x+11,y+8),180,360,7)
                d.pieslice((x-10,y-8,x+10,y+8),180,360,10)
                line(d,8,x-9,y-1,x+9,y-1)
    return im

def landmark(im,k):
    d=ImageDraw.Draw(im)
    rng=Random(674+k)
    def rail(x,y,w,slope=0):
        for j in range(w):
            v=y+j*slope//w
            line(d,12,x+j,v,x+j,v+7)
            d.point((x+j,v),7)
            if j%6<4:d.point((x+j,v+2),10)
            if j%8==2:d.point((x+j,v+4),14)
            if j%36<5:line(d,11 if j%36==0 else 12,x+j,v+7,x+j,188)
    def tower(x,y,w):
        rect(d,12,x,y,x+w,190)
        rect(d,11,x+1,y+1,x+w//3,190)
        line(d,9,x,y+29,x,y,x+w,y)
        for j in range(y+3,175,7):
            line(d,10,x+2,j,x+w-2,j)
            for i in range(x+3,x+w-2,5):
                if rng.randint(0,10)<6:line(d,14,i,j+2,i+2,j+2)
    if k==0:
        # Night cafe and the little branch line that brought the crews.
        x,y=54,111
        tower(20,132,65)
        d.arc((34,93,68,126),170,363,10,width=4)
        d.arc((34,92,68,125),174,348,7)
        poly(d,11,68,119,79,111,88,110,88,113,84,114,72,130,62,130)
        line(d,8,66,121,79,110,88,110)
        d.ellipse((28,106,73,141),11,12)
        d.pieslice((29,106,71,141),171,270,9)
        d.arc((29,106,71,141),164,301,8)
        d.ellipse((38,104,64,110),10,7);orb(d,51,103,2,8)
        rect(d,12,23,128,78,144);line(d,7,23,128,78,128)
        label(im,132,'TEA',14,40)
        rail(0,149,138);rail(206,145,178,-21)
        for x in [285,344]:
            y=86 if x==285 else 76
            tower(x,y+35,17)
            line(d,12,x+8,y+37,x+8,y)
            d.chord((x-8,y+2,x+23,y+29),40,189,10,7)
            line(d,8,x+7,y+13,x+12,y+5)
    if k==1:
        for i in range(30):
            x=rng.randrange(384);v=rng.randrange(91,148)
            poly(d,11,x-16,176,x,v,x+7,v+3,x+23,176)
            poly(d,10,x-16,176,x,v,x+7,v+3,x+1,v+34)
            line(d,7,x-9,v+37,x,v,x+6,v+3)
        for x in [42,278]:
            tower(x,96,13);line(d,9,x-5,96,x+18,96)
        line(d,10,0,87,48,92,143,106,285,92,383,82)
        line(d,11,0,89,48,94,143,108,285,94,383,84)
        # The hanging cars now ride this cable as parallax sprites.
    if k==2:
        for x,h in [(13,82),(103,99),(199,108),(265,95),(323,87),(61,65),(295,59),(371,62)]:
            for j in range(3):
                line(d,10+j,x-1+j,h+9,x-1+j,188)
                line(d,11,x-1,h+70,x-1,184)
            for y,w in [(h+29,29),(h+16,22),(h,16)]:
                poly(d,11,x-w,y+20,x,y,x+w,y+20,x+5,y+36,x-9,y+33)
                poly(d,4,x-w,y+20,x,y,x+5,y+12,x-9,y+33)
                poly(d,5,x-w,y+20,x,y,x-8,y+16)
                poly(d,10,x+5,y+12,x+w,y+20,x+5,y+35)
                line(d,7,x-w,y+20,x,y,x+5,y+12,x-9,y+33)
                line(d,9,x-w,y+20,x+5,y+12,x+w,y+20)
                d.point((x+5,y+12),14)
    if k in (3,5):
        for x in [7,29,86,246,296,338]:
            y=rng.randrange(70,121)
            tower(x,y,13)
            for a in (y,y+9,y+19):
                rect(d,11,x-2,a,x+15,a+5);line(d,9,x-2,a,x+15,a)
                line(d,14,x-2,a+5,x+15,a+5)
            for i in range(4):
                u=x+7+i*4;v=y-6-i*5
                orb(d,u,v,i+4,3)
        if k==3:
            tower(44,94,37)
            poly(d,12,40,95,62,68,85,95)
            line(d,7,40,95,62,68,85,95)
            for r,c in [(16,10),(14,12),(12,6),(10,5)]:orb(d,62,103,r,c)
            for n in range(12):
                a=n*pi/6;d.point((62+int(10*cos(a)),103+int(10*sin(a))),8)
            line(d,12,62,103,68,106)
            rail(0,134,134);rail(189,131,195)
        else:
            for x in [60,315]:
                for j in range(0,125,8):
                    d.ellipse((x,j,x+3,j+8),outline=11)
                poly(d,12,x-16,122,x+20,122,x+14,148,x-10,148)
                d.ellipse((x-16,118,x+20,128),6,10)
                d.arc((x-13,121,x+16,127),180,360,8)
            for j in range(35):
                x=rng.randint(0,384);y=rng.randint(140,181)
                line(d,6,x,y,x+rng.randint(6,40),y)
    if k==4:
        # Deep Well: an inverted sky at the foot of the shaft.
        flip=im.crop((0,0,384,130)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        for j in range(0,88):
            im.paste(flip.crop((0,j,384,j+1)),(int(sin(j*.45)*2),136+j))
        for y in range(134,184,2):
            for x in range(rng.randrange(0,35),384,48):
                line(d,5 if y>139 else 7,x,y,x+rng.randrange(5,41),y)
        for x in [0,20,73,107,295,322,367]:
            y=rng.randrange(82,140)
            poly(d,12,x-12,186,x,y,x+6,y-6,x+12,181)
            line(d,10,x-12,186,x,y,x+6,y-6)
    if k==6:
        rail(0,100,90,7);rail(89,107,63,38);rail(184,141,49,-35);rail(232,106,152,-13)
        for x,y in [(34,50),(271,58)]:
            tower(x,y,11)
            for j in range(-3,4):line(d,10,x+6,y+2,x+32*j,98)
        for x in [151,185]:
            line(d,12,x,145,x+1,164,x+8,169)
            d.point((x+8,169),14)
    if k==7:
        for x in (44,291):
            tower(x,75,17)
            for a in range(75,141,15):
                line(d,9,x,a,x+17,a+13)
                line(d,14,x,a,x+17,a)
            line(d,11,x+8,73,x+8,58);orb(d,x+8,57,1,14)
        rail(0,141,155);rail(210,149,174,-11)
        for x in range(0,384,9):
            if x%4==1:line(d,14,x,148,x+2,148)
    return im

def valley(k):
    im,d=sky(k)
    cx,cy,r=[(155,87,43),(202,99,35),(143,78,32),(191,93,36),
             (225,91,52),(174,91,41),(208,99,29),(192,99,54)][k]
    planet(im,cx,cy,r,k,k in (1,4,6),quiet=k in (1,4))
    if k in (0,2,5):planet(im,cx+76,cy-24,10,k)
    ridge(im,k,152,city=k not in (2,4,6))
    landmark(im,k)
    # This strip of the far plane is always behind solid rock. Omit it
    # from the tile set. Allow four pixels for the reflection ripple.
    floor,roof=world.terrain(world.zones[k])
    for x in range(0,384,8):
        left=max(0,x-4);right=min(512,x+140)
        rect(d,0,x,0,x+7,min(roof[left:right]))
        rect(d,0,x,max(floor[left:right]),x+7,223)
    return im
def basalt():
    tex,d=box(64,32)
    rng=Random(457);rect(d,2,0,0,63,31)
    for j in range(4):
        for i in range(4):
            x=i*16+(j%2)*7;y=j*8
            for u in (x,x-64):
                c=rng.choice([2,2,3])
                poly(d,1,u,y+4,u+5,y,u+14,y,u+16,y+6,u+10,y+8,u+2,y+7)
                poly(d,c,u+1,y+4,u+5,y,u+14,y,u+10,y+5,u+2,y+7)
                line(d,c+1,u+1,y+4,u+5,y,u+10,y)
                line(d,2,u+13,y+2,u+11,y+6,u+13,y+5)
    return tex
def landing(im,x,y,r,i):
    d=ImageDraw.Draw(im);c=12 if not i else 9
    l=x-r;u=x+r
    rect(d,1,l,y,u,y+15)
    for j in range(l+1,u-6,8):
        line(d,4,j,y+11,j+5,y+5,j+8,y+5)
        line(d,3,j+2,y+6,j+7,y+11)
        line(d,2,j,y+13,j+4,y+13)
    rect(d,3,l,y,u,y+3);line(d,c+1,l,y,u,y)
    line(d,c,l,y+1,u,y+1);line(d,6,l,y+3,u,y+3)
    for side in (-1,1):
        a=x+side*(r-2)
        for j in range(0,r-11,6):line(d,1,a-side*j,y+1,a-side*(j+2),y+3)
        rect(d,1,a-2,y-4,a+2,y);rect(d,c+1,a-1,y-4,a+1,y-1)
        line(d,15,a-1,y-4,a+1,y-4)
    rect(d,1,x-7,y+2,x+7,y+13);line(d,c+1,x-6,y+4,x-6,y+10)
    line(d,c+1,x+6,y+4,x+6,y+10)
    label(im,y+4,'H12'[i],14 if not i else 11,x-3)

def strata(im,d,k,floor,ceiling):
    rng=Random(392+k)
    for j in range(45):
        x=rng.randint(0,511)
        top=j%3==0
        y=ceiling[x]-rng.randint(9,28) if top else floor[x]+rng.randint(11,38)
        if not 18<y<204:continue
        r=rng.randrange(3,11)
        if k in (1,2,4):
            # crystal seams
            for n in range(3):
                a=x+n*4
                h=rng.randint(4,r+5)
                tilt=(-4,1,6)[n]
                poly(d,1,a-3,y,a+tilt-2,y-h,a+tilt+1,y-h-3,a+tilt+3,y-h,a+3,y)
                poly(d,4,a-2,y,a+tilt-1,y-h,a+tilt+1,y-h-2,a+tilt+2,y-h,a+1,y)
                line(d,6,a-1,y-2,a+tilt,y-h)
                line(d,7,a+tilt-1,y-h,a+tilt+1,y-h-2)
        elif k in (3,5,7):
            # bright faults
            v=[(x-r,y),(x-3,y-3),(x+2,y-1),(x+r,y-6)]
            d.line(v,1,width=4);d.line(v,8,width=2);d.line(v,9)
            line(d,10,x-3,y-3,x+1,y-1)
        else:
            d.ellipse((x-r,y-r//2,x+r,y+r//2),1,4)
            d.arc((x-r+1,y-r//2+1,x+r-1,y+r//2),0,175,3)
    # Excavation works and recessed doors underneath the ferry pads.
    for i,(x,y,r) in enumerate(world.zones[k][2]):
        c=12 if i==0 else 9
        for side in [-1,1]:
            a=x+(r-6)*side
            rect(d,1,a-3,y+4,a+3,207)
            for xx,t in enumerate([4,6,4,3,2]):line(d,t,a-2+xx,y+4,a-2+xx,207)
            for j in range(y+15,208,12):
                rect(d,1,a-3,j,a+3,j+3);line(d,c,a-2,j+1,a+2,j+1)
        for j in range(4):
            v=y+14+j*4
            line(d,1,x-12+j,v,x+12-j,v)
            line(d,4,x-11+j,v+1,x+11-j,v+1)
            line(d,2,x-12+j,v+2,x+12-j,v+2)
            line(d,1,x,v,x,v+3)
    # Clip decorations exactly to the collidable silhouette.
    for x,(a,b) in enumerate(zip(ceiling,floor)):
        line(d,0,x,a+1,x,b-1)
        if k in (1,2,4):
            for i in range(3):
                d.point((x,b+i),7-i)
        if k in (3,5,7):
            if x%24<4:line(d,1,x,b+1,x,b+2)
    if k in (0,3,6,7):
        for x in range(100,505,64):
            y=ceiling[x]-10
            if y<18:continue
            rect(d,1,x-14,y-4,x+14,y+3)
            for n in range(-12,13,5):
                line(d,5,x+n,y-3,x+n+3,y)
                line(d,3,x+n,y-2,x+n+2,y)
            line(d,13,x-7,y+2,x+7,y+2)

def terrain_image(k):
    z=world.zones[k];floor,ceiling=world.terrain(z)
    im,d=box(512,224);tex=basalt()
    for x in range(0,512,64):
        for y in range(0,224,32):im.paste(tex,(x,y))
    for x,(a,b) in enumerate(zip(ceiling,floor)):
        line(d,0,x,a+1,x,b-1)
        for s,y in [(1,b),(-1,a)]:
            step=((x>>2)*7)%5
            line(d,4 if s>0 else 3,x,y,x,y+s*(4+step))
            line(d,5 if s>0 else 4,x,y,x,y+s*(1+step//2))
            d.point((x,y),6 if s>0 else 5)
            if x%8<3:d.point((x,y+s),7 if s>0 else 6)
    strata(im,d,k,floor,ceiling)
    for x,(a,b) in enumerate(zip(ceiling,floor)):line(d,0,x,a+1,x,b-1)
    for i,(x,y,r) in enumerate(z[2]):landing(im,x,y,r,i)
    for kind,x in z[-1]:
        y=floor[x] if kind==1 else ceiling[x]
        if kind==4:
            v=floor[x]
            rect(d,1,x-12,v,x+12,v+6)
            for j in range(-11,12,4):line(d,10,x+j,v+3,x+j+1,v)
            line(d,9,x-10,v,x+10,v)
            line(d,8,x-10,v+4,x+10,v+4)
        if kind==1:
            rect(d,1,x-9,y-1,x+9,y+6)
            for j in range(-8,9,4):line(d,9,x+j,y+3,x+j+2,y)
            line(d,10,x-6,y-1,x+6,y-1)
        else:
            rect(d,1,x-9,y-6,x+9,y+2)
            for j in range(-8,8,4):line(d,10,x+j,y-4,x+j+2,y)
            line(d,9,x-8,y+2,x+8,y+2)
    # Sealed bulkheads run from roof to floor. Reuse the same rivets
    # and yellow hazard tape so they read as solid at either end.
    wall,w=box(16,208)
    rect(w,1,0,0,15,207)
    for y in range(0,208,16):
        rect(w,3,1,y,8,y+14)
        rect(w,5,2,y,4,y+14)
        line(w,7,1,y,7,y)
        line(w,2,4,y+10,8,y+6)
        for dy in (3,11):rect(w,1,3,y+dy,4,y+dy+1)
        for i in range(16):
            for j in range(5):
                if (i+j)%8<4:w.point((10+j,y+i),10 if j<4 else 11)
        line(w,6,15,y,15,y+15)
    im.paste(wall,(0,16))
    im.paste(wall.transpose(Image.Transpose.FLIP_LEFT_RIGHT),(496,16))
    rect(d,1,0,0,511,15)
    line(d,12,0,16,511,16)
    return im
def local_props(k):
    if k==0:
        w,e=box(8,8)
        poly(e,7,0,2,1,1,2,1,3,2,4,2,5,1,6,1,7,2,7,3,4,6,3,6,0,3)
        line(e,15,1,2,2,2);yield 'HEART',w
    if k==1:
        w,e=box(24,24)
        line(e,12,11,0,11,10);line(e,9,12,0,12,10)
        rect(e,10,9,0,14,2);line(e,7,9,0,14,0)
        e.rounded_rectangle((0,9,22,22),3,12,9)
        line(e,7,3,9,19,9)
        for u in range(3,19,6):rect(e,14,u,11,u+3,15)
        line(e,10,3,19,19,19)
        yield 'TRAM',w
    if k==3:
        for i in range(2):
            w,e=box(16,16)
            for n in range(2):
                x=3+7*n
                line(e,9,x,2,x,12)
                rect(e,11,x-1,3,x+1,9)
                line(e,7,x,4,x,5)
            if i:
                line(e,7,0,2,13,13);line(e,7,1,12,13,2)
            yield 'PUNCH'+str(i),w
    if k==4:
        w,e=box(8,8)
        poly(e,14,0,3,3,1,5,3,7,2,7,6,5,4,3,6)
        line(e,7,1,3,4,3);e.point((2,3),1)
        yield 'FISH',w
for k in range(8):
    scene('ZONE'+str(k),valley(k),terrain_image(k),[skies[k],rocks[k],hull,pilot],props=local_props(k))

# Cut lettering for the cartridge, with a slanted horizon reflected
# in the brushed aluminium. The thermal label reuses this silhouette.
def wordmark():
    mask,d=box(271,34)
    x=0
    for letter in 'MOONSHIFT':
        def shape(color,*xy):
            d.polygon([(x+v+(32-y)//5,y) for v,y in zip(xy[::2],xy[1::2])],color)
        if letter=='M':
            shape(1,0,32,0,0,9,0,17,14,25,0,34,0,34,32,26,32,26,14,17,26,9,14,9,32)
            dx=35
        if letter=='O':
            shape(1,0,6,6,0,23,0,29,6,29,26,23,32,6,32,0,26)
            shape(0,8,10,11,7,18,7,21,10,21,22,18,25,11,25,8,22)
            dx=30
        if letter=='N':
            shape(1,0,32,0,0,9,0,21,18,21,0,29,0,29,32,20,32,8,14,8,32)
            dx=30
        if letter=='S':
            shape(1,0,32,0,25,18,25,20,23,20,20,6,20,0,15,0,6,6,0,28,0,28,7,10,7,8,9,8,12,22,12,28,17,28,26,22,32)
            dx=29
        if letter=='H':
            shape(1,0,32,0,0,8,0,8,12,20,12,20,0,28,0,28,32,20,32,20,20,8,20,8,32)
            dx=29
        if letter=='I':
            shape(1,0,32,0,0,8,0,8,32)
            dx=9
        if letter=='F':
            shape(1,0,32,0,0,25,0,25,7,8,7,8,13,21,13,21,20,8,20,8,32)
            dx=26
        if letter=='T':
            shape(1,0,0,27,0,27,7,18,7,18,32,9,32,9,7,0,7)
            dx=28
        x+=dx+2
    return mask.crop(mask.getbbox())
def logo(im,y0):
    mask=wordmark()
    mask.save(out/'wordmark.png')
    x0=(320-mask.width)//2
    d=ImageDraw.Draw(im)
    ink=mask.point(lambda v:255 if v else 0)
    for z,c in [(6,1),(5,2),(4,3),(2,1)]:
        for a,b in [(-2,0),(2,0),(0,2),(0,-2),(0,0)]:
            im.paste(c,(x0+a-z//2,y0+b+z,x0+a-z//2+mask.width,y0+b+z+mask.height),ink)
    for x in range(mask.width):
        for y in range(mask.height):
            def has(i,j):
                return 0<=i<mask.width and 0<=j<mask.height and mask.getpixel((i,j))
            if not has(x,y):continue
            c=[7,7,7,7,7,6,6,6,6,5,5,5,5,4,4,4,3,3,8,9,9,10,10,10,10,11,11,11,11,11,11,10,10][y]
            if (x+y)%81 in [0,1,5] and c in (4,5,6,9,10):c+=1
            if not has(x+1,y) or not has(x,y+1):c=4 if y<17 else 8
            if not has(x-1,y) or not has(x,y-1):c=7 if y<17 else 11
            d.point((x0+x,y0+y),c)
    for x,y in [(x0+39,1),(x0+152,27),(x0+234,0)]:glint(d,x,y0+y,4)

def ferry():
    im,d=box(112,96)
    # Antennas, navigation light and high-gain dish
    line(d,1,70,26,76,3);line(d,6,71,26,77,3);orb(d,77,3,2,9);orb(d,77,2,1,11)
    line(d,7,42,24,35,11);line(d,4,44,24,37,11)
    d.chord((20,-6,47,19),38,169,4,1)
    line(d,7,21,9,43,14);line(d,5,24,11,30,15,38,16)
    line(d,7,33,11,34,5);orb(d,34,5,1,10)
    # Nozzle
    poly(d,1,45,57,64,57,71,75,68,78,39,78,37,76)
    poly(d,4,47,59,61,59,68,75,40,75)
    for i in range(-3,4):line(d,6 if i<0 else 3,54+i*2,61,54+i*4,74)
    d.ellipse((38,72,69,78),1);d.ellipse((41,74,66,78),13);line(d,7,44,76,64,76)
    # Landing gear
    for s in (-1,1):
        def u(n):return 55+s*n
        for c,wid in [(1,6),(5,4),(7,1)]:
            d.line([(u(26),49),(u(44),84)],c,width=wid)
            d.line([(u(16),59),(u(43),82)],c,width=wid-1 if wid>1 else 1)
        line(d,10,u(34),61,u(42),78)
        for a,b in [(35,66),(42,81),(25,52)]:
            orb(d,u(a),b,3,1);orb(d,u(a),b,2,4);orb(d,u(a)-1,b,1,7)
        poly(d,1,u(36),85,u(50),85,u(54),90,u(51),92,u(35),92,u(34),90)
        line(d,7,u(36),86,u(50),86,u(53),90)
        line(d,10,u(36),88,u(50),88);line(d,4,u(35),90,u(52),90)
    # Capsule facets
    poly(d,1,23,46,23,32,39,15,68,15,84,31,84,49)
    poly(d,7,25,45,25,32,40,17,67,17,82,32,82,45)
    poly(d,5,62,17,67,17,82,32,82,45,68,45,68,31)
    poly(d,6,45,19,62,19,67,31,67,43,35,43,35,31)
    poly(d,4,68,19,80,32,80,36,69,31)
    line(d,3,25,33,35,33,44,20,63,20)
    # Two inset blue visors
    for x,wid in [(38,13),(53,12)]:
        poly(d,1,x,29,x+4,22,x+wid-1,22,x+wid,34,x,34)
        poly(d,12,x+1,30,x+5,23,x+wid-2,23,x+wid-1,31,x+1,31)
        line(d,13,x+2,29,x+5,24,x+wid-2,24)
        line(d,7,x+3,29,x+8,24);line(d,13,x+6,29,x+11,24)
        line(d,4,x,35,x+wid,35)
    for x in range(39,65,5):rect(d,3,x,38,x+2,39)
    rect(d,3,70,34,77,42);rect(d,4,71,35,76,41)
    for y in (36,38,40):line(d,2,72,y,76,y)
    # Gold foil service bay
    poly(d,1,19,42,87,42,92,48,92,59,83,65,28,65,17,59,17,47)
    poly(d,8,21,44,86,44,90,48,90,57,82,63,27,63,19,58,19,47)
    for i,x in enumerate([21,36,51,66,81]):
        w=12 if i<4 else 7
        y=45 if i<4 else 48
        rect(d,9,x,y,x+w,y+12)
        poly(d,10,x,y,x+w,y,x+w-4,y+8,x+2,y+12,x,y+7)
        poly(d,11,x,y,x+w-1,y,x+3,y+3,x+2,y+9)
        line(d,8,x,y+12,x+w,y+7,x+w-3,y+12)
        line(d,7,x,y,x+5,y)
        if i<4:line(d,4,x+1,60,x+w-1,60)
    for x in (15,84):
        d.rounded_rectangle((x,34,x+10,51),3,1)
        rect(d,4,x+1,37,x+9,49);rect(d,6,x+2,36,x+6,48)
        line(d,7,x+2,38,x+2,43);rect(d,9,x+1,44,x+9,46)
        line(d,10,x+2,44,x+6,44)
        rect(d,1,x+2,51,x+8,52)
    rect(d,1,43,47,60,58);rect(d,4,44,48,59,57)
    label(im,50,'03',7,44)
    return im
def paste(im,src,x,y):im.paste(src,(x,y),src.point(lambda c:255 if c else 0))
def poster():
    im,d=sky(0,320,140)
    planet(im,83,105,37,0,True)
    ridge(im,43,152,320)
    a,d=box(320,224)
    # Rocket plume, followed by the ship banked to starboard.
    poly(d,12,214,135,234,144,190,189)
    poly(d,13,216,137,230,142,201,173)
    poly(d,7,216,137,228,141,207,161)
    ship=ferry().rotate(-16)
    paste(a,ship,179,65)
    for x in range(0,320,8):
        top=169-int(20*((x-160)/160)**4)+int(1.9*sin(x*.28))
        rect(d,1,x,top,x+7,223)
        line(d,3,x,top,x+6,top)
        if x<46 or x>274:line(d,4,x,top+3,x+3,top+2)
    logo(a,27)
    for x in [31,226]:
        line(d,12,x,17,x+62,17)
        line(d,13,x+9,17,x+52,17)
        d.point((x+31,17),7)
    label(a,14,'M45 ARCADE / 03',11)
    a.save(out/"clean-front.png");im.save(out/"clean-sky.png")
    rect(d,1,97,147,221,164);rect(d,13,98,147,220,147)

    return im,a
titlepal='001 002 103 114 225 425 636 756 777 546 435 324 213 102 377 777'
poster_b,poster_a=poster()
scene('TITLE',poster_b,poster_a,[titlepal,hull,hull,pilot])
def backdrop(name,caption,footer=None):
    im,d=sky(0,320,189)
    planet(im,274,59,19,1,True)
    ridge(im,4,198,320)
    a,d=box(320,224)
    rect(d,1,14,26,305,188)
    for x in (14,305):line(d,4,x,26,x,188)
    for y in (26,188):line(d,12,14,y,305,y)
    for x in (14,302):
        for y in (25,187):rect(d,13,x,y,x+3,y+2)
    label(a,11,caption,11)
    if footer:
        rect(d,1,0,196,319,223);label(a,205,footer,7)
    return im,a,d

def panel(name,b,a):scene(name,b,a,[titlepal,hull,hull,pilot])
b,a,d=backdrop('GUIDE','LARK 03   /   FLIGHT SCHOOL','A NOTES  C TRAIN  B BACK  START GO')
for i,(button,s) in enumerate([
    ('A / UP','LAUNCH AND THRUST'),
    ('L / R','TILT   RELEASE TO LEVEL'),
    ('B','BRAKE AND HOVER'),
    ('B + L/R','HOLD TILT AND HEIGHT'),
    ('HOLD C','LAND   RELEASE THE D-PAD'),
    ('START','PAUSE AND OPTIONS')]):
    label(a,37+i*14,button,13,29);label(a,37+i*14,s,7,103)
line(d,4,28,119,291,119)
for j,msg in enumerate(['LAND SLOW AND LEVEL FOR FUEL.','PICK UP ONE OR BOTH MINERS.','RETURN TO THE BLUE H PAD.','BRING ALL 16 HOME.']):
    label(a,128+14*j,msg,[7,11,13,7][j])
panel('GUIDE',b,a)
b,a,d=backdrop('GUIDE2','NIGHT SHIFT   /   FIELD NOTES','A PAD   C TRAIN  B BACK  START GO')
for y,msg,c in [
 (37,'THE MINERS SANG ON THE RAIL HOME.',7),
 (50,'EACH VALLEY KEPT A NOTE.',7),
 (70,'FLY THROUGH A GOLD STAR TO LISTEN.',11),
 (83,'PAUSE. STAR LOG. C TO LISTEN.',13),
 (104,'EIGHT STARS COMPLETE THEIR SONG.',11),
 (125,'HOLD C OVER A PAD TO LAND.',7),
 (138,'A SOFT LANDING EARNS 500 EXTRA.',7),
 (158,'ON THE LAST RUN GET HOME BEFORE',13),
 (171,'THE EVACUATION CLOCK HITS ZERO.',13)]:label(a,y,msg,c)
panel('GUIDE2',b,a)
b,a,d=backdrop('JUKE','MICA   /   NIGHT RADIO','START  RETURN')
for i,s in enumerate(['<  CHANGE STATION  >','A  BOARD      B  BACK','C  MUSIC ON / OFF']):
    label(a,136+14*i,s,13 if i==0 else 7)
for x in (55,265):line(d,4,x,88,x,120)
# The old railway let the night driver take the cab home.
def railcab():
    im,d=box(24,24)
    rect(d,1,2,10,21,18)
    rect(d,1,3,4,12,14);rect(d,10,4,5,11,12)
    rect(d,1,5,6,10,11);rect(d,12,6,7,9,10)
    line(d,14,6,9,8,7);line(d,7,6,8,7,7)
    rect(d,1,1,2,14,5);rect(d,9,2,3,13,4);line(d,11,3,3,12,3)
    rect(d,1,16,5,19,12);rect(d,1,15,4,20,6)
    line(d,7,16,5,19,5);line(d,5,17,7,17,10)
    rect(d,8,3,12,20,16);rect(d,10,4,12,19,14)
    line(d,11,4,12,19,12)
    for x in (13,15,17):line(d,8,x,12,x,15)
    rect(d,11,20,11,21,14);line(d,7,21,11,21,13)
    rect(d,7,1,16,22,16)
    for x in (6,17):
        orb(d,x,18,4,1);orb(d,x,18,3,5);orb(d,x,18,2,2);orb(d,x,18,1,10)
    line(d,7,6,18,17,18)
    return im
scene('JUKE',b,a,[titlepal,hull,hull,pilot],props=[('CAB_BADGE',railcab())])

# The rail bridge has just broken above Shackleton Rift.
b,d=sky(1,320,124);planet(b,237,65,45,1,True);ridge(b,5,121,320)
a,d=box(320,224)
for flip in [False,True]:
    def sx(x):return 319-x if flip else x
    end=122 if flip else 143
    for x in range(6,end,32):
        rect(d,2,min(sx(x),sx(x+6)),102,max(sx(x),sx(x+6)),170)
        line(d,5,sx(x),104,sx(x),155)
        if x+30<end:
            line(d,3,sx(x+2),122,sx(x+32),152);line(d,3,sx(x+32),122,sx(x+2),152)
    for i in range(end):
        y=105+max(0,i-97)//(2 if flip else 3)
        x=sx(i)
        line(d,1,x,y,x,y+11);line(d,6,x,y,x,y+1)
        line(d,3,x,y+3,x,y+4);line(d,4,x,y+10,x,y+10)
        if i%8<5:line(d,10,x,y+6,x,y+7)
    for x in (23,54,85):
        line(d,1,sx(x),104,sx(x),87);line(d,6,sx(x+1),104,sx(x+1),87)
        line(d,1,sx(x),87,sx(x+12),87)
        line(d,11,sx(x+6),88,sx(x+12),88)
    for j in (0,8):line(d,1,sx(end-1),y+j,sx(end+11),y+18+j)
rect(d,1,0,150,319,223);line(d,13,0,150,319,150)
panel('INTRO',b,a)
b,d=sky(5,320,150);planet(b,78,85,40,7);ridge(b,39,170,320)
a,d=box(320,224)
for x in [67,235]:
    rect(d,1,x,52,x+17,184);rect(d,4,x+2,54,x+15,185)
    for y in range(54,184,12):
        rect(d,2,x+4,y,x+12,y+10);line(d,6,x+4,y,x+12,y+10)
    line(d,6,x+7,52,x+7,38);orb(d,x+7,38,2,9)
for y in (75,117):
    rect(d,1,77,y,238,y+8)
    for x in range(80,234,7):line(d,4,x,y+1,x+4,y+6)
for x in (40,207):
    rect(d,1,x,149,x+72,189);rect(d,3,x+1,151,x+71,186)
    for j in range(x+1,x+72,6):line(d,10,j,152,j+3,152)
rect(d,1,0,178,319,223);line(d,9,0,178,319,178)
scene('LAUNCH',b,a,[skies[7],hull,hull,pilot])
b,d=sky(1,320,162)
planet(b,163,133,111,0)
a,d=box(320,224)
for x in [0,292]:
    rect(d,1,x,0,x+27,140)
    for j in range(4):
        rect(d,4,x+6,j*32,x+22,j*32+28);rect(d,3,x+7,j*32+1,x+20,j*32+27)
        line(d,13,x+10,j*32+8,x+10,j*32+21)
rect(d,1,0,139,319,223)
for j in range(16):
    x=j*20;line(d,6,x,139,x+18,139);line(d,12,x,141,x+13,141)
# The last train. Sixteen gold windows for the night shift.
def railway():
    w,e=box(32,8)
    line(e,1,0,0,31,0);line(e,15,0,1,31,1);line(e,12,0,2,31,2)
    for x in range(0,32,8):line(e,13,x,3,x+4,6,x+8,3)
    line(e,12,0,7,31,7)
    yield 'SPAN',w
    for i in range(2):
        w,e=box(32,16)
        if i:
            poly(e,1,0,13,0,3,20,3,31,10,31,13)
            poly(e,13,1,12,1,4,20,4,30,10,30,12)
            poly(e,2,18,5,21,5,27,9,18,9)
            line(e,7,1,4,20,4,27,9);line(e,11,28,10,30,10)
            line(e,7,8,1,13,1,10,3)
        else:
            rect(e,1,0,3,31,13);rect(e,13,1,4,30,12)
            line(e,7,1,4,30,4);line(e,4,4,2,24,2)
        line(e,9,1,11,29,11);line(e,10,1,10,28,10)
        for x in (5,24):rect(e,1,x,13,x+4,15);line(e,5,x+1,14,x+3,14)
        for x in range(3,17 if i else 27,4):
            rect(e,2,x-1,5,x+2,9);rect(e,10,x,6,x+1,8);line(e,11,x,6,x+1,6)
        yield ('ENGINE' if i else 'COACH'),w
scene('HOME',b,a,[skies[0],hull,hull,pilot],props=railway())
b,a,d=backdrop('THANKS','M45 ARCADE   /   VOLUME ONE','START  RETURN')
for y,s,c in [(38,'01   STARBREAK',7),(52,'02   IONWAKE',13),(66,'03   MOONSHIFT',11),
              (90,'DISTORTIONS81   /   OPENAI CODEX',7),
              (106,'GENESIS   /   MEGA DRIVE   2026',13),
              (134,'FOR EVERYONE WHO KEEPS A LIGHT',11),
              (148,'ON FOR THE LAST SHIFT.',11),
              (171,'THANK YOU FOR PLAYING',7)]:
    label(a,y,s,c)
panel('THANKS',b,a)
for j,name in enumerate(('starbreak','ionwake','moonshift')):
    im=(Image.open('assets/'+name+'.png') if j<2 else Image.open(out/'TITLE.png').crop((0,0,320,224)).resize((224,152)).quantize(15))
    colors=im.getpalette()[:45]
    pal='000 '+' '.join(''.join(str(round(c/36.5)) for c in colors[i:i+3]) for i in range(0,45,3))
    b=image(320,224);b.paste(Image.frombytes('L',im.size,bytes(i+1 for i in im.tobytes())),(48,32))
    a,d=box(320,224)
    label(a,14,'M45   /   0'+str(j+1)+'   '+name.upper(),11)
    d.rectangle((45,29,274,186),outline=12)
    d.rectangle((47,31,272,184),outline=5)
    label(a,198,'<  TRILOGY  >     START  EXIT',7)
    scene('ARCHIVE'+str(j),b,a,[pal,hull,hull,pilot])
# Replace the radio portrait as the passenger crosses to the hatch.
# Each portrait is a 32px tile square with a suit-coloured collar.
def crew_portrait(n):
    im,d=box(32,32)
    rect(d,1,0,0,31,31)
    for y in range(1,32,3):line(d,2,1,y,30,y)
    orb(d,15,15,14,3)
    suit=13 if n&1 else 10
    species=['dog','fox','bear','hare','raccoon','owl','bulldog','frog',
             'seal','penguin','lion','wren','bat','badger','mouse','bee'][n]
    coat=[11,7,7,6,5,9,10,13,6,2,10,10,4,3,5,11][n]
    shadow=[9,5,5,4,3,8,8,12,4,1,9,8,2,1,3,9][n]
    def disc(x,y,r,c):
        orb(d,x,y,r+1,1);orb(d,x,y,r,c)
    def oval(x0,y0,x1,y1,c):
        d.ellipse((x0,y0,x1,y1),c)
    poly(d,4,1,31,4,28,10,25,21,25,27,28,30,31)
    poly(d,suit,2,31,7,27,14,30,19,30,25,27,29,31)
    if species=='lion':
        for x,y in [(6,10),(14,7),(23,9),(26,17),(22,23),(9,23),(5,17)]:disc(x,y,5,8)
    for r in (0,1):
        a=31 if r else 0
        def at(x):return abs(a-x)
        if species in ('fox','bat','badger','raccoon'):
            poly(d,1,at(3),16,at(1),0,at(5),0,at(14),8)
            poly(d,coat,at(4),14,at(2),1,at(4),1,at(12),9)
            poly(d,8 if species=='fox' else 12,at(5),11,at(4),4,at(10),9)
        if species in ('bear','mouse','lion','bulldog'):
            disc(at(6),8,6 if species=='mouse' else 5,shadow)
            orb(d,at(6),8,3,11 if species=='mouse' else coat)
        if species=='dog':
            oval(at(7)-5,7,at(7)+5,23,8)
        if species=='hare':
            oval(at(9)-4,0,at(9)+3,16,coat)
            oval(at(9)-2,2,at(9)+1,11,10)
        if species=='bee':
            line(d,1,at(12),8,at(9),2);disc(at(9),2,1,11)
        if species=='wren':
            poly(d,9,13,7,17,1,26,0,20,6)
    oval(3,5,28,28,1);oval(4,6,27,27,shadow);oval(5,6,26,25,coat)
    if species=='fox':
        poly(d,5,7,9,15,13,24,8,20,15,15,21,10,14)
    if species=='dog':
        oval(5,7,15,19,9);oval(2,8,6,21,8);oval(25,8,29,21,8)
    if species=='seal':oval(7,5,23,15,7)
    if species=='badger':
        poly(d,7,12,6,18,6,16,14,20,21,11,21,14,14)
    if species=='bee':
        line(d,8,6,11,25,11);rect(d,2,9,7,22,9)
    bird=species in ('wren','penguin','owl')
    for x in (10,21):
        if species in ('raccoon','badger','bat'):oval(x-5,11,x+5,19,2)
        if species=='frog':disc(x,9,5,13)
        if bird:oval(x-5,10,x+5,24,7)
        if species=='owl':disc(x,15,5,11)
        if species=='bulldog':oval(x-5,16,x+5,24,11)
        if species in ('dog','mouse','seal','bear','fox','badger','raccoon','lion','bat','hare'):
            oval(x-4,17,x+4,23,7)
        y=10 if species=='frog' else 15
        if species in ('raccoon','bat','badger'):orb(d,x,y,3,6)
        if species in ('seal','wren'):
            line(d,1,x-2,y+1,x-1,y-1,x+1,y-1,x+2,y+1)
        else:
            oval(x-2,y-2,x+2,y+2,1)
            line(d,13,x-1,y+1,x+1,y+1)
            line(d,7,x-1,y-2,x,y-2)
        if species in ('bulldog','lion','bear','raccoon'):
            line(d,1,x-3,10+(x>15),x+3,10+(x<15))
    if bird:
        poly(d,8,11,18,15,16,20,18,16,23)
        poly(d,10,11,18,16,17,19,18,16,21)
    elif species in ('frog','bee'):
        line(d,1,8,18,11,21,20,21,23,18)
        line(d,11,7,17,9,17);line(d,11,22,17,24,17)
    else:
        oval(10,17,21,25,7 if species!='bulldog' else 11)
        poly(d,1,12,18,19,18,16,21,15,21)
        line(d,5,14,18,15,18)
        line(d,2,12,21,13,22,15,21,18,22,19,21)
        if species=='hare':rect(d,1,13,22,18,25);rect(d,7,14,22,17,24)
        if species in ('seal','mouse','fox','bat'):
            for j in (0,2):
                line(d,3,2,20+j,8,19+j);line(d,3,23,19+j,29,20+j)
    if species in ('dog','owl','bee'):
        line(d,6,14,14,17,14)
        for x in (10,21):
            d.rounded_rectangle((x-4,11,x+4,19),2,outline=1)
            d.rounded_rectangle((x-3,12,x+3,18),2,outline=13 if n!=6 else 9)
            line(d,7,x-2,13,x,13);line(d,1,x,15,x,16)
    if species in ('penguin','seal','bulldog','raccoon'):
        oval(6,3,23,10,suit);rect(d,1,4,9,24,10)
        line(d,7,5,9,24,9);line(d,7,14,4,14,7)
    if species=='lion':
        poly(d,11,9,6,15,2,22,4,15,10,16,7)
    for x in (1,27):
        rect(d,1,x-1,15,x+3,23);rect(d,5,x,16,x+2,22)
        rect(d,suit,x,17,x+1,20)
    line(d,6,28,22,26,25,22,25)
    disc(22,25,1,14)
    line(d,7,9,27,13,29,18,29,22,27)
    return im

define('PORTRAIT_DATA',len(raw)//2)
proof=Image.new('P',(32*8,64))
proof.putpalette([int(c)*36 for rgb in pilot.split() for c in rgb])
for index in range(16):
    face=crew_portrait(index)
    for x in range(0,32,8):
        for y in range(0,32,8):raw.extend(tile(face,x,y))
    proof.paste(face,(index%8*32,index//8*32))
proof.resize((1024,256),Image.Resampling.NEAREST).save(out/'passengers.png')

# An old dispatch deck. The tape has one stop for each crew member.
b,a,d=backdrop('CALLS','LANTERN   /   LOST TRANSMISSIONS','<  CALL  >    A  PLAY    B  RADIO')
rect(d,2,26,37,293,106)
for x in (30,289):
    for y in (41,102):d.point((x,y),6)
for y in (46,93):line(d,4,94,y,276,y)
for x in (94,98,102):line(d,13,x,38,x+3,42)
rect(d,1,35,48,82,95)
for x in (35,82):
    for y in (48,95):
        line(d,13,x,y,x+(6 if x==35 else -6),y)
        line(d,13,x,y,x,y+(6 if y==48 else -6))
for x in (135,185):
    orb(d,x,163,16,3);orb(d,x,163,14,1);orb(d,x,163,11,4)
    orb(d,x,163,8,2);orb(d,x,163,3,1)
line(d,5,135,177,185,177)
for x in (45,223):
    for k in range(13):line(d,4 if k%4 else 13,x+k*4,160,x+k*4,164 if k%4 else 168)
scene('CALLS',b,a,[titlepal,hull,hull,pilot],props=[
    ('CONTACT'+str(i),crew_portrait(i)) for i in range(16)])
# Flight school uses the real home and first landing pad coordinates.
b,d=sky(0,320,155)
planet(b,170,112,24,0,True)
ridge(b,0,166,320)
a,d=box(320,224)
rect(d,1,0,0,319,57)
rect(d,1,0,181,319,223)
for y in (57,181):
    line(d,12,10,y,309,y)
    for x in (10,305):line(d,14,x,y,x+4,y)
for i,(x,y,r) in enumerate(world.zones[0][2][:2]):
    for side in (-1,1):
        col=x+side*(r-6)
        rect(d,2,col-3,y,col+3,180)
        line(d,5,col-1,y,col-1,180)
    landing(a,x,y,r,i)
for x in (12,307):
    line(d,3,x,65,x,155)
    for y in range(67,156,8):
        line(d,6 if y%32==3 else 4,x,y,x+(4 if x<160 else -4),y)
scene('SCHOOL',b,a,[skies[0],rocks[0],hull,pilot])
define('SCENES','{'+','.join(map(str,scenes))+'}')
define('CAB_DATA',len(raw)//2)
for i in range(7):
    im=railcab().rotate(-11.25*i)
    for x in range(0,24,8):
        for y in range(0,24,8):raw.extend(tile(im,x,y))
# Each step is a single VBlank palette transfer. Fade through indigo,
# keeping a sliver of moonlight as the warm cabin lights dim.
define('DUSK_DATA',len(raw)//2)
for offset in scenes:
    colors=[int.from_bytes(raw[j:j+2],'big') for j in range(2*offset,2*offset+128,2)]
    for level in range(8):
        for c in colors:
            r,g,b=[(c>>n)&7 for n in (1,5,9)]
            blue=b*level+min(level,7-level)*min(3,b)
            raw.extend(word(((r*level+2)//7)*2 + ((g*level+3)//7)*32 + min(7,(blue+3)//7)*512))
header.close()
(out/'art.bin').write_bytes(raw)
