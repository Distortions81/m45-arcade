"""Print the lead sheets directly from the cartridge's cue sheets.
LilyPond 2.24 engraves the staff. ReportLab and pypdf assemble the book.
"""
import os,re,subprocess
from pathlib import Path
from score import songs,phrases,compose,midi
from pypdf import PdfReader,PdfWriter,Transformation
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from PIL import Image
root=Path("tmp/pdfs/music")
root.mkdir(parents=True,exist_ok=True)
dest=Path("release");dest.mkdir(exist_ok=True)
keys=['a minor','c major','d minor','e minor','c minor','f minor',
      'e minor','b minor','a minor','a minor','a minor','c major','c major']
places=['TITLE','FIRST LIGHT','RIME PASS','GLASS FOREST','NIGHT FOUNDRY',
        'BLUE CHASM','CINDER VEIN','FAULT LINE','LAST WINDOW','BROKEN RAIL',
        'LIFTOFF','OBSERVATION DECK','COMPLETE CONSTELLATION']
durations={16:'1',12:'2.',8:'2',6:'4.',4:'4',3:'8.',2:'8',1:'16'}
def split_length(start,n):
    while n:
        allowed=16 if not start else 4-start%4 if start%4 else 16-start
        span=next(k for k in durations if k<=min(n,allowed))
        yield durations[span]
        start+=span;n-=span
def engraved_bar(bar,chord,rows):
    at=0;tokens=[];onsets=[]
    def write(name,mark,n):
        nonlocal at
        pitch='r'
        if name!='/':
            onsets.append((at,midi(name)))
            letter,octave=name[:-1].replace('b','es').replace('#','is').lower(),int(name[-1])
            pitch=letter+"'"*(octave-3)+","*(3-octave)
        # Preserve a short detached note as one gesture, including
        # a dotted eighth straddling a beat, instead of tying staccatos.
        lengths=[durations[n]] if mark=='.' else list(split_length(at,n))
        for i,d in enumerate(lengths):
            word=pitch+d
            if not i:word+={'!':'->','.':'-.','~':'--','':''}[mark]
            if not tokens:
                printed=chord.replace('9','(add9)').replace('b','♭').replace('#','♯')
                word+=r'^\markup \bold "'+printed+'"'
            if pitch!='r' and i<len(lengths)-1:word+='~'
            tokens.append(word)
        at+=n
    for atom in bar.split():
        note,n,mark=re.fullmatch(r'([A-G][#b]?\d:|/)(\d+)([.!~]?)',atom).groups()
        write(note.rstrip(':'),mark,int(n))
    if at<16:write('/','',16-at)
    assert at==16 and onsets==[(t,row[4]) for t,row in enumerate(rows) if row[4]]
    return ' '.join(tokens)+' |'
def notation():
    out=[r'''\version "2.24.3"
#(set-global-staff-size 18)
\paper {
  paper-width = 532\bp
  paper-height = 116\bp
  top-margin = 2\bp
  left-margin = 1\bp
  right-margin = 1\bp
  bottom-margin = 1\bp
  print-page-number = ##f
  oddHeaderMarkup = ##f
  oddFooterMarkup = ##f
  tagline = ##f
  page-breaking = #ly:one-page-breaking
  ragged-bottom = ##t
  ragged-last-bottom = ##t
  top-system-spacing.basic-distance = #16
  top-system-spacing.minimum-distance = #14
}
\layout {
  indent = 0
  ragged-right = ##f
  ragged-last = ##f
  \context { \Score
    \omit BarNumber
    \override TextScript.staff-padding = #2.2
  }
}
\book {''']
    for i,song in enumerate(songs):
        events=compose(song)
        bars=phrases(song)
        for j in range(4):
            out.append(r'\bookpart { \score { \new Staff \absolute { ')
            key,mode=keys[i].split()
            if j:out.append(r'\omit Staff.TimeSignature')
            out.append(r'\clef treble \key '+key+' '+chr(92)+mode+r' \time 4/4')
            for b in range(j*4,j*4+4):
                out.append(engraved_bar(bars[b],song[3][b],events[16*b:16*b+16]))
            if j==3:out.append(r'\bar "|."')
            out.append('} } }')
    out.append('}')
    (root/'score.ly').write_text('\n'.join(out))
    subprocess.run([os.getenv('LILYPOND','lilypond'),'-dno-point-and-click',
                    '-o',str(root/'music'),str(root/'score.ly')],check=True)


