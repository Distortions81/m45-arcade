#!/usr/bin/env python3
"""Check Moonshift images or compare a raw M27C322 readback. No hardware I/O."""
from pathlib import Path
from argparse import ArgumentParser
from struct import unpack_from, iter_unpack
from hashlib import sha256
import sys

CAPACITY=4*1024*1024
FIRST=bytes.fromhex('00 ff ff 00 00 00 02 00')
def require(condition,message):
    if not condition:raise ValueError(message)

def swap(data):
    result=bytearray(len(data))
    result[::2]=data[1::2]
    result[1::2]=data[::2]
    return bytes(result)

def logical(rom):
    require(len(rom)>=512 and len(rom)<=CAPACITY and not len(rom)%2,'Invalid ROM size')
    require(rom[:8]==FIRST,'Bad initial 68000 vectors')
    require(rom[256:260]==b'SEGA','Missing SEGA signature')
    require(rom[0x120:0x150].strip()==b'MOONSHIFT','Unexpected game title')
    require(rom[0x1f0:0x1f3]==b'JUE','Bad region field')
    start,end,ram,end_ram=unpack_from('>4I',rom,0x1a0)
    require((start,end,ram,end_ram)==(0,len(rom)-1,0xff0000,0xffffff),'Bad address ranges')
    expected=unpack_from('>H',rom,0x18e)[0]
    actual=sum(v for v, in iter_unpack('>H',rom[512:]))&65535
    require(expected==actual,f'Checksum mismatch. Header {expected:04X}, calculated {actual:04X}')
    print(f'Verified {len(rom):,} bytes, checksum {actual:04X}, reset 00000200')

def readback(dump,rom):
    require(len(dump)==CAPACITY,f'Expected 4,194,304 bytes, got {len(dump):,}')
    require(dump!=b'\xff'*CAPACITY,'All bytes are FF. The dump is blank.')
    reference=rom.ljust(CAPACITY,b'\xff')
    choices=[('high byte first',reference),('low byte first',swap(reference))]
    for label,data in choices:
        if dump==data:
            print(f'All 2,097,152 words match ({label}).')
            return label
    # Choose the closer encoding even if the first word was damaged.
    label,data=min(choices,key=lambda item:sum(a!=b for a,b in zip(dump[:len(rom)],item[1])))
    first=next(i for i,(a,b) in enumerate(zip(dump,data)) if a!=b)
    count=sum(a!=b for a,b in zip(dump,data))
    area='game' if first<len(rom) else 'unused space'
    raise ValueError(f'{count:,} mismatched byte(s) ({label}). First at file offset 0x{first:06X}, '
                     f'word 0x{first//2:06X} in {area}. Expected {data[first]:02X}, read {dump[first]:02X}.')

def main():
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('readback',nargs='?',type=Path,help='4 MiB binary saved from your programmer')
    parser.add_argument('--images',type=Path,default=Path(__file__).resolve().parent/'build')
    args=parser.parse_args()
    rom=(args.images/'moonshift.bin').read_bytes()
    logical(rom)
    if args.readback:
        readback(args.readback.read_bytes(),rom)
    else:
        for suffix,order in [('be','high byte first'),('le','low byte first')]:
            image=(args.images/f'moonshift-m27c322-{suffix}.bin').read_bytes()
            require(readback(image,rom)==order,'File name and word order disagree')
        for line in (args.images/'SHA256SUMS').read_text().splitlines():
            hexsum,name=line.split()
            require(sha256((args.images/name).read_bytes()).hexdigest()==hexsum,f'SHA256 mismatch for {name}')
        print('SHA256 checks passed')
if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as e:sys.exit(str(e))
