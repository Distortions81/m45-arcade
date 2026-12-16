"""Printed material made directly from the cartridge graphics. Requires
Pillow, ReportLab, Space Grotesk and IBM Plex Mono (Ubuntu font paths)."""
from pathlib import Path
from struct import unpack_from
import re
from PIL import Image
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.units import mm

build=Path("build")
dest=Path("release")
dest.mkdir(exist_ok=True)
rom=(build/'ionwake.bin').read_bytes()
check=f"{unpack_from('>H',rom,0x18e)[0]:04X}"
sha=(build/'SHA256SUMS').read_text().split()[0]
blob=(build/'art.bin').read_bytes()
header=(build/'art.h').read_text()
tiles={k:int(v) for k,v in re.findall(r"#define (\w+) (\d+)",header)}
offsets=[int(v) for v in header.split('SCENES {')[1].split('}')[0].split(',')]
def sprite(name,w,h,bank=2,scene=0):
    colors=unpack_from('>16H',blob,2*offsets[scene]+32*bank)
    pal=[tuple(((n>>shift)&7)*36 for shift in (1,5,9))+(255 if i else 0,) for i,n in enumerate(colors)]
    im=Image.new('RGBA',(8*w,8*h))
    for x in range(w*8):
        for y in range(h*8):
            i=tiles[name]+h*(x//8)+y//8
            n=blob[32*i+4*(y%8)+(x//2)%4]
            im.putpixel((x,y),pal[n%16 if x%2 else n>>4])
    return im
def art(name):return Image.open(build/(name+'.png')).convert('RGB')
title=art('TITLE').crop((0,0,320,160))
base=Path('/usr/share/fonts/truetype')
for n,f in [('r','space-grotesk/SpaceGrotesk-Regular'),('b','space-grotesk/SpaceGrotesk-Bold'),
            ('m','ibm-plex/IBMPlexMono-Medium'),('mb','ibm-plex/IBMPlexMono-Bold')]:
    pdfmetrics.registerFont(TTFont(n,str(base/(f+'.ttf'))))
pdf=Canvas(str(dest/'Ionwake-Field-Guide.pdf'),pagesize=(612,792),invariant=1,pageCompression=1)
pdf.setTitle('IONWAKE  /  Flight manual and cartridge labels')
pdf.setAuthor('M45 Arcade')
ink='#0F1934';cyan='#53E8F1';orange='#FF602E';red='#B93F1A';teal='#006B77'
paper='#FCFAF4';light='#DAE4E7';grey='#415166';white='#FFFFFF'
def rect(x,y,w,h,c):
    pdf.setFillColor(HexColor(c));pdf.rect(x,792-y-h,w,h,stroke=0,fill=1)
def line(x,y,u,v,c=light,thickness=1):
    pdf.setStrokeColor(HexColor(c));pdf.setLineWidth(thickness);pdf.line(x,792-y,u,792-v)
def text(x,y,s,sz=11,f='r',col=ink,align='l',limit=0):
    pdf.setFillColor(HexColor(col));pdf.setFont(f,sz)
    if limit:assert pdf.stringWidth(s,f,sz)<limit,(s,pdf.stringWidth(s,f,sz),limit)
    {'l':pdf.drawString,'r':pdf.drawRightString,'c':pdf.drawCentredString}[align](x,792-y,s)
def lines(x,y,items,sz=11.5,dy=16,col=ink,limit=0):
    for n,s in enumerate(items):text(x,y+n*dy,s,sz,'r',col,limit=limit)
def pic(im,x,y,w,h=None):
    if not h:h=w*im.height/im.width
    scale=max(1,int(4*w/im.width))
    indexed=im.resize((im.width*scale,im.height*scale),Image.Resampling.NEAREST)
    pdf.drawImage(ImageReader(indexed),x,792-y-h,w,h,mask='auto')
def slashes(x,y,n,col):
    for i in range(n):
        u=x+9*i
        line(u,y+9,u+5,y,col,4)
def page(num,head):
    rect(0,0,612,792,paper)
    slashes(40,30,4,orange)
    text(87,39,'M45   /   ARCADE   02',10,'mb')
    text(572,39,head,10,'mb',teal,'r')
    line(40,740,572,740,ink,1.2)
    text(40,759,'IONWAKE     /     GENESIS + MEGA DRIVE',9,'mb')
    text(572,759,f'FLIGHT MANUAL     0{num} / 03',9,'m',grey,'r')
def tag(x,y,s,w=37):
    rect(x,y-14,w,20,ink)
    text(x+w/2,y,s,10,'mb',cyan,'c')
def section(y,s):
    text(40,y,s,23,'b')
    line(40,y+10,572,y+10,ink,1.1)
page(1,'COURIER 07     /     FLIGHT CONTROLS')
pic(title,40,57,532)
rect(40,323,532,5,orange)
pic(sprite('MICA0',5,5),40,350,62)
text(117,361,'MICA     /     HARBOR RADIO',10,'mb',teal)
lines(117,382,['“All four beacons went dark. The fleet is waiting for a light to follow.',
               'Take the courier up, find the missing crews and bring everyone home.”'],12,17,ink,455)
section(457,'Take the controls')
rows=[('D-PAD','Fly in eight directions. Stay left to give yourself room to react.'),
      ('A','Hold for fast movement and automatic fire. Drones spread their shots.'),
      ('B','Hold to slow down and concentrate fire on a guardian’s eye.'),
      ('C','Tap when the C meter is gold to clear shots and send out a pulse.'),
      ('START','Pause or resume. While paused, C toggles sound and A exits to title.')]
for i,(key,desc) in enumerate(rows):
    y=495+32*i
    tag(40,y,key,57);text(109,y,desc,11.8,limit=462)
rect(40,653,532,64,ink)
text(55,673,'ON THE TITLE SCREEN',10,'mb',cyan)
text(55,690,'Left / Right   mode       Start   launch       A   guide       B   demo',10.8,'m',white)
text(55,705,'C   jukebox       Down   cart check       Any button   leave demo',10.8,'m',white)
pdf.showPage()
page(2,'THE BEACON ROUTE     /     FOUR SECTORS')
text(40,86,'Four lights to guide the fleet',29,'b')
text(40,107,'Watch for the distress call in each sector. Fly into the capsule marked by a gold arrow.',11.6,limit=532)
for j,(stage,boss,one,two) in enumerate([
    ('Sundown Port','KESTREL','The dashed line marks the dive. Move above or below it,','then follow the eye as Kestrel pulls back.'),
    ('Glass Tide','MARINER','Slip between the crystals. When Mariner sends in escorts,','use spread fire to clear them before focusing on the eye.'),
    ('Cinder Vault','BASTION','The twin forges fire diagonally. At the guardian, watch for','two marked lanes and a third stream at low health.'),
    ('Halo Engine','SOLSTICE','Leave space to dodge the spiraling formation. Save a full','pulse for the fans of shots around the eclipse.')]):
    y=127+100*j
    panel=art('ZONE'+str(j)).crop((328,75,504,181))
    pic(panel,40,y,148)
    text(205,y+14,f'0{j+1}    /    {boss}',10,'mb',red)
    text(205,y+38,stage,19,'b')
    lines(205,y+58,[one,two],11.5,15,ink,365)
    if j<3:line(205,y+89,572,y+89)
section(559,'Cargo and scoring')
for i,(im,label,desc) in enumerate([
    (sprite('CELL0',2,2),'Drone','Adds a wingmate, up to two. Each hit costs one drone.'),
    (sprite('CELL1',2,2),'Repair','Restores one hull point. Spare pickups give energy and points.'),
    (sprite('POD',3,3),'Rescue','Restores one hull point, fills C and earns 5,000 points.')]):
    y=599+i*34
    pic(im,40,y-17,23)
    text(76,y,label,12,'b',teal)
    text(141,y,desc,11.5,limit=429)
lines(40,696,['Chain four quick defeats to raise your multiplier. It tops out at x5 after sixteen.',
              'A close dodge adds 50 points and charges C. Save all four crews for the full flyover.'],11.6,16,grey,532)
pdf.showPage()
page(3,'ARCHIVE COPY     /     PRINT AT 100%')
text(40,86,'Cartridge record',29,'b')
text(40,110,'M45-02      /      IONWAKE      /      REV 1.0      /      DEC 2026',11,'mb',teal)
line(40,124,572,124,ink,1.2)
for i,(k,v) in enumerate([('DEVICE','M27C322     /     2M x 16'),('PROGRAM',f'{len(rom)//1024} KiB     /     CHECKSUM {check}'),('REGION','JUE     /     ONE PLAYER')]):
    text(40,147+21*i,k,10,'mb',grey)
    text(146,147+21*i,v,11,'mb')
pic(sprite('JET0',4,2),450,132,112)
text(40,216,'ROM SHA-256',9,'mb',teal)
text(40,232,sha,10.6,'m')
lines(40,260,['Press Down at the title and wait for PASS. Compare the displayed checksum to the one',
              'above. The color ramps and controller display are there for checking a real console.'],11.5,16,ink,532)
section(319,'Cut-out labels')
text(40,352,'Print at actual size. Check the ruler and your hardware before trimming the artwork.',11.6,limit=532)
def marks(x,y,w,h):
    for dx,i in ((0,-1),(w,1)):
        for dy,j in ((0,-1),(h,1)):
            line(x+dx+2*i,y+dy,x+dx+7*i,y+dy,grey,.5)
            line(x+dx,y+dy+2*j,x+dx,y+dy+7*j,grey,.5)
def chip(x,y,dark):
    w,h=46*mm,12*mm
    marks(x,y,w,h)
    rect(x,y,w,h,ink if dark else white)
    if dark:
        pic(title.crop((10,19,310,71)),x+4,y+1,w-8,22)
        text(x+w/2,y+30,'M45-02   /   '+check+'   /   2026',6.3,'mb',cyan,'c')
    else:
        text(x+w/2,y+17,'IONWAKE',15,'b',ink,'c')
        text(x+w/2,y+28,'M45-02  /  '+check+'  /  2026',6.3,'mb',ink,'c')
chip(41,381,True);chip(199,381,False)
text(356,392,'CHIP     /     46 x 12 mm',10,'mb',teal)
text(356,411,'Use over an opaque window cover.',11.3)
x,y,w,h=41,449,84*mm,42*mm
marks(x,y,w,h);pic(title,x,y,w,h)
text(310,467,'CARTRIDGE ART     /     84 x 42 mm',10,'mb',teal)
lines(310,489,['A flat insert or sticker for a spare shell.',
                  'Keep the original label with the chip if',
                  'you move it to another board.'],11.5,16,ink,261)
text(310,539,'SCALE CHECK    /    50 mm',9,'mb',grey)
for i in range(51):
    line(310+i*mm,561,310+i*mm,561-(9 if i%10==0 else 5 if i%5==0 else 3),ink,.65)
line(310,561,310+50*mm,561,ink,.8)
section(617,'Choose a flight')
for n,(key,v) in enumerate([('CRUISE','7 hull  /  5 continues'),('ARCADE','5 hull  /  3 continues'),
                            ('ACE','3 hull  /  1 continue'),('BOSS RUSH','4 guardians  /  2 drones')]):
    x=40+n%2*271;y=652+(n//2)*24
    text(x,y,key,10.5,'mb',teal)
    text(x+76,y,v,11.4)
text(40,709,'Start spends a continue after a loss. Best scores last until the console resets or powers off.',11.3,'r',grey,limit=532)
pdf.showPage()
pdf.save()
