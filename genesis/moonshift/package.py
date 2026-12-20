"""Package only the game, documented build inputs and readback verifier."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo

out=Path('release')
out.mkdir(exist_ok=True)
source=[Path(x) for x in ['Makefile','README.md','NIGHT-SHIFT.txt','MUSIC.md','TESTS.md','setup.sh','pack.py','manual.py','art.py','world.py','score.py','scorebook.py','songbook.py','label.py','link.ld','verify.py','package.py']]
source+=sorted(Path('src').glob('*.[chs]')) + sorted(Path('tests').glob('*.py')) + sorted(Path('tests').glob('*.c'))
source+=sorted(Path('assets').glob('*.png'))
source+=sorted(Path('lyrics').glob('*.txt'))
images=[Path('build')/x for x in ('moonshift.bin','moonshift-m27c322-be.bin','moonshift-m27c322-le.bin','SHA256SUMS')]
def include(z,path,dest):
    info=ZipInfo(str(dest),date_time=(2026,12,15,23,2,44))
    info.external_attr=(0o100755 if path.suffix=='.sh' else 0o100644)<<16
    z.writestr(info,path.read_bytes(),compress_type=ZIP_DEFLATED,compresslevel=9)
archive=out/'Moonshift.zip'
with ZipFile(archive,'w') as z:
    include(z,Path('../setup.sh'),'genesis/setup.sh')
    for path in source+images:include(z,path,'genesis/moonshift/'+str(path))
    include(z,out/"Moonshift-D11-40mm.png","genesis/moonshift/release/Moonshift-D11-40mm.png")
    include(z,out/"Moonshift-Radio-40mm.png","genesis/moonshift/release/Moonshift-Radio-40mm.png")
    guide=out/'Moonshift-Field-Guide.pdf'
    if guide.exists():include(z,guide,'genesis/moonshift/'+str(guide))
    sheets=out/'Moonshift-Lead-Sheets.pdf'
    if sheets.exists():include(z,sheets,'genesis/moonshift/'+str(sheets))
with ZipFile(archive) as z:assert z.testzip() is None
print(archive,archive.stat().st_size,'bytes')
