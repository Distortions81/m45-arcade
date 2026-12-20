"""Trim the unmodified BlastEm capture to a short spoiler-light reel."""
from pathlib import Path
import subprocess
release=Path('release')
release.mkdir(exist_ok=True)
# Use the complete first caption, then cut to takeoff and the eight valleys.
clips=[(0,2.5),(3.1,10),(31,41),(82,88),(132,138),(184,190),
       (234,240),(299,305),(338,344),(398,404),(0,2.5)]
f=[]
for j,(a,b) in enumerate(clips):
    tail=round(b-a-.18,3)
    for media,fx in [('v',''),('a','a')]:
        f.append(f'[0:{media}]{fx}trim=start={a}:end={b},{fx}setpts=PTS-STARTPTS,'
                 f'{fx}fade=t=in:d=0.12,{fx}fade=t=out:st={tail}:d=0.17[{media}{j}]')
f.append(''.join(f'[v{j}][a{j}]' for j in range(len(clips)))+f'concat=n={len(clips)}:v=1:a=1[v][a]')
subprocess.run(['ffmpeg','-loglevel','error','-y','-i','build/flight.mp4','-filter_complex',';'.join(f),
                '-map','[v]','-map','[a]','-threads','4','-preset','veryfast','-crf','18',
                '-c:v','libx264','-c:a','aac','-b:a','192k','-movflags','+faststart',str(release/'Moonshift.mp4')],check=True)
