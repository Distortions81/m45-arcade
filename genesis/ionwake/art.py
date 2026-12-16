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

# Sky, near scenery, player / cool light and enemy / hot light.
pilot='000 001 112 224 336 557 667 777 410 720 741 763 035 057 377 777'
hostile='000 001 102 214 425 647 757 777 400 710 730 754 210 740 766 777'
skies=[
 '001 012 123 234 345 456 567 667 547 646 745 754 764 775 776 777',
 '001 002 013 024 035 046 057 267 125 236 346 457 567 667 477 777',
 '001 102 212 313 424 535 646 757 632 743 754 765 776 777 766 777',
 '001 011 022 033 044 055 166 377 124 235 346 457 567 667 477 777']
lands=[
 '000 001 012 123 234 345 446 557 212 323 435 646 743 764 477 777',
 '000 001 002 013 024 035 057 267 112 224 325 546 714 746 477 777',
 '000 001 101 212 323 434 535 646 311 421 632 743 754 765 477 777',
 '000 001 012 123 134 145 256 377 112 224 335 446 635 757 477 777']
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
# Draw a cutaway of the courier in nose-up profile. The title screen
# and returning-home scene use the same engraved fuselage.
def courier():
    im,d=box(196,76)
    for y,x,r in [(57,34,33),(47,46,46),(51,24,20),(63,28,16),(41,58,28)]:
        poly(d,13,x-r,y+1,x+15,y-5,x+15,y+2)
        poly(d,14,x-r+8,y,x+15,y-4,x+9,y)
        line(d,7,x-6,y-1,x+13,y-3)
    poly(d,1,60,43,40,7,56,7,106,32,150,19,162,22,104,50)
    poly(d,4,60,38,43,8,55,8,94,30)
    poly(d,9,61,34,43,8,55,8,81,23)
    line(d,11,43,8,56,8,72,17)
    poly(d,6,65,36,54,25,91,26,114,33)
    poly(d,3,69,38,117,23,151,20,155,22,100,44)
    poly(d,1,31,49,66,34,83,33,107,24,116,23,127,13,140,10,153,11,161,14,193,11,189,17,146,36,114,44,75,60,35,62)
    poly(d,5,34,49,94,31,109,25,137,22,191,12,180,19,98,48,37,58)
    poly(d,7,38,47,90,31,112,25,135,24,187,13,163,22,116,32,54,50)
    poly(d,3,38,58,114,38,185,17,148,33,111,44,71,59,36,61)
    poly(d,9,100,31,112,24,160,15,191,12,178,18)
    line(d,11,109,25,160,15,191,12)
    poly(d,1,111,25,128,14,140,11,153,12,159,15)
    poly(d,12,117,23,129,14,140,12,152,13,155,15)
    poly(d,14,121,21,132,14,141,12,151,13,139,14)
    line(d,7,132,14,145,12)
    line(d,3,138,13,135,18)
    poly(d,1,45,43,58,37,101,28,106,30,95,36,49,50)
    poly(d,10,47,43,62,37,101,29,93,34)
    line(d,11,50,42,98,29)
    poly(d,2,26,52,50,44,79,40,78,49,31,61)
    poly(d,6,27,52,50,45,83,39,73,44)
    for x in range(32,68,6):
        y=53-(x-32)//4
        line(d,4,x,y,x+2,y+5)
    line(d,14,30,53,32,59)
    poly(d,1,24,75,80,41,131,30,101,53,50,74)
    poly(d,4,28,74,84,40,129,31,97,52,51,72)
    poly(d,6,28,73,84,40,129,31,78,54,50,71)
    poly(d,7,31,71,84,40,119,33,85,44)
    poly(d,9,28,73,51,60,72,58,50,71)
    line(d,11,30,72,53,59,73,56)
    line(d,3,58,65,81,52,105,43)
    for j in range(3):line(d,3,89+j*5,41-j,84+j*5,46-j)
    poly(d,1,67,63,72,56,109,49,128,49,102,56)
    poly(d,10,69,62,73,56,110,50,122,50,99,54)
    line(d,7,74,56,110,50,121,50)
    line(d,14,68,60,70,62)
    glint(d,150,12,4)
    return im

# Shared patterns. Player and banked wings, hull sheen and exhaust.
for k in range(3):
    im,d=box(32,16)
    poly(d,1,1,3,9,3,14,5,21,4,25,6,31,7,30,9,17,12,4,12)
    poly(d,3,2,4,15,6,24,6,29,8,15,11,3,11)
    poly(d,7,4,6,18,5,29,7,18,9,5,9)
    poly(d,9,3,7,13,6,14,7,3,10)
    poly(d,12,14,6,18,4,22,5,24,6)
    line(d,14,17,5,21,5)
    line(d,7,19,4,20,4)
    for u,v in [(1,0),(-1,15)]:
        h=(1 if k==1 else 4 if k==2 else 0)
        poly(d,1,4,v+h*u,9,v+h*u,19,v+7*u,10,v+7*u)
        poly(d,6,5,v+(h+1)*u,9,v+(h+1)*u,17,v+7*u,12,v+6*u)
        line(d,7,7,v+(h+1)*u,16,v+6*u)
        line(d,10,5,v+(h+1)*u,9,v+(h+1)*u)
        if h<2:line(d,9,6,v+(h+2)*u,10,v+(h+2)*u)
    line(d,14,2,6,2,9)
    if k==1:im=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    add('JET'+str(k),im)
