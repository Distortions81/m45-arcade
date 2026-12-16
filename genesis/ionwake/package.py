"""Package only the game, documented build inputs and readback verifier."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo

out=Path('release')
out.mkdir(exist_ok=True)
source=[Path(x) for x in ['Makefile','README.md','TESTS.md','setup.sh','pack.py','manual.py','art.py','link.ld','verify.py','package.py']]
source+=sorted(Path('src').glob('*.[chs]')) + sorted(Path('tests').glob('*.py')) + sorted(Path('tests').glob('*.c'))
images=[Path('build')/x for x in ('ionwake.bin','ionwake-m27c322-be.bin','ionwake-m27c322-le.bin','SHA256SUMS')]
def include(z,path,dest):
    info=ZipInfo(str(dest),date_time=(2026,12,16,0,0,0))
    info.external_attr=(0o100755 if path.suffix=='.sh' else 0o100644)<<16
    z.writestr(info,path.read_bytes(),compress_type=ZIP_DEFLATED,compresslevel=9)
archive=out/'Ionwake.zip'
with ZipFile(archive,'w') as z:
    include(z,Path('../setup.sh'),'genesis/setup.sh')
    for path in source+images:include(z,path,'genesis/ionwake/'+str(path))
    guide=out/'Ionwake-Field-Guide.pdf'
    if guide.exists():include(z,guide,'genesis/ionwake/'+str(guide))
with ZipFile(archive) as z:assert z.testzip() is None
print(archive,archive.stat().st_size,'bytes')
