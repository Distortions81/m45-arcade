import sys
from pathlib import Path
from struct import pack_into, unpack_from, iter_unpack
from hashlib import sha256
build = Path('build')
preview = sys.argv[1:]==['--playtest']
rom = bytearray((build/('playtest.raw' if preview else 'cart.raw')).read_bytes())
assert 512 < len(rom) <= 4194304 and rom[256:260] == b'SEGA'
assert unpack_from('>II',rom) == (0xffff00,512)
rom.extend(b'\xff'*((1<<(len(rom)-1).bit_length())-len(rom)))
pack_into('>I',rom,0x1a4,len(rom)-1)
checksum = sum(n for n, in iter_unpack('>H',rom[512:])) & 65535
pack_into('>H',rom,0x18e,checksum)
if preview:
    path=build/'moonshift-playtest.bin'
    temp=path.with_suffix('.tmp')
    temp.write_bytes(rom)
    temp.replace(path)
    print(f'{path}   {len(rom)//1024} KiB   checksum {checksum:04X}')
    sys.exit(0)
full=rom.ljust(4194304,b'\xff')
swapped=bytearray(len(full))
swapped[::2],swapped[1::2]=full[1::2],full[::2]
assert len(full)==len(swapped)==4194304
assert swapped[1::2]==full[::2] and swapped[::2]==full[1::2]
print(f'Moonshift: {len(rom)//1024} KiB, checksum {checksum:04X}')
with (build/'SHA256SUMS').open('w') as sums:
    for suffix,data in [('',rom),('-m27c322-be',full),('-m27c322-le',swapped)]:
        order='<' if suffix.endswith('le') else '>'
        assert unpack_from(order+'4H',data)==(255,0xff00,0,512)
        assert unpack_from(order+'2H',data,256)==(0x5345,0x4741)
        name=f'moonshift{suffix}.bin'
        (build/name).write_bytes(data)
        print(sha256(data).hexdigest(),name,file=sums)
