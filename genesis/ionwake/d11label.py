"""Generate a one-bit label using the game's vector title contours."""
import ast
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
Path("release").mkdir(exist_ok=True)
tree=ast.parse(Path('art.py').read_text())
methods=[n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name in ('wordmark','box','image')]
exec(compile(ast.Module(methods,[]),'art.py','exec'))
logo=wordmark()
logo=logo.crop(logo.getbbox()).point(lambda n:0 if n else 255)
for length in [22,30,40,50]:
 w=8*length
 label=Image.new('1',(w,96),1)
 d=ImageDraw.Draw(label)
 size=16 if length==22 else 19
 font=ImageFont.truetype('/usr/share/fonts/truetype/ibm-plex/IBMPlexMono-Bold.ttf',size)
 caption='M45-02 / 955B' if length==22 else 'M45-02  955B  2026'
 width=min(w-24,298)
 label.paste(logo.resize((width,39),Image.Resampling.NEAREST).convert('1'),((w-width)//2,10))
 d.rectangle(((w-width)//2,55,(w+width)//2-1,56),0)
 d.text((w//2,73),caption,fill=0,font=font,anchor='mm')
 label.save(f'release/Ionwake-D11-{length}mm.png',dpi=(203,203))
