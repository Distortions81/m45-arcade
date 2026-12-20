"""Pair the fan lyric sheets with the recorded lead phrasing."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from score import songs,compose
def songbook(folder,release):
    folder.mkdir(exist_ok=True,parents=True);release.mkdir(exist_ok=True,parents=True)
    assets=[]
    pages=[]
    for i,s in enumerate(songs):
        key=f'{i+1:02d} - {s[0].title()}'
        source=Path('lyrics')/(key+'.txt')
        poem=source.read_text()
        assert key in poem and 'UNOFFICIAL LYRICS' in poem
        lines=[row for row in poem.splitlines()[4:] if row.strip()]
        assert len(lines)==8
        pages.append(poem)
        events=compose(s)
        lrc=[f'[ti:{s[0].title()}]','[ar:M45 Arcade]','[al:Moonshift / Borrowed Stars]','[by:Unofficial lyrics]']
        for n,line in enumerate(lines):
            start=n*32
            first=next(p for p in range(start,start+32) if events[p][4])
            tick=(first*900+s[1]-1)//s[1]
            seconds=.04+tick/59.92275
            lrc.append(f'[{int(seconds//60):02d}:{seconds%60:05.2f}]{line}')
        (folder/(key+'.txt')).write_text(poem)
        (folder/(key+'.lrc')).write_text('\n'.join(lrc)+'\n')
        assets.extend([key+'.txt',key+'.lrc'])
    text='MOONSHIFT  /  BORROWED STARS\n\nThirteen unofficial lyric sheets for the instrumental soundtrack.\nEach line covers two bars. A blank line marks the bridge.\n\n'
    book=release/'Moonshift-Lyrics.txt'
    book.write_text(text+'\n\n'.join(pages))
    with ZipFile(release/'Moonshift-Lyrics.zip','w',compression=ZIP_DEFLATED) as z:
        for name in assets:z.write(folder/name,'Moonshift/'+name)
        z.write(book,book.name)
    return assets
if __name__=='__main__':songbook(Path('build/album'),Path('release'))
