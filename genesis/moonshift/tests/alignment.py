"""Static regression guard for 68000 word stores to odd field offsets.

Pointers may be computed at runtime. This does not replace emulator tests.
"""
import re,subprocess
elf="build/moonshift.elf"
symbols=subprocess.check_output(["m68k-linux-gnu-nm","-n",elf],text=True).splitlines()
def address(symbol):
    return int(next(row.split()[0] for row in symbols if row.endswith(' '+symbol)),16)
# Cart header contains text interpreted as opcodes. Stop before read-only strings and tile data.
dis=subprocess.check_output(["m68k-linux-gnu-objdump","-d","--start-address=512",
                             "--stop-address="+str(address("__code_end")),elf],text=True)
for line in dis.splitlines():
    op=line.split('\t')[-1]
    if not re.match(r'^(move|clr|tst|cmp|and|or|add|sub)\w*[wl]\s',op):continue
    if re.search(r'@\(-?\d*[13579]\)|\bff[0-9a-f]{3}[13579bdf] ',op):
        raise AssertionError("Inspect possible unaligned access: "+line)
print("No suspect odd word accesses in direct 68000 field instructions")