for k in range(2):
    im,d=box(16,8)
    poly(d,13,2+k*5,4,13,1,15,2,15,5,13,6)
    poly(d,14,6+k*4,4,15,2,15,5)
    line(d,7,11+k*2,4,15,3);add('FIRE'+str(k),im)
for k in range(2):
    im,d=box(16,8)
    d.rounded_rectangle((0,1,15,6),3,13,1)
    rect(d,14,3,2,12,5);rect(d,7,5,3,13,4)
    if k:line(d,11,2,2,12,2);line(d,11,2,5,12,5)
    add('RAY'+str(k),im)
im,d=box(8,8)
for i,c in enumerate([1,9,11,7]):d.ellipse((i,i,7-i,7-i),c)
add('ORB',im)
im,d=box(8,8);glint(d,3,3);add('SPARK',im)
for k in range(6):
    im,d=box(24,24)
    r=[3,7,10,11,11,11][k]
    for j,c in enumerate([8,9,10,11,7]):
        if r>=j:orb(d,11,11,r-j,c)
    if k>=2:orb(d,11,11,2*k+1,0)
    for j in range(9):
        a=j*2*pi/9;k2=min(11,r+(j%3)-k%2)
        orb(d,11+int(k2*cos(a)),11+int(k2*sin(a)),max(0,3-k//2),[7,11,10,9][(k+j)%4])
    add('POP'+str(k),im)
for k in range(2):
    im,d=box(16,16);d.rounded_rectangle((0,0,15,15),5,1)
    d.rounded_rectangle((1,1,14,14),4,2,14 if not k else 11)
    if k:rect(d,11,6,3,9,12);rect(d,11,3,6,12,9)
    else:poly(d,14,4,11,7,3,12,3,9,7,12,7,5,13,7,9)
    add('CELL'+str(k),im)
for k in range(4):
    im,d=box(24,24)
    if k==0: # interceptor
        for y,v in [(1,1),(22,-1)]:
            poly(d,1,3,y+10*v,13,y+3*v,23,y,19,y+11*v)
            poly(d,4,6,y+10*v,14,y+4*v,21,y+2*v,18,y+10*v)
            poly(d,9,11,y+9*v,16,y+4*v,21,y+2*v,18,y+6*v)
            line(d,11,14,y+4*v,21,y+2*v)
        poly(d,1,0,11,13,7,20,10,20,14,12,16,0,13)
        poly(d,10,2,11,13,8,18,10,9,13)
        line(d,7,5,11,12,9);line(d,5,7,14,17,13)
    if k==1: # sentry
        for a in range(8):
            x=11+int(9*cos(a*pi/4));y=11+int(9*sin(a*pi/4))
            orb(d,x,y,2,1);orb(d,x,y,1,5)
        for i,c in enumerate([1,6,4,3,2,1,9,11,7]):orb(d,11,11,9-i,c)
        line(d,7,6,6,10,4)
    if k==2: # manta
        poly(d,1,0,3,10,3,22,10,22,14,10,21,0,21,6,12)
        poly(d,4,2,4,10,4,21,11,21,13,9,19,2,19,8,12)
        poly(d,6,2,4,10,4,17,9,8,7)
        line(d,5,3,18,15,14)
        for i,c in enumerate([1,9,10,11,7]):orb(d,10,11,5-i,c)
    if k==3: # hauler
        d.rounded_rectangle((0,2,23,21),6,1)
        d.rounded_rectangle((1,3,22,20),5,4,5)
        for y in [4,16]:
            rect(d,3,6,y,19,y+3);line(d,6,5,y,17,y)
            for x in range(10,21,4):line(d,10,x,y+1,x-2,y+3)
        rect(d,1,1,8,14,15);rect(d,9,2,9,12,14);rect(d,11,2,10,9,13)
        line(d,7,3,11,8,11)
    add('FOE'+str(k),im)
# Fonts for the HUD use all three light ramps.
for n in range(4):
    im,d=box(8,8);rect(d,1,0,0,7,7)
    if n:rect(d,[0,14,10,4][n],0,1,6,6);line(d,7 if n!=3 else 5,0,1,6,1)
    add('BAR'+str(n),im)
im,d=box(32,32)
for i in range(4):d.arc((1+i,1+i,30-i,30-i),120,246,14 if i==1 else 13)
add('ARC',im)
im,d=box(16,8)
poly(d,1,0,4,5,0,12,0,15,3,13,6,4,7)
poly(d,10,1,4,6,1,11,1,13,3,5,5)
line(d,7,6,1,11,1);line(d,14,4,5,12,4)
add('DRONE',im)
im,d=box(8,8)
poly(d,1,0,4,3,1,7,1,7,5,3,6)
line(d,14,2,3,7,2);line(d,7,3,4,7,3);add('DART',im)
for k in range(4):
    im,d=box(16,16)
    for j,c in enumerate([8,9,10,11,7]):
        d.ellipse((j,j,15-j,15-j),c)
    d.ellipse((k+2,4,10+k,11),1)
    d.ellipse((k+4,5,8+k,9),10);d.point((k+5,6),7)
    add('EYE'+str(k),im)
# Message fonts include an opaque background for legibility over terrain.
f=lettering(''.join(chr(c) for c in range(32,91)))
add('TYPE',f.point(lambda v:v if v else 1))
im,d=box(8,8);rect(d,1,0,0,7,7);line(d,13,0,0,7,0);add('EDGE',im)
im,d=box(8,8);rect(d,10,0,3,6,4);line(d,7,1,3,5,3);add('DASH',im)
# Mica, harbor radio operator. Draw the portrait in two expressions.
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
# Rescue capsule and amber locator arrows.
im,d=box(24,24)
d.rounded_rectangle((0,1,23,22),7,1)
d.rounded_rectangle((1,2,22,21),6,5)
d.rounded_rectangle((2,3,21,20),5,3)
for x in (1,19):
    rect(d,1,x,6,x+3,17);rect(d,10,x+1,7,x+2,16)
    line(d,7,x+1,8,x+2,8)
for i,c in enumerate([1,7,14,12,1]):d.ellipse((3+i,3+i,20-i,20-i),c)
poly(d,11,8,9,10,11,13,11,15,9,15,14,12,15,8,14)
d.point((10,13),1);d.point((13,13),1)
line(d,7,9,3,14,3);line(d,10,9,19,14,19)
add('POD',im)
im,d=box(8,8)
poly(d,1,0,0,7,0,7,3,4,7,3,7,0,3)
poly(d,11,1,1,6,1,6,3,4,5,3,5,1,3)
line(d,7,1,1,6,1)
add('FIND',im)
# Local threats animate in pairs. The subtypes follow sector order.
for k in range(4):
    for frame in range(2):
        im,d=box(24,24)
        if k==0: # port crane carrying a magnetic plow
            poly(d,1,0,4,9,0,22,4,22,19,9,23,0,19,3,16,3,7)
            poly(d,5,1,4,10,1,20,5,20,18,10,22,1,19,5,15,5,8)
            rect(d,2,7,5,22,18);rect(d,3,8,6,21,17)
            for x in [10,14,18]:
                line(d,10,x,7,x+2,10);line(d,9,x,13,x+2,16)
            rect(d,1,0,8,12,15);rect(d,9,1,9,10,14)
            rect(d,11 if frame else 10,2,10,7,13);line(d,7,2,11,6,11)
            line(d,7,3,4,9,2);line(d,6,3,19,9,21)
        if k==1: # ice
            pp=[(11+int(11*cos((i+frame*.5)*pi/3)),11+int(11*sin((i+frame*.5)*pi/3))) for i in range(6)]
            for j in range(6):
                p,q=pp[j],pp[(j+1)%6]
                d.polygon((p,q,(9,13)),(4,3,2,5,6,4)[j]);d.line((p,q),1)
            poly(d,7,6,10,10,4,15,6,10,7)
            poly(d,1,8,13,12,9,16,13,12,17)
            orb(d,12,13,2,11 if frame else 10)
        if k==2: # forge
            for j in range(8):
                x=11+int(8*cos(j*pi/4));y=11+int(8*sin(j*pi/4))
                orb(d,x,y,3,1);orb(d,x,y,2,10 if j%2==frame else 4)
            for j,c in enumerate([1,5,4,2,1,9,11,7]):orb(d,11,11,8-j,c)
        if k==3:
            for j in range(4):
                a=(j*2+frame)*pi/4
                def v(x,y):return (11+int(x*cos(a)-y*sin(a)),11+int(y*cos(a)+x*sin(a)))
                d.polygon([v(2,0),v(6,-7),v(11,-3),v(8,0),v(6,-3),v(3,4)],5,1)
                d.line((v(6,-6),v(9,-4)),6)
            for j,c in enumerate([1,4,1,9,11,7]):orb(d,11,11,5-j,c)
        add('LOCAL'+str(k)+str(frame),im)

bars=image(15*8,8)
for i in range(15):ImageDraw.Draw(bars).rectangle((i*8,0,i*8+7,7),i+1)
add('RAMP',bars)
define('SHARED',len(patterns))
print('shared',len(patterns))
from PIL import ImageFilter
raw=bytearray(b''.join(patterns))
scenes=[]
def scene(name,b,a,pal,pb=0,pa=1,boss=None):
    scenes.append(len(raw)//2)
    define('SC_'+name,len(scenes)-1)
    raw.extend(b''.join(palette(s) for s in pal))
    unique={bytes(32):0}
    extra=[]
    preview=Image.new('RGB',(512,224))
    def layer(im,bank):
        for y in range(0,224,8):
            p=bank if isinstance(bank,int) else bank[y//8]
            for x in range(0,512,8):
                v=tile(im,x,y)
                if v not in unique:
                    unique[v]=len(patterns)+len(extra)
                    extra.append(v)
                raw.extend(w((p<<13)|unique[v]))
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
    if boss:
        define('BOSS_'+name,len(patterns)+len(extra))
        for i,part in enumerate(boss):
            for x in range(0,part.width,8):
                for y in range(0,part.height,8):
                    extra.append(tile(part,x,y))
            q=part.copy();q.putpalette([int(c)*36 for rgb in pal[3].split() for c in rgb])
            preview.paste(q,(368+i%3*32,80+i//3*32),part.point(lambda c:255 if c else 0))
    print(name,len(extra)+len(patterns))
    assert len(extra)+len(patterns)<=1536
    raw.extend(w(16*len(extra)))
    raw.extend(b''.join(extra))
    preview.save(out/(name+'.png'))
def wordmark():
    im,d=box(320,64)
    # Each contour is laid out at cap height 36 and then sheared.
    paths=[
      (12,[(0,0,11,0,11,35,0,35)]),
      (39,[(0,7,7,0,38,0,38,28,31,35,0,35),(11,11,14,8,27,8,27,24,24,27,11,27)]),
      (40,[(0,0,12,0,28,20,28,0,39,0,39,35,27,35,11,16,11,35,0,35)]),
      (53,[(0,0,10,0,12,23,23,5,31,5,33,23,42,0,52,0,38,35,25,35,23,20,14,35,1,35)]),
      (41,[(0,35,12,0,35,0,40,35,29,35,28,29,14,29,11,35),(16,21,21,8,25,8,27,21)]),
      (38,[(0,0,11,0,11,14,15,14,25,0,37,0,23,18,37,35,24,35,14,22,11,22,11,35,0,35)]),
      (35,[(0,0,34,0,32,8,11,8,11,14,29,14,27,21,11,21,11,27,34,27,31,35,0,35)])]
    x=18
    for width,contours in paths:
        for j,coords in enumerate(contours):
            d.polygon([(x+u+(35-v)//3,10+v) for u,v in zip(coords[::2],coords[1::2])],int(not j))
        x+=width+3
    return im
def logo(a):
    mask=wordmark()
    outer=mask.filter(ImageFilter.MaxFilter(5))
    inner=mask.filter(ImageFilter.MinFilter(5))
    bevel=mask.filter(ImageFilter.MinFilter(3))
    for y,c in [(7,1),(5,2),(3,3),(0,1)]:
        a.paste(c,(0,14+y,320,78+y),outer.point(lambda v:v*255))
    for x in range(320):
        for y in range(8,48):
            if not mask.getpixel((x,y)):continue
            c=[7,7,6,6,6,6,6,14,14,14,14,14,14,13,13,13,12,12,8,8,9,9,9,10,10,10,10,11,11,11,11,11,7,7,7,7][y-10]
            if not inner.getpixel((x,y)): c=14 if y<28 else 11
            if not bevel.getpixel((x,y)):c=7 if not mask.getpixel((x-1,y-1)) else 4
            a.putpixel((x,14+y),c)
    d=ImageDraw.Draw(a)
    for x,y in [(43,24),(141,27),(244,60),(291,24)]:glint(d,x,y,5)
def skyfield(k,seed=99):
    rng=Random(seed)
    b,d=box(512,224)
    ramp=[[1,1,1,2,2,2,3,3,4,4,5,5,6,8,9,10,11,12,13,12,10,9,8,4,3,2,1,1],
          [1,1,1,1,1,1,1,1,2,2,2,2,3,3,3,4,4,4,5,5,5,6,7,5,4,3,2,1],
          [1,1,1,1,1,1,1,2,2,2,2,2,3,3,3,3,4,4,4,8,8,9,9,10,10,11,12,13],
          [1,1,1,1,2,2,2,3,3,3,4,4,4,4,5,5,5,5,5,5,4,4,4,3,3,3,2,1]][k]
    for y,c in enumerate(ramp):
        rect(d,c,0,y*8,511,y*8+7)
        if c!=ramp[y-1] and y:
            for x in range(0,512,4):
                d.point((x,y*8-1),c);d.point((x+2,y*8),ramp[y-1])
    for i in range(105):
        x,y=rng.randrange(512),rng.randrange(16,135 if not k else 180)
        if i%23==0:glint(d,x,y,2)
        else:d.point((x,y),rng.choice([5,6,7,14]))
    return b,d
def home():
    b,d=skyfield(0)
    for r,c in [(55,10),(50,11),(47,12),(44,13),(41,14),(37,15)]:orb(d,179,126,r,c)
    for i in range(4):
        y=129+6*i
        rect(d,11,128,y,235,y+i)
    rng=Random(8)
    for x in range(0,320,6):
        y=rng.randint(134,160)
        rect(d,3,x,y,x+5,169);line(d,4,x,y,x+5,y)
        if x%12==0:line(d,3,x+2,y,x+2,y-7);d.point((x+2,y-7),11)
    for x in range(0,320,16):
        y=rng.randint(143,160)
        rect(d,1,x,y,x+15,167)
        for i in range(3):line(d,9,x+3,y+i*4+1,x+7,y+i*4+1)
    rect(d,1,0,160,319,223)
    for i in range(160):
        x=rng.randrange(320);y=rng.randint(161,223)
        line(d,2 if abs(x-162)>40 else 3,x,y,x+rng.randint(1,25),y)
    a,t=box(320,224)
    jet=courier()
    a.paste(jet,(65,69),jet.point(lambda c:255 if c else 0))
    for j in range(12):
        x=rng.randrange(65);y=rng.randrange(84,147)
        line(t,14,x,y,x+29,y-6)
    logo(a)
    label(a,11,'M45   /   ARCADE     02',14)
    label(a,177,'PRESS START',7)
    label(a,192,'A GUIDE    B DEMO    C JUKEBOX',14)
    scene('TITLE',b,a,[skies[0],lands[0],pilot,hostile],0,2)
def finale():
    # The fleet emerges above a beacon on the approach to harbor.
    b,d=box(320,224)
    a,t=box(320,224)
    rng=Random(180)
    for y in range(224):
        c=[1,1,1,1,2,2,3,3,4,4,5,6,8,9,10,11,12,13,9,3,1][min(y//8,20)]
        line(d,c,0,y,319,y)
    for i in range(70):
        x=rng.randrange(320);y=rng.randrange(96)
        d.point((x,y),rng.choice([5,7,15]))
    for i,c in enumerate([11,12,13,14,15]):orb(d,235,130,31-i*2,c)
    for i in range(34):
        x=rng.randrange(320);y=rng.randint(100,145)
        line(d,9 if y<120 else 12,x,y,x+rng.randrange(9,80),y)
    for x in range(0,320,8):
        y=rng.randint(143,160);rect(d,3,x,y,x+8,165)
        line(d,4,x,y,x+7,y)
        if x%16:line(d,12,x+2,y+3,x+5,y+3)
    rect(d,1,0,160,319,223)
    for i in range(16):
        x=rng.randrange(320);y=rng.randint(148,159)
        rect(d,1,x,y,x+18,159)
        line(d,5,x,y,x+16,y)
    # Centered radio tower on the water's edge
    for x in [134,184]:
        poly(t,1,x-8,159,x,104,x+8,159)
        line(t,4,x,112,x,156)
        line(t,6,x-6,144,x+6,144)
        line(t,3,x,108,160,133)
        glint(t,x,107,3)
    rect(t,1,138,135,180,158)
    line(t,14,142,136,176,136)
    poly(t,2,151,153,156,93,163,93,168,153)
    for y in [111,124,147]:
        line(t,13,155,y,164,y);line(t,5,155,y+1,164,y+1)
    for i,c in enumerate([12,13,14,7]):orb(t,159,95,6-i,c)
    glint(t,159,95,17)
    label(a,11,'I O N W A K E    /    M 4 5',14)
    label(a,28,'FOUR BEACONS BURN AGAIN',7)
    label(a,41,'THE FLEET IS HOME',11)
    label(a,163,'M I S S I O N   C O M P L E T E',14)
    label(a,207,'START TO RETURN',7)
    scene('END',b,a,[skies[0],lands[0],pilot,hostile],0,2)
home();finale()


# Each sentinel has three independent 32px sections on each wing,
# a central armored spine, and a pulsing aperture over its core.
def guardian(k):
    a,d=box(96,96)
    if k==0: # Kestrel: swept gold wings
        poly(d,1,4,0,67,9,91,46,30,44)
        poly(d,3,7,2,64,11,88,43,34,43)
        poly(d,5,7,2,63,11,74,27,37,21)
        poly(d,6,9,3,51,10,60,15,21,9)
        poly(d,9,11,4,29,7,52,34,39,34)
        line(d,11,11,4,27,7,46,25)
        for i in range(3):
            x=36+i*9;y=11+i*2
            poly(d,1,x,y,x+6,y+1,x+13,y+10,x+7,y+8)
            line(d,4,x+3,y+3,x+8,y+4)
        poly(d,1,0,24,29,19,50,30,37,36,4,32)
        poly(d,9,2,25,26,20,44,29,32,31,6,31)
        poly(d,11,3,25,26,21,31,24)
        rect(d,2,6,27,19,30);line(d,7,7,28,17,28)
        for x in range(47,87,8):line(d,2,x,32,x+8,44)
    if k==1: # Mariner: segmented tentacles
        for y in [15,30]:
            for i in range(11):
                x=77-7*i;v=y+int((6 if y==15 else 4)*sin(.57*i))+max(0,5-i)*3
                for j,c in enumerate([1,4,5,3,2,1]):orb(d,x,v,7-j-i//4,c)
                orb(d,x-1,v-2,2,6 if i%2 else 10)
            poly(d,1,0,v-3,12,v-6,9,v+5,0,v+2)
            line(d,11,1,v,7,v-1)
        for i,c in enumerate([1,5,4,3,2,3]):orb(d,68,35,25-i,c)
        for i in range(6):line(d,5,58+i*4,17,67+i*4,34)
    if k==2: # Bastion: industrial carrier
        for i in range(2):
            y=i*17+2;x=22 if not i else 4
            d.rounded_rectangle((x,y,89,y+23),6,2,1,2)
            rect(d,4,x+7,y+2,82,y+11)
            line(d,6,x+7,y+2,82,y+2)
            rect(d,3,x+16,y+4,73,y+9)
            for j in range(x+17,68,6):
                line(d,10,j,y+4,j+3,y+8);line(d,9,j+1,y+4,j+4,y+8)
            rect(d,1,x,y+7,x+16,y+13)
            rect(d,10,x+1,y+8,x+13,y+11)
            line(d,7,x+1,y+8,x+10,y+8)
            for j in range(x+21,83,12):
                rect(d,1,j,y+12,j+9,y+14);line(d,5,j+1,y+13,j+6,y+13)
        rect(d,1,24,36,81,47);rect(d,4,26,38,79,47)
    if k==3: # Solstice: eclipse ring
        for i,c in enumerate([1,6,4,3,1,11,9,1,5,3,4,2,1,0]):orb(d,48,47,46-i,c)
        for j in range(9):
            a1=(j+0.5)*pi/9
            x=48+int(39*cos(a1));y=47-int(39*sin(a1))
            for i,c in enumerate([1,4,5,1,10,11]):orb(d,x,y,6-i,c)
        poly(d,1,17,3,43,23,75,20,60,40,34,40)
        poly(d,5,21,8,43,25,71,22,58,38,36,38)
        poly(d,9,26,14,45,28,64,26,44,34)
        line(d,11,25,13,45,27,61,25)
    # central pattern (32px high) remains intact as wings travel
    poly(d,1,9,46,33,27,65,21,95,36,87,47)
    poly(d,4,11,47,34,28,63,23,92,36,84,47)
    poly(d,6,20,40,37,27,64,23,76,29,45,30)
    for i in range(4):
        x=59+i*7
        poly(d,1,x,31+i,x+5,31+i,x+11,46,x+6,46)
        line(d,5,x+1,32+i,x+6,44)
    for j,c in enumerate([1,6,5,4,3,2,1,10,9,8,1,1,9,10,11,7]):
        orb(d,38,47,19-j,c)
    for i in range(6):
        x=38+int(16*cos(i*pi/5));y=47-int(16*sin(i*pi/5))
        orb(d,x,y,2,1);orb(d,x,y,1,11)
    a.paste(a.crop((0,0,96,48)).transpose(Image.Transpose.FLIP_TOP_BOTTOM),(0,48))
    return [a.crop((x,y,x+32,y+32)) for y in (0,32,64) for x in (0,32,64)]
def decorate(k,d):
    rng=Random(611)
    if k==0:
        # Cranes, a distant skyway and aircraft trails over the city.
        for x in [10,124,334,419]:
            y=rng.randint(136,148)
            line(d,3,x,y,x,y+27);line(d,4,x-1,y,x-1,y+25)
            line(d,3,x-7,y,x+24,y);line(d,4,x-7,y-1,x+24,y-1)
            line(d,3,x-4,y,x+3,y-8,x+21,y)
            line(d,3,x+19,y,x+19,y+12)
            rect(d,3,x-4,y+2,x+4,y+4)
            d.point((x+3,y-8),15)
        for x in range(0,512,32):
            poly(d,3,x,176,x+4,176,x+3,183,x+1,183)
            line(d,3,x,176,x+13,184);line(d,3,x+31,176,x+19,184)
        line(d,3,0,175,511,175);line(d,6,0,174,511,174)
        for x,y in [(84,86),(292,71),(342,64),(489,108)]:
            line(d,6,x-38,y+6,x,y)
            line(d,7,x-12,y+2,x,y)
            line(d,15,x-2,y,x+2,y)
    if k==1:
        # Aurora bands, layered cliffs, and glacial crevasses.
        for x in range(512):
            y=70+int(15*sin(x*pi/128)+7*sin(x*pi/32))
            if 196<=x<=330 or 83<x<117:continue
            fade=min(24,abs(196-x),abs(330-x),abs(83-x),abs(117-x))
            if fade<4:continue
            h=(10+int(7*cos(x*pi/64)))*fade//24
            line(d,2,x,y-h-fade//3,x,y-2)
            if x%4!=2:line(d,3,x,y-h,x,y-1)
            if x%7==0:line(d,3,x,y-h-fade//4,x,y-1)
            d.point((x,y),4 if fade>10 else 3)
        for x in range(0,512,64):
            h=rng.randint(128,157)
            poly(d,4,x-35,183,x+6,h,x+30,h+28,x+35,h+25,x+64,183)
            poly(d,6,x-35,183,x+6,h,x+3,h+17,x-6,h+21,x-8,h+31)
            poly(d,7,x-19,h+33,x+6,h,x+13,h+10,x+5,h+7,x+3,h+12,x+1,h+9)
            line(d,5,x+9,h+10,x+19,h+25)
            poly(d,2,x,183,x+11,h+20,x+18,h+35,x+24,h+29,x+44,183)
        rect(d,3,0,184,511,206)
        for i in range(70):
            x,y=rng.randrange(512),rng.randint(184,206)
            line(d,4 if i%3 else 6,x,y,x+rng.randint(3,27),y)
    if k==2:
        # Deep refinery. Hanging machinery and molten channels.
        for x in (38,126,298,392,485):
            y=rng.randint(52,96)
            line(d,2,x,24,x,y);line(d,3,x+2,24,x+2,y)
            for v in range(27,y,7):line(d,4,x-1,v,x+3,v)
            poly(d,2,x-7,y,x+8,y,x+4,y+10,x-4,y+10)
            line(d,3,x-6,y+1,x+7,y+1);line(d,9,x-3,y+9,x+3,y+9)
            line(d,8,x,y+12,x,y+18)
        for x in (8,85,209,263,345,421):
            y=rng.randint(120,159)
            rect(d,2,x,y,x+8,183);line(d,4,x+1,y,x+1,183)
            for n in range(y+7,175,12):rect(d,3,x-1,n,x+9,n+2)
            rect(d,2,x-2,y-3,x+10,y);line(d,9,x,y-3,x+8,y-3)
            for i in range(8):
                dx=x+rng.randint(-6,10);dy=y-rng.randint(5,23)
                line(d,8,dx,dy,dx,dy+1)
        rect(d,9,0,184,511,207)
        for i in range(150):
            x,y=rng.randrange(512),rng.randint(184,207)
            line(d,rng.choice([8,10,11]),x,y,x+rng.randint(1,17),y)
    if k==3:
        for i in range(16):
            a=i*pi/8
            x=248+int(71*cos(a));y=105+int(71*sin(a))
            orb(d,x,y,5,3);orb(d,x,y,3,6);orb(d,x,y,2,1);d.point((x,y),14)
            d.arc((171,28,325,182),i*22.5+1,i*22.5+17,6)
        for x in range(0,512,40):
            y=rng.randrange(137,171)
            if 174<x<325:y=172
            poly(d,2,x-9,184,x,y,x+8,184)
            line(d,6,x,y+2,x+1,182)
            d.point((x,y),14)
        for x in (34,151,378,464):
            y=rng.randint(65,119)
            poly(d,2,x-2,y-31,x-7,y,x,y+27,x+7,y)
            poly(d,4,x-2,y-31,x,y,x,y+27,x+7,y)
            line(d,6,x-1,y-19,x+1,y+10);orb(d,x,y,3,2);orb(d,x,y,1,7)
        for y in range(184,208):
            line(d,2 if y%4 else 4,0,y,511,y)

def world(k):
    rng=Random(511+k)
    b,d=skyfield(k)
    a,t=box(512,224)
    # The strips in plane B have aligned edges for independent scrolling.
    if k==0:
        for r,c in [(33,10),(31,11),(28,12),(25,13),(23,14),(21,15)]:orb(d,242,113,r,c)
        for i in range(3):line(d,11,213,121+i*5,276,121+i*5)
        for j in range(18):
            x,y=rng.randint(0,475),rng.randint(60,139)
            z=rng.randint(22,70)
            line(d,8,x,y,x+z,y);line(d,9,x+8,y+1,x+z-4,y+1)
        for x in range(0,512,8):
            y=rng.randint(151,176)
            rect(d,4,x,y,x+7,192)
            line(d,5,x,y,x+6,y)
            if rng.randrange(4)==0:line(d,4,x+2,y-9,x+2,y);d.point((x+2,y-9),14)
        rect(d,3,0,184,511,223)
        for j in range(95):
            x,y=rng.randrange(512),rng.randint(184,222)
            line(d,5,x,y,x+rng.randint(1,17),y)
    if k==1:
        for x,y,r in [(267,67,34),(99,112,12)]:
            for i,c in enumerate([7,6,5,4,3,2]):
                orb(d,x,y,r-i,c)
            for i in range(r):
                p=int(sqrt(r*r-i*i))
                line(d,4 if i%5 else 5,x-p,y+i,x-p+4,y+i)
        for j in range(5):
            x=262+j;y=64+j
            d.arc((x-59,y-10,x+59,y+13),0,180,11 if j==2 else 5)
        for x in range(-16,520,36):
            y=rng.randint(146,182)
            poly(d,3,x,186,x+29,y,x+66,188)
            poly(d,6,x,185,x+29,y,x+11,184)
        rect(d,2,0,186,511,223)
    if k==2:
        for x in range(0,505,62):
            y=rng.randrange(26,80)
            poly(d,2,x,0,x+27,y,x+48,0)
            line(d,4,x+27,y,x+43,0)
        for i in range(12):
            x=rng.randrange(512);y=rng.randint(140,175)
            orb(d,x,y,6,8);orb(d,x,y,4,9)
        for x in range(0,512,32):
            y=rng.randint(122,179)
            poly(d,2,x,193,x+13,y+20,x+18,y,x+38,180,x+42,200)
            poly(d,8,x+18,y,x+23,y+32,x+38,180)
            line(d,9,x+19,y+7,x+34,177)
        rect(d,8,0,192,511,223)
        for x in range(0,512,4):line(d,10,x,193,x+1,193)
    if k==3:
        for j in range(6):
            x=j*88
            poly(d,3,x,24,x+4,24,x+64,176,x+46,176)
            line(d,5,x+3,24,x+61,175)
        for r,c in [(65,5),(61,6),(58,7),(55,14),(54,7),(53,5),(52,2),(50,1)]:orb(d,248,105,r,c)
        for i in range(40):
            angle=i*pi/20
            x=248+int(57*cos(angle));y=105+int(57*sin(angle))
            orb(d,x,y,1,14)
        line(d,7,118,106,198,106);line(d,7,298,106,430,106);glint(d,194,105,5)
        rect(d,3,0,176,511,223)
    decorate(k,d)
    # Repeating foreground silhouettes and warning lamps move faster.
    unit,u=box(256,224)
    for x in range(0,256,16):
        y=rng.randint(184,214)
        if k==0:
            rect(u,1,x,y,x+15,223)
            rect(u,2,x+1,y+1,x+12,223)
            for v in range(y+4,224,5):
                line(u,5 if v%3 else 13,x+3,v,x+6,v)
                line(u,4,x+9,v,x+10,v)
            if x%48==0:
                line(u,1,x+4,y-12,x+4,y);u.point((x+4,y-12),13)
        if k==1:
            poly(u,1,x,223,x+6,y,x+23,223)
            poly(u,4,x,223,x+6,y,x+9,y+18)
            line(u,7,x+1,219,x+6,y)
        if k==2:
            rect(u,1,x,y,x+15,223);line(u,9,x,y,x+15,y)
            for v in range(y+2,220,6):rect(u,3,x+3,v,x+12,v+3)
            y=42-(x%48)//4
            rect(u,1,x,24,x+15,y);line(u,10,x,y,x+15,y)
            line(u,4,x+1,y-2,x+14,y-2)
        if k==3:
            poly(u,1,x,223,x+7,y,x+14,223)
            line(u,5,x+7,y+3,x+7,223)
            line(u,7,x+7,y+3,x+7,y+6)
    for x in (35,163):
        if k in (0,2):
            rect(u,1,x,169,x+3,221);rect(u,3,x+1,172,x+2,210)
            rect(u,1,x-3,178,x+6,180);line(u,13,x,168,x+3,168)
    for x in (0,256):a.paste(unit,(x,0))
    for i in range(25):
        x,y=rng.randrange(512),rng.randrange(25,78)
        line(t,6,x,y,x+2,y)
    rect(t,1,0,0,511,23);line(t,3,0,21,511,21)
    rect(t,1,0,208,511,223)
    en=[hostile,hostile.replace('214 425 647 757','124 236 457 677'),
        hostile.replace('214 425 647 757','212 433 654 776'),
        hostile.replace('214 425 647 757','133 255 477 677')][k]
    scene('ZONE'+str(k),b,a,[skies[k],lands[k],pilot,en],0,1,guardian(k))
for k in range(4):world(k)
for menu in ['GUIDE','JUKE']:
    b,d=skyfield(1,701)
    a,t=box(320,224)
    for i in range(14):
        x=i*26
        line(d,3,x,189,x+6,174,x+32,174)
        line(d,5,x,186,x+6,171,x+32,171)
    for y in (8,205):
        for i in range(18):
            x=i*16+15
            poly(t,13,x,y,x+11,y,x+8,y+4,x-3,y+4)
    label(a,21,'I O N W A K E',7)
    rect(d,1,21,36,298,191)
    line(d,5,20,187,20,42,26,36,293,36)
    line(d,6,299,39,299,184,292,191,25,191)
    if menu=='GUIDE':
        for y,s,c in [
          (45,'COURIER 07   /   FLIGHT MANUAL',11),
          (63,'RELIGHT ALL FOUR BEACONS',14),
          (75,'STRIKE THE GUARDIANS IN THE EYE',7),
          (93,'A   FIRE     B   FOCUS + FIRE',7),
          (105,'C   PULSE    START   PAUSE',7),
          (121,'CLOSE DODGES FEED THE PULSE',14),
          (139,'DRONE         REPAIR',7),
          (156,'SAVE THE FOUR ESCAPE PODS',11),
          (176,'START  LAUNCH      A  BACK',7)]:label(a,y,s,c)
    else:
        label(a,45,'FM   /   FLIGHT RECORDER',11)
        label(a,65,'<    SELECT TRACK    >',14)
        label(a,140,'A  PICKUP    B  PULSE    C  MUTE',7)
        label(a,174,'START  RETURN TO TITLE',7)
    scene(menu,b,a,[skies[1],lands[1],pilot,hostile],0,2)
define('SCENES','{'+','.join(map(str,scenes))+'}')
header.close()
(out/'art.bin').write_bytes(raw)
