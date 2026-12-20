"""Capture a real-time BlastEm run on Xvfb, paced by the SDL audio file."""
from pathlib import Path
from PIL import ImageGrab
import time, subprocess as sp, os
def capture(tap):
    sound=Path('build/track.raw')
    target=Path('build/flight.mp4')
    duration=int(os.environ.get("MOON_SECONDS","460"))
    deadline=time.monotonic()+2*duration+50
    def samples():return sound.stat().st_size//8
    frames=0
    start=samples()
    xp=sp.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-vcodec','rawvideo',
        '-pixel_format','rgb24','-video_size','640x448','-framerate','60','-i','-',
        '-an','-vcodec','libx264rgb','-threads','3','-crf','0','-preset','ultrafast',
        'build/flight.mkv'],stdin=sp.PIPE)
    try:
        while frames<60*duration and time.monotonic()<deadline:
            if frames==180:tap('Return' if os.environ.get('MOON_OPENING') else 's')
            if (samples()-start)<frames*800:
                time.sleep(.002);continue
            im=ImageGrab.grab(bbox=(80,76,720,524),xdisplay=os.environ['DISPLAY']).convert('RGB')
            xp.stdin.write(im.tobytes())
            if frames%120==0:im.save(f'build/demo-{frames//60:03d}.png')
            frames+=1
    finally:
        xp.stdin.close()
        assert xp.wait()==0
    assert frames==60*duration
    sp.run(['ffmpeg','-loglevel','error','-y','-i','build/flight.mkv','-f','f32le','-ar','48000','-ac','2',
            '-ss',str(start/48000),'-i',str(sound),'-vf','crop=600:420:20:16,scale=1200:840:flags=neighbor,format=yuv420p',
            '-af','highpass=f=25,volume=1.6','-c:v','libx264','-crf','18','-threads','4','-preset','veryfast',
            '-c:a','aac','-b:a','192k','-movflags','+faststart','-shortest',str(target)],check=True)