def book():
    music=PdfReader(root/'music.pdf')
    assert len(music.pages)==52
    heading=['Opening','Answer','Bridge','Return']
    base=Path('/usr/share/fonts/truetype')
    for n,f in [('r','space-grotesk/SpaceGrotesk-Regular'),('b','space-grotesk/SpaceGrotesk-Bold'),
                ('m','ibm-plex/IBMPlexMono-Medium'),('mb','ibm-plex/IBMPlexMono-Bold')]:
        pdfmetrics.registerFont(TTFont(n,str(base/(f+'.ttf'))))
    c=Canvas(str(root/'pages.pdf'),pagesize=(612,792),invariant=1,pageCompression=1)
    deep='#101633';blue='#006475';gold='#ffd387';mint='#5eebee';white='#ffffff';dusk='#465576';rule='#cfdae0'
    def box(x,y,w,h,col):
        c.setFillColor(HexColor(col));c.rect(x,792-y-h,w,h,stroke=0,fill=1)
    def put(x,y,s,size=11,font='r',col=deep,right=False,limit=533):
        assert pdfmetrics.stringWidth(s,font,size)<=limit,(s,size,limit)
        c.setFillColor(HexColor(col));c.setFont(font,size)
        (c.drawRightString if right else c.drawString)(x,792-y,s)
    def art(name,area,x,y,w,h):
        im=Image.open('build/'+name+'.png').convert('RGB').crop(area)
        c.drawImage(ImageReader(im.resize((im.width*3,im.height*3),Image.Resampling.NEAREST)),x,792-y-h,w,h)
    box(0,0,612,792,deep)
    art('TITLE',(0,0,320,146),0,0,612,285)
    box(0,284,612,2,mint)
    put(40,326,'Borrowed Stars',31,'b',white)
    put(572,323,'13 LEAD SHEETS',12,'mb',gold,True)
    put(40,354,'Melody, chords and unofficial lyric cues from the night shift',13,'r',mint)
    for i,song in enumerate(songs):
        y=393+i*20
        put(40,y,f'{i+1:02}',10,'mb',gold)
        put(73,y,song[0].title(),12,'b',white)
        put(279,y,places[i],9,'m',mint)
        put(572,y,str(song[1])+' BPM',10,'m',white,True)
    box(40,656,532,.7,'#526599')
    for j,line in enumerate([
        'Play at concert pitch. A dot above or below a note means short. A wedge is an accent.',
        'A short line asks for the full length. The cartridge can slide into a sustained note.',
        'Each lyric cue belongs to two bars. The music on the cartridge is instrumental.']):
        put(40,683+17*j,line,11.4,'r',white)
    put(40,760,'M45 ARCADE   /   03',10,'m',mint)
    put(572,760,'DISTORTIONS81  +  OPENAI CODEX     2026',9,'m',gold,True)
    c.showPage()
    images=['TITLE']+['ZONE'+str(i) for i in range(8)]+['INTRO','LAUNCH','HOME','TITLE']
    for i,song in enumerate(songs):
        num=f'{i+1:02}'
        title=song[0].title()
        poem=(Path('lyrics')/(num+' - '+title+'.txt')).read_text().splitlines()
        cues=[row for row in poem[4:] if row.strip()]
        assert len(cues)==8
        box(0,0,612,91,deep)
        put(40,28,'MOONSHIFT     /     '+places[i],10,'mb',mint)
        put(40,68,title,28,'b',white)
        if i in (0,12):area=(0,69,320,145)
        else:area=(25,63,275,144)
        art(images[i],area,365,14,207,63)
        put(40,115,poem[2],12,'b',blue,limit=340)
        put(572,115,keys[i].capitalize()+'   /   4/4   /   '+str(song[1])+' BPM',10,'mb',dusk,True)
        for j in range(4):
            y=134+148*j
            box(40,y,532,.65,rule)
            put(40,y+18,heading[j].upper(),10,'mb',blue)
            put(572,y+18,f'BARS   {j*4+1:02} - {j*4+4:02}',9,'m',dusk,True)
            for k in range(2):
                x=40+271*k
                put(x,y+125,f'{j*4+1+2*k:02}',9,'mb',blue)
                line=cues[2*j+k]
                sz=min(11,245/pdfmetrics.stringWidth(line,'r',1))
                assert sz>=9,(line,sz)
                put(x+21,y+125,line,sz,'r',deep,limit=247)
        box(40,726,532,.65,rule)
        put(40,753,'BORROWED STARS    /    UNOFFICIAL LYRIC CUES',9,'m',dusk)
        put(572,753,num+' / 13',10,'mb',blue,True)
        c.showPage()
    c.save()
    pages=PdfReader(root/'pages.pdf')
    w=PdfWriter()
    w.add_metadata({'/Title':'Moonshift • Borrowed Stars • Lead sheets','/Author':'M45 Arcade'})
    for i,page in enumerate(pages.pages):
        if i:
            for j in range(4):
                score=music.pages[(i-1)*4+j]
                assert abs(float(score.mediabox.width)-532)<1
                page.merge_transformed_page(score,Transformation().translate(40,792-134-j*148-116+12))
        w.add_page(page)
        if i:w.add_outline_item(songs[i-1][0].title(),i)
    with (dest/'Moonshift-Lead-Sheets.pdf').open('wb') as f:w.write(f)

if __name__=='__main__':
    notation()
    book()
