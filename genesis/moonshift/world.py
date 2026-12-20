"""Hand-drawn rock profiles. Coordinates are in playfield pixels."""
from pathlib import Path
# Name, gravity, pads (x,y,half-width), floor and ceiling polygons,
# then hazard locations. Height increases downward.
zones=[
 ('FIRST LIGHT',6,[(50,169,32),(240,163,33),(451,174,31)],
  [(0,140),(95,169),(144,194),(197,162),(284,163),(342,188),(371,172),(400,175),(511,146)],
  [(0,27),(511,27)],[]),
 ('RIME PASS',7,[(48,154,29),(215,185,30),(451,142,29)],
  [(0,132),(90,161),(153,184),(252,190),(295,171),(337,126),(379,152),(410,148),(511,123)],
  [(0,58),(65,30),(117,41),(175,72),(201,56),(246,66),(285,41),(380,27),(475,58),(511,47)],
  [(1,332)]),
 ('GLASS FOREST',6,[(49,178,30),(267,143,27),(451,181,26)],
  [(0,170),(99,184),(146,151),(167,123),(192,145),(236,148),(323,150),(365,180),(383,163),(413,176),(511,146)],
  [(0,55),(33,43),(98,29),(161,35),(206,53),(270,32),(343,58),(376,87),(410,65),(511,42)],
  [(2,122),(1,372)]),
 ('NIGHT FOUNDRY',8,[(49,150,28),(228,181,25),(455,160,27)],
  [(0,139),(93,157),(140,182),(175,158),(198,178),(266,181),(305,144),(346,133),(388,182),(421,170),(511,142)],
  [(0,48),(123,36),(156,65),(223,63),(277,36),(350,32),(383,46),(407,71),(511,36)],
  [(1,142),(2,320),(1,387)]),
 ('BLUE CHASM',5,[(51,178,29),(269,130,25),(452,186,26)],
  [(0,155),(95,172),(146,186),(208,119),(240,128),(304,136),(338,172),(378,193),(410,165),(511,164)],
  [(0,78),(72,68),(116,54),(156,40),(206,36),(264,28),(309,43),(367,86),(404,65),(511,63)],
  [(2,126),(1,201),(2,391)]),
 ('CINDER VEIN',9,[(46,167,26),(212,147,24),(451,168,25)],
  [(0,143),(88,173),(133,190),(164,154),(188,147),(258,139),(308,184),(336,171),(373,126),(402,150),(511,177)],
  [(0,48),(61,36),(124,74),(206,41),(275,38),(301,78),(348,43),(408,30),(511,65)],
  [(1,127),(2,167),(4,307),(1,394)]),
 ('FAULT LINE',7,[(47,135,25),(248,187,24),(456,131,24)],
  [(0,129),(90,141),(134,169),(175,194),(215,181),(297,176),(337,150),(378,162),(417,132),(511,125)],
  [(0,32),(83,40),(119,74),(166,95),(212,75),(272,42),(318,60),(361,74),(429,29),(511,43)],
  [(3,118),(2,176),(3,344),(2,412)]),
 ('LAST WINDOW',8,[(48,173,26),(219,133,23),(453,178,24)],
  [(0,147),(81,184),(120,175),(165,130),(194,128),(260,132),(293,176),(340,191),(390,157),(425,175),(511,158)],
  [(0,55),(62,86),(108,51),(163,41),(213,28),(273,52),(319,92),(354,85),(402,53),(448,64),(511,51)],
  [(1,116),(2,167),(3,302),(1,368),(2,411)])]
# Optional singing stars. Each rests off the direct landing path.
stars=[(149,74),(282,73),(208,73),(269,141),(354,147),(265,73),(302,97),(362,112)]
def curve(points):
    data=[0]*512
    for (x,y),(u,v) in zip(points,points[1:]):
        for i in range(x,u+1):data[i]=y+(v-y)*(i-x)//(u-x)
    return data

def terrain(zone):
    _,_,pads,base,roof,_=zone
    floor,ceiling=curve(base),curve(roof)
    for x,y,r in pads:
        for side in [-1,1]:
            end=x+side*(r+11)
            for i in range(0,r+11):
                floor[x+i*side]=y if i<=r else y+(floor[end]-y)*(i-r)//11
    # The mounting plates are horizontal. Cut a short flat bench under
    # each one so a sloped ridge never disagrees with the collision edge.
    for kind,x in zone[5]:
        face=floor if kind==1 else ceiling
        if kind==4:
            # A narrow grate below the tipping ladle.
            for xx in range(x-12,x+13):floor[xx]=floor[x]
        y=face[x]
        for side in (-1,1):
            end=face[x+16*side]
            for i in range(1,16):
                face[x+i*side]=y if i<=9 else y+(end-y)*(i-9)//7
    assert all(f-c>=64 for f,c in zip(floor,ceiling))
    return floor,ceiling

def ar(numbers):return '{'+','.join(map(str,numbers))+'}'
def export():
    with Path('build/terrain.h').open('w') as out:
        print('static const Map maps[8]={',file=out)
        for n,z in enumerate(zones):
            _,grav,pads,_,_,haz=z
            floor,roof=terrain(z)
            print('{',grav,',',len(haz),',',ar(stars[n]),',',ar(map(ar,pads)),',',ar(map(ar,haz or [(0,0)])),',',ar(floor),',',ar(roof),'},',file=out)
        print('};',file=out)
    Path('build/names.h').write_text('#define NAMES {'+','.join('"'+z[0]+'"' for z in zones)+'}\n')
if __name__=='__main__':export()
