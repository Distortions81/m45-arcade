"""Verify that bad dumps are rejected, including faults outside the ROM."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from verify import logical, readback, CAPACITY

def must_fail(fn,*args):
    try:
        with redirect_stdout(StringIO()):fn(*args)
    except ValueError as err:
        print("Rejected",str(err))
        return
    raise AssertionError("Accepted broken cartridge image")
build=Path('build')
rom=(build/'moonshift.bin').read_bytes()
damaged=bytearray(rom);damaged[777]^=32
must_fail(logical,damaged)
for order in ('le','be'):
    blob=bytearray((build/('moonshift-m27c322-'+order+'.bin')).read_bytes())
    for bit_at in (0x2468,CAPACITY-3):
        blob[bit_at]^=1
        must_fail(readback,blob,rom)
        blob[bit_at]^=1
must_fail(readback,b'\xff'*CAPACITY,rom)
must_fail(readback,rom,rom)
print('Negative image checks passed')
