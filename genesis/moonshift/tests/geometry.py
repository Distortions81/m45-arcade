"""Compare cartridge tiles with the single-pixel collision boundaries.

Read the final big-endian ROM. Repeat with the horizontal offsets used
at launch, during scrolling and at the eastern limit of each valley.
"""
from pathlib import Path
from struct import unpack_from
import os,sys
sys.path.insert(0,'.')
from world import terrain,zones
build=Path('build')
rom=Path(os.environ.get('MOON_ROM',build/'moonshift.bin')).read_bytes()
art=rom.index((build/'art.bin').read_bytes())
header=(build/'art.h').read_text()
scenes=[int(i) for i in header.split('SCENES {')[1].split('}')[0].split(',')]
common=int(header.split('#define SHARED ')[1].splitlines()[0])
# A transition must start black and restore the exact 64 colours, including
# any used by the shared ship, portraits and text.
dusk=art+2*int(header.split('#define DUSK_DATA ')[1].splitlines()[0])
for i,offset in enumerate(scenes):
    start=dusk+i*1024
    assert rom[start:start+128]==bytes(128)
    assert rom[start+896:start+1024]==rom[art+2*offset:art+2*offset+128]
    colors=unpack_from('>512H',rom,start)
    assert all((c&~0xeee)==0 for c in colors)
    for slot in range(64):
        light=[sum((c>>shift)&7 for shift in (1,5,9)) for c in colors[slot::64]]
        assert light==sorted(light)
print('All %d palette ramps restore their exact scene colors' % len(scenes))
def decode(level):
    start=art+scenes[level]*2
    maps=start+128
    count=maps+7168
    last=common+unpack_from('>H',rom,count)[0]//16
    assert last<=1536
    layers=[]
    for layer in range(2):
        data=[bytearray(512) for _ in range(224)]
        for row in range(28):
            for col in range(64):
                word=unpack_from('>H',rom,maps+3584*layer+row*128+col*2)[0]
                idx=word&2047
                assert idx<last and word>>13==layer
                tile=art+idx*32 if idx<common else count+2+(idx-common)*32
                for n,v in enumerate(rom[tile:tile+32]):
                    x=col*8+n%4*2;y=row*8+n//4
                    data[y][x]=v>>4;data[y][x+1]=v&15
        layers.append(data)
    return layers

for level,z in enumerate(zones):
    far,near=decode(level)
    # Test all visible rows of every legal sky offset against the opaque
    # foreground. Bit zero represents the leftmost pixel in each row.
    def opaque(layer):
        return [int(''.join('1' if c else '0' for c in reversed(row)),2) for row in layer]
    sky,rock=opaque(far),opaque(near)
    mask=(1<<320)-1
    for cam in range(193):
        for bg in range(max(0,cam//3-4),min(64,cam//3+4)+1):
            for y in range(16,224):
                assert not (mask & ~((rock[y]>>cam)|(sky[y]>>bg))),(level,cam,bg,y)
    floor,roof=terrain(z)
    for i,(center,y,r) in enumerate(z[2]):
        for x in range(center-r,center+r+1):
            assert near[y][x] and near[y+1][x],(level,x,y)
            if abs(x-center)<=r-7:
                assert near[y][x]==(10 if i else 13)
                assert near[y-1][x]==0
    for y in range(16,224):
        assert all(near[y][:16]) and all(near[y][496:]), (level,y,'end rail')
    for scroll in [0,1,7,51,96,127,150,191,192]:
        for i in range(320):
            x=scroll+i
            if x<16 or x>=496:continue
            a,b=roof[x],floor[x]
            assert near[a][x] and near[b][x],(level,scroll,i,a,b)
            # Exclude marker lamps and hazard grilles.
            for y in range(a+4,b-4):
                assert near[y][x]==0,(level,x,y,'phantom rock')
                assert far[y][i+scroll//3],(level,x,y,'hole in backdrop')
print("All eight sets of ROM tiles agree with the collision profiles at nine scroll positions")

# The rocks must fall *behind* Lantern's opaque caption strip.
launch=int(header.split('#define SC_LAUNCH ')[1].splitlines()[0])
plane=art+scenes[launch]*2+128+3584
for y in range(22,28):
    for x in range(40):
        assert unpack_from('>H',rom,plane+y*128+2*x)[0]&0x8000
print('Launch caption band has priority over falling debris')
