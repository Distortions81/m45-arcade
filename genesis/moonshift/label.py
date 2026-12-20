"""40 x 12 mm artwork for 8-dot/mm stock. Writes a PNG, no printer I/O."""
from pathlib import Path
from PIL import Image,ImageDraw
from struct import unpack_from
build=Path('build')
out=Path('release')
out.mkdir(exist_ok=True)
check=unpack_from('>H',(build/'moonshift.bin').read_bytes(),0x18e)[0]
label=Image.new('1',(320,96),1)
d=ImageDraw.Draw(label)
name=Image.open(build/'wordmark.png').point(lambda v:0 if v else 255).convert('1')
name=name.resize((272,36),Image.Resampling.NEAREST)
label.paste(name,(24,16))
caption=f'M45-03   {check:04X}   2026'
data=(build/'art.bin').read_bytes()
font=int((build/'art.h').read_text().split('#define FONT ')[1].splitlines()[0])
for i,c in enumerate(caption):
    start=32*(font+ord(c)-32)
    for j,v in enumerate(data[start:start+32]):
        for k,value in enumerate([v>>4,v&15]):
            if not value:continue
            x=160-7*len(caption)+14*i+(2*(j%4)+k)*2
            y=65+(j//4)*2
            d.rectangle((x,y,x+1,y+1),0)
d.rectangle((23,57,295,58),0)
for x in [124,222]:
    d.polygon([(x,66),(x+2,70),(x+7,71),(x+2,73),(x,78),(x-2,73),(x-7,71),(x-2,70)],0)
label.save(out/'Moonshift-D11-40mm.png',dpi=(203.2,203.2))

# A separate write-in slip for the radio sequence shown after a full run.
slip=Image.new('1',(320,96),1)
d=ImageDraw.Draw(slip)
mica=int((build/'art.h').read_text().split('#define MICA1 ')[1].splitlines()[0])
for y in range(40):
    for x in range(40):
        offset=(mica+5*(x//8)+y//8)*32+4*(y%8)+(x%8)//2
        shade=(data[offset]>>(0 if x&1 else 4))&15
        if shade in {1,2,3,4,6,8}:
            d.rectangle((18+2*x,8+2*y,19+2*x,9+2*y),0)
for i,c in enumerate("MICA / RADIO"):
    start=32*(font+ord(c)-32)
    for j,v in enumerate(data[start:start+32]):
        for k,val in enumerate([v>>4,v&15]):
            if val:
                x=111+16*i+(2*(j%4)+k)*2
                y=16+(j//4)*2
                d.rectangle((x,y,x+1,y+1),0)
for i in range(6):
    x=109+33*i
    d.line((x,68,x,76,x+23,76,x+23,68),fill=0,width=2)
slip.save(out/'Moonshift-Radio-40mm.png',dpi=(203.2,203.2))
