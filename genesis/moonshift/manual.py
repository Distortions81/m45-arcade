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
rom=(build/'moonshift.bin').read_bytes()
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
            pos=32*i if i<tiles['SHARED'] else offsets[scene]*2+7298+32*(i-tiles['SHARED'])
            n=blob[pos+4*(y%8)+(x//2)%4]
            im.putpixel((x,y),pal[n%16 if x%2 else n>>4])
    return im
def art(name):return Image.open(build/(name+'.png')).convert('RGB')
title=art('TITLE').crop((0,0,320,160))
base=Path('/usr/share/fonts/truetype')
for n,f in [('r','space-grotesk/SpaceGrotesk-Regular'),('b','space-grotesk/SpaceGrotesk-Bold'),
            ('m','ibm-plex/IBMPlexMono-Medium'),('mb','ibm-plex/IBMPlexMono-Bold')]:
    pdfmetrics.registerFont(TTFont(n,str(base/(f+'.ttf'))))
pdf=Canvas(str(dest/'Moonshift-Field-Guide.pdf'),pagesize=(612,792),invariant=1,pageCompression=1)
pdf.setTitle('MOONSHIFT  /  Flight manual and cartridge labels')
pdf.setAuthor('M45 Arcade')
ink='#101633';cyan='#53E8F1';orange='#FD9736';red='#B93F1A';teal='#006B77'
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
from world import zones,terrain,stars
mid='#263055';purple='#6044A2';gold='#FFCE70'
def frame(n,head):
    rect(0,0,612,792,paper)
    for i in range(4):line(41+i*8,37,45+i*8,29,orange,3.6)
    text(87,38,'M45  /  ARCADE 03',10,'mb')
    text(572,38,head,10,'mb',teal,'r')
    line(40,739,572,739,ink,1.2)
    text(40,758,'MOONSHIFT    /    LARK 03',9,'mb',ink)
    text(572,758,f'FIELD GUIDE    0{n}  /  06',9,'m',grey,'r')
def h1(y,msg):text(40,y,msg,33,'b',ink,limit=532)
def tag(x,y,s,w=46):
    rect(x,y-15,w,21,ink)
    text(x+w/2,y,s,10,'mb',cyan,'c')
def section(y,s):text(40,y,s,22,'b')
def scene_layer(name):
    start=2*offsets[tiles['SC_'+name]]
    a=Image.new('RGB',(320,224))
    for f,p in [('clean-sky',0),('clean-front',1)]:
        colors=unpack_from('>16H',blob,start+32*p)
        img=Image.open(build/(f+'.png'))
        mask=img.point(lambda v:255 if v else 0)
        img.putpalette([((n>>shift)&7)*36 for n in colors for shift in (1,5,9)])
        a.paste(img.convert('RGB'),(0,0),mask)
    return a
cover=scene_layer('TITLE').crop((0,0,320,171))
# Map strips are drawn from the two ROM layers. Show both ends at once by
# walking the camera across the 192 pixels of available travel.
def strip(k):
    start=2*offsets[k]
    clut=unpack_from('>64H',blob,start)
    rgb=[tuple(((n>>shift)&7)*36 for shift in (1,5,9)) for n in clut]
    im=Image.new('RGB',(512,224))
    for x in range(512):
        cam=(3*x)//8
        for y in range(16,208):
            for plane,u in [(1,x),(0,x-cam+cam//3)]:
                word=unpack_from('>H',blob,start+128+3584*plane+128*(y//8)+2*(u//8))[0]
                idx=word&2047
                t=32*idx if idx<tiles['SHARED'] else start+7298+32*(idx-tiles['SHARED'])
                n=blob[t+y%8*4+(u%8)//2]
                c=n%16 if u%2 else n>>4
                if c:break
            im.putpixel((x,y),rgb[c+16*plane])
    def token(img,x,y):im.paste(img,(x,y),img)
    for i,(x,y,r) in enumerate(zones[k][2]):
        if i:token(sprite('CREW1' if i==1 else 'MATE1',2,2).transpose(Image.Transpose.FLIP_LEFT_RIGHT),x+r-16,y-15)
        else:token(sprite('LARK0',3,3),x-12,y-22)
    floor,roof=terrain(zones[k])
    for kind,x in zones[k][5]:
        if kind==1:token(sprite('GAS0',2,4),x-8,floor[x]-32)
        if kind==2:
            token(sprite('SHAFT',1,4),x-4,roof[x])
            token(sprite('BIT0',2,2),x-8,roof[x]+23)
        if kind==3:
            token(sprite('STONE',2,2),x-8,roof[x]+14)
            token(sprite('CRUMBLE',1,1),x-4,roof[x]+33)
        if kind==4:
            lip=roof[x]+22
            for y in range(lip,floor[x],32):
                token(sprite('FLOW0',2,4).crop((0,0,16,min(32,floor[x]-y))),x-8,y)
            token(sprite('POT2',4,3),x-24,roof[x])
    if k==1:
        for x,y in [(88,98),(238,97),(325,88)]:
            token(sprite('TRAM',3,3,0,1),x+x//3-11,y)
    x,y=stars[k];token(sprite('STAR0',2,2),x-8,y-8)
    return im.crop((0,18,512,205))

# Front
rect(0,0,612,792,ink)
pic(cover,0,0,612)
text(41,358,'GENESIS  /  MEGA DRIVE',10,'mb',cyan)
text(571,358,'M45-03     DEC 2026',10,'mb',gold,'r')
line(41,373,571,373,mid,1.5)
text(40,419,'The last train never came.',34,'b',white)
lines(42,451,[
    'At 2:14 a.m., the bridge over Shackleton Rift folded in the middle.',
    'Sixteen people are waiting at stations along the line.',
    'You have a ferry with two seats and a friend on the radio.'],14,21,white,528)
pic(sprite('MICA0',5,5,3),42,527,76)
text(139,547,'MICA    /    NIGHT DISPATCH',10,'mb',gold)
text(138,579,'“I’ll keep a light on.”',24,'b',white)
line(41,628,571,628,mid,1.5)
text(41,654,'FIRST FLIGHT',11,'mb',cyan)
lines(41,678,[
    'Choose Cadet with Left, then press Start. Each caption lasts seven seconds.',
    'A or Start skips the opening. The reminder appears after four seconds.',
    'Lift with A, hold B with Right to cruise, then let go of Right and hold C',
    'above a gold pad. Return to the blue H with at least one passenger.'],12,17,white,530)
text(41,761,'FIELD GUIDE     /     1 PLAYER     /     3 BUTTONS',10,'mb',gold)
text(571,761,'01 / 06',10,'mb',gold,'r')
pdf.showPage()
# Flying
frame(2,'PILOT TRAINING')
h1(89,'Fly the Lark')
text(41,114,'BLASTEM    /    A   LIFT     S   HOVER     D   LAND     ARROWS   STEER     ENTER   START',9.8,'mb',teal,limit=530)
rect(40,138,532,107,ink)
for i,(im,cap) in enumerate([('LARK0','01   LIFT'),('LARK3','02   TILT'),('LARK1','03   BRAKE'),('LARK0','04   SET DOWN')]):
    x=40+i*133
    if i:line(x,155,x,229,mid)
    if i==0:pic(sprite('JET1',1,2),x+60,187,14)
    if i==3:rect(x+34,204,65,3,gold)
    pic(sprite(im,3,3),x+39,149,54)
    text(x+66,230,cap,9.5,'mb',gold if i==3 else cyan,'c')
for i,(button,heading,desc) in enumerate([
    ('A / UP','Main engine','Press to launch. Hold to keep climbing.'),
    ('L / R','Bank','Tilt the nose. Release to return upright.'),
    ('B','Hover','Brake on both axes. Hold Left or Right to cruise.'),
    ('C','Land','Release the D-pad. Hold C through touchdown.'),
    ('START','Pause','Select Music. Left turns it down, Right turns it up.')]):
    y=283+35*i
    tag(40,y,button,55)
    text(110,y,heading,12,'b',teal)
    text(210,y,desc,11.5,limit=362)
    if i<4:line(110,y+13,572,y+13)
section(473,'Read the instruments')
lines(40,500,[
    'F shows fuel. X counts spare craft. The fraction is your passenger count for this trip.',
    'The star means you found this valley’s note. Your score sits on the far right.',
    'During evacuation, the countdown replaces your score in flight.',
    'Watch for song and fuel notices below. A red fuel gauge means land to refuel.'],11.8,17,ink,532)
for i,(sig,tip) in enumerate([('B BRAKE','Bleed off speed and let the cabin swing upright.'),
                             ('C LAND','Release the arrows. Hold C to settle onto the pad.'),
                             ('BRACKETS','Keep holding. Gold glints signal a soft approach.')]):
    y=597+i*28
    text(40,y,sig,11,'mb',red if i==0 else teal)
    text(127,y,tip,12,limit=442)
rect(40,681,532,41,mid)
text(54,706,'ON BOARD',10,'mb',gold)
text(133,706,'Read at your own pace. A lifts off. Start closes the message.',11.4,'r',white,limit=427)
pdf.showPage()
routes=[
('Nell + Kit','Two Footprints','The crew used to leave a cup on the sill for the driver.',
 'Lift briefly with A. Hold B and Right to cruise. Over pad 1, let go and hold C.'),
('Pax + Uma','Silent Ridge','Listen closely. One of those whistles is human.',
 'Watch the sparks on the high ridge. Let the vent die down or cross above it.'),
('Teo + Bo','Peridot','A knock on the crystal travels all the way to the next tree.',
 'Drop below the drill, then climb over the pointed green ridge.'),
('Reed + Fern','Lost Frequency','The hands move even though the clock is off the grid.',
 'Pass under the drill and over the vent. Watch the machines when both board.'),
('Lio + Jan','Beneath the Ice','The ice has kept a second sky for itself.',
 'Duck under the drill, then rise past the vent. Try the low star on the way home.'),
('Sol + Wren','Cinders','There is enough heat left for one more shift.',
 'Lift with Sol aboard. Wait out the pour, slip under the bucket and rise over the vent.'),
('Ash + Eli','Resonance','The two bridge builders have already started on a plan.',
 'Hover short of each shaking stone. Cross as soon as it drops below you.'),
('Jo + Bea','Last Window','Somebody counted the cat nine times.',
 'The first pickup starts the clock. Head home with one or both before zero.')]
for page in range(2):
    frame(3+page,'FLIGHT ATLAS    /    '+('01 - 04' if not page else '05 - 08'))
    text(40,79,'Outbound' if not page else 'The last four stations',27,'b')
    for i in range(4):
        k=page*4+i
        names,track,quote,tip=routes[k]
        y=101+i*155
        text(40,y+10,'0'+str(k+1),11,'mb',red)
        text(67,y+10,zones[k][0].title(),16,'b')
        text(572,y+10,track.upper(),9,'mb',teal,'r')
        pic(strip(k),40,y+23,307)
        x=361
        text(x,y+35,names,12,'b',purple)
        def wrap(content,baseline,color):
            row=''
            for w in content.split():
                trial=(row+' '+w).strip()
                if pdf.stringWidth(trial,'r',10.7)>210:
                    text(x,baseline,row,10.7,'r',color);baseline+=13;row=w
                else:row=trial
            text(x,baseline,row,10.7,'r',color)
            return baseline
        assert wrap(quote,y+54,grey)<=y+80
        assert wrap(tip,y+95,ink)<=y+134
        if i!=3:line(40,y+144,572,y+144)
    text(40,725,'The maps combine both camera views. Moving hazards are shown in one possible position.',9.8,'r',grey,limit=532)
    pdf.showPage()
frame(5,'THE NIGHT SHIFT')
h1(88,'Who comes home?')
lines(40,119,[
    'With one passenger at H, use Up or Down to choose whether to leave or go back.',
    'Press Start to confirm. Rescue at least one person in every valley. Three endings',
    'depend on the number of people you bring aboard the evacuation ship Lantern.'],11.9,17,ink,532)
rect(40,180,532,83,ink)
for j,title0 in enumerate(['CADET','PILOT','VETERAN']):
    x=58+176*j
    text(x,205,title0,12,'mb',gold)
    text(x,226,['6 spares  /  60 sec','4 spares  /  40 sec','2 spares  /  29 sec'][j],11.2,'b',white)
    text(x,245,['Generous landings','Standard approach','Precision required'][j],10.5,'r',cyan)
text(40,286,'The times above refer to the last evacuation at 60 Hz. At 50 Hz the same ticks take longer.',11,'r',grey,limit=532)
section(329,'Hazards')
for i,(key,name,advice) in enumerate([
    ('GAS0','Gas vent','Sparks warn of a jet. Stay above the flame or wait for it to fade.'),
    ('BIT1','Drill','The shaft is solid. Pass underneath the moving bit.'),
    ('STONE','Loose rock','Watch for falling chips. Let the rock drop before crossing.'),
    ('POT2','Hot metal','The bucket stays hot. Cross underneath after the stream stops.')]):
    y=357+i*28
    if i==3:pic(sprite(key,4,3),40,y-15,26)
    else:pic(sprite(key,2,4 if i==0 else 2),42,y-(19 if i==0 else 15),13 if i==0 else 22)
    text(79,y,name,12,'b',teal)
    text(172,y,advice,11.6,'r',ink,limit=399)
lines(40,472,[
    'A spare puts you back on your last pad with a full tank. If time runs out, repeat the last',
    'mission instead. With no spares left, Start retries the mission and clears your score.'],11.6,16,ink,532)
section(525,'The song on the train')
pic(sprite('STAR0',2,2),514,501,44)
lines(40,551,[
    'On their way home, the miners used to sing a note for each station. Fly through a',
    'gold star to hear it. Pause and select Star Log. Use Left and Right to read the lines you',
    'found. Press C to play a note again. Collect all eight and finish the game for track 13.'],11.7,17,ink,532)
line(40,607,572,607)
text(40,635,'SCORE',11,'mb',teal)
lines(108,635,[
    'A pickup earns 1,000 points. Add 500 for a soft landing and 800 per star.',
    'Home pays 500 for one miner or 2,500 for both, plus fuel left on arrival.'],11.2,16,ink,463)
text(40,685,'TITLE',11,'mb',teal)
lines(108,685,[
    'Use Up or Down to pick an option. Start confirms. B goes back.',
    'At zero music volume, voices and other effects still play.',
    'In dialogue, A or Start reveals the line. Press again to continue.'],11.2,16,ink,463)
pdf.showPage()

frame(6,'CARTRIDGE RECORD   /   PRINT AT ACTUAL SIZE')
h1(88,'Moonshift')
text(40,116,'M45-03     /     REV 1.2     /     DEC 2026',11,'mb',teal)
pic(sprite('LARK2',3,3),487,55,80)
line(40,138,572,138,ink)
for j,(name,desc) in enumerate([
    ('DEVICE','M27C322     /     2M x 16     /     4 MiB'),
    ('PROGRAM',f'{len(rom)//1024} KiB     /     CHECKSUM {check}'),
    ('REGION','JUE     /     ONE PLAYER     /     NO SAVE RAM')]):
    text(40,163+21*j,name,10,'mb',grey)
    text(138,163+21*j,desc,11,'mb')
text(40,233,'ROM SHA-256',9,'mb',teal)
text(40,250,sha,10.6,'m')
lines(40,280,['Select Test at the title and wait for PASS. Compare the checksum above with both values',
              'on the screen. The color ramps and button indicators help check the display and pad.'],11.4,16,ink,532)
section(342,'Cut-out labels')
text(40,369,'Check the 50 mm scale below against a ruler before cutting. Shell sizes vary.',11.6)
def marks(x,y,w,h):
    for dx,i in ((0,-1),(w,1)):
        for dy,j in ((0,-1),(h,1)):
            line(x+dx+2*i,y+dy,x+dx+7*i,y+dy,grey,.5)
            line(x+dx,y+dy+2*j,x+dx,y+dy+7*j,grey,.5)
def chip(x,y,dark):
    w,h=40*mm,12*mm
    marks(x,y,w,h)
    if dark:
        rect(x,y,w,h,ink)
        pic(cover.crop((20,22,300,69)),x+4,y+3,w-8,18)
        text(x+w/2,y+29,'M45-03   /   '+check+'   /   2026',6.3,'mb',cyan,'c')
    else:pic(Image.open(dest/'Moonshift-D11-40mm.png').convert('RGB'),x,y,w,h)
chip(41,394,True);chip(187,394,False)
text(341,405,'EPROM   /   40 x 12 mm',10,'mb',teal)
text(341,425,'Place over an opaque window cover.',11.2)
x,y,w,h=41,468,84*mm,42*mm
marks(x,y,w,h);pic(cover.crop((0,5,320,165)),x,y,w,h)
text(310,485,'SHELL ART   /   84 x 42 mm',10,'mb',teal)
lines(310,507,['A flat insert or sticker for a spare shell.',
                 'Keep the chip label with the EPROM if',
                 'you move it to another board.'],11.5,16,ink,261)
text(310,566,'SCALE CHECK   /   50 mm',9,'mb',grey)
for i in range(51):
    line(310+i*mm,586,310+i*mm,586-(9 if i%10==0 else 5 if i%5==0 else 3),ink,.65)
line(310,586,310+50*mm,586,ink,.8)
marks(41,618,40*mm,12*mm)
pic(Image.open(dest/'Moonshift-Radio-40mm.png').convert('RGB'),41,618,40*mm,12*mm)
text(187,627,'RADIO PRESET   /   40 x 12 mm',10,'mb',teal)
text(187,648,'Copy the six buttons from the credits. Keep this slip with the cart.',11.1,limit=384)
line(40,668,572,668)

text(40,694,'01  Starbreak       02  Ionwake       03  Moonshift',13,'b')
text(40,717,'Distortions81 and OpenAI Codex    /    For everyone who keeps a light on for the last shift.',11.2,'r',grey,limit=532)
pdf.showPage()
pdf.save()
