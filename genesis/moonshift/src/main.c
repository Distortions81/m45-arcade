#include "game.h"
#include "art.h"
#define DATA (*(volatile u16 *)0xc00000)
#define PORT (*(volatile u16 *)0xc00004)
#define COMMAND (*(volatile u32 *)0xc00004)
#define TILE(p,n) (((p)<<13)|(n))
#define FRONT 0x8000
#define PLANE 0xc000
#define TABLE 0xf000
#define MAP(y,x) (PLANE+(y)*128+2*(x))
#define NO_SCENE 255
extern const u16 art[];
extern void wait_vblank(void);
extern unsigned read_pad(void);
extern void stream(const u16 *,unsigned);
extern void send_scroll(const u32 *);
static const unsigned scenes[]=SCENES;
#include "names.h"
static const char *const sectors[]=NAMES;
static const char *const modes[]={"CADET","PILOT","VETERAN"};
#include "titles.h"
static const char *const tracks[]=TITLES;
#define WINDOW 0xd000
#define WIN(y,x) (WINDOW+(y)*128+2*(x))
static Game g;
static u16 sat[80*4],hud[40],info[40],card[8][40];
static u32 scroll[224];
static int count,old_scene,priority,last_card,card_dirty;
static inline void addr(unsigned a){
    COMMAND=0x40000000u|((a&0x3fff)<<16)|((a>>14)&3);
}
static void screen(int id){
    const u16 *ptr=art+scenes[id];
    PORT=0x8104;
    COMMAND=0xc0000000;
    stream(ptr,64);ptr+=64;
    addr(0xe000);stream(ptr,1792);ptr+=1792;
    addr(PLANE);stream(ptr,1792);ptr+=1792;
    addr(32*SHARED);stream(ptr+1,*ptr);
    if(id<=SC_ZONE7||id==SC_INTRO||id==SC_SCHOOL){
        addr(32*LARK0);
        stream(art+(g.cab?CAB_DATA:16*LARK0),7*9*16);
    }
    last_card=-1;
}
static void init(void){
    COMMAND=0x40000010;
    for(int i=0;i<40;i++)DATA=0;
    addr(0xfc00);for(int i=0;i<448;i++)DATA=0;
    addr(0);stream(art,SHARED*16);
    addr(WINDOW);
    for(int i=0;i<10*64;i++)DATA=FRONT|TILE(2,TYPE);
    old_scene=NO_SCENE;
}
static void text(u16 *line,int pos,const char *s,int p){
    while(*s)line[pos++]=FRONT|TILE(p,TYPE+*s++-32);
}
static void center(u16 *line,int width,const char *s,int p){
    int len=0;while(s[len])len++;
    text(line,(width-len)/2,s,p);
}
static void num(u16 *line,int pos,u32 n,int digits,int pal){
    static const u32 places[]={100000,10000,1000,100,10,1};
    for(int i=6-digits;i<6;i++){
        int c=0;
        while(n>=places[i]){n-=places[i];c++;}
        line[pos++]=FRONT|TILE(pal,TYPE+16+c);
    }
}
static void blank(u16 *row){for(int i=0;i<40;i++)row[i]=FRONT|TILE(2,TYPE);}
static void bars(u16 *row,int at,int n,int total,int ink){
    for(int i=0;i<total;i++)row[at+i]=FRONT|TILE(2,i<n?ink:BAR3);
}
/* On-cartridge checkout. The 68000 sums one page per frame, leaving the
   display, sound and controls live during a check of the declared image. */
enum { SC_CHECK=99 };
static u16 check_rows[28][40],sum,expected;
static u32 check_at,check_end;
static void centered(int y,const char *s){
    int len=0;while(s[len])len++;
    text(check_rows[y],(40-len)/2,s,1);
}
static void hex4(u16 *line,int x,int v){
    const char *h="0123456789ABCDEF";
    for(int i=0;i<4;i++)line[x+i]=TILE(1,FONT+h[(v>>(12-i*4))&15]-32);
}
extern const volatile u16 cart_header[];
static void bench_load(void){
    PORT=0x8104;
    sum=0;check_at=0x200;
    expected=cart_header[0x18e/2];
    check_end=(((u32)cart_header[0x1a4/2]<<16)|cart_header[0x1a6/2])+1;
    if(check_end<=512 || check_end>4194304 || (check_end&1))check_end=0;
    COMMAND=0xc0000000;
    stream(art+scenes[SC_TITLE]+32,32);
    /* Two palettes contain four ramps, zero supplied by the backdrop. */
    for(int i=0;i<16;i++)DATA=i<8?i*2:(i-8)*32;
    for(int i=0;i<16;i++)DATA=i<8?i*512:(i-8)*0x222;
    addr(0xe000);for(int i=0;i<1792;i++)DATA=0;
    for(int i=0;i<28;i++)for(int x=0;x<40;x++)check_rows[i][x]=0;
    centered(1,"MOONSHIFT  /  CART CHECK");
    centered(3,g.hz==50?"PAL   50 HZ":"NTSC   60 HZ");
    text(check_rows[5],4,"HEADER",1);hex4(check_rows[5],11,expected);
    text(check_rows[5],19,"READ",1);
    if(!check_end)text(check_rows[5],30,"FAIL",1);
    centered(7,"- RGB AND GREY -");
    for(int y=0;y<4;y++)for(int x=0;x<32;x++){
        int c=x>>2;
        check_rows[8+y][4+x]=c?TILE(2+(y>>1),RAMP-1+c+8*(y&1)):TILE(0,RAMP);
    }
    centered(13,"- PLAYER ONE -");
    centered(17,"- CARTRIDGE  03 -");
    centered(19,"MOONSHIFT    /    REV 1.2");
    centered(21,"M45  ARCADE    CODEX    2026");

    centered(25,"START  RETURN TO TITLE");
    for(int i=0;i<28;i++){addr(MAP(i,0));stream(check_rows[i],40);}
}
static void bench_prepare(void){

    if(check_at<check_end){
        const volatile u16 *page=cart_header+(check_at>>1);
        u16 acc=sum;
        for(int i=0;i<1000 && check_at<check_end;i++){
            acc+=*page++;check_at+=2;
        }
        sum=acc;
        hex4(check_rows[5],24,sum);
        if(check_at==check_end&&sum==expected)centered(23,"TITLE   /   U R D   U L D");
        text(check_rows[5],30,check_at<check_end?"WAIT":sum==expected?"PASS":"FAIL",1);
    }
    static const u8 bits[]={UP,DOWN,LEFT,RIGHT,A,B,C,START};
    static const char *const labels[]={"UP","DN","LT","RT","A","B","C","START"};
    for(int i=0;i<8;i++){
        int x=4+i*4;
        text(check_rows[15],x,labels[i],1);
        if(g.previous&bits[i]){
            for(int k=0;labels[i][k];k++)check_rows[15][x+k]=TILE(3,RAMP+14);
        }
    }
}
static void bench_paint(void){
    addr(MAP(5,0));stream(check_rows[5],40);
    addr(MAP(15,0));stream(check_rows[15],40);
    if(check_at==check_end){addr(MAP(23,0));stream(check_rows[23],40);}

}

static void sprite(int x,int y,int w,int h,int tile){
    if(count>=80||x>=320||y>=224||x+w*8<=0||y+h*8<=0)return;
    u16 *p=sat+4*count;
    count++;
    p[0]=y+128;
    p[1]=((w-1)<<10)|((h-1)<<8)|count;
    p[2]=tile|priority;
    p[3]=x+128;
}
static int absolute(int x){return x<0?-x:x;}
/* The same bearing stays visible from the dock through the approach.
   Crossing a target never flickers the arrow underneath a landing. */
static int target(void){
    if(g.aboard==3)return 0;
    if(g.aboard&&g.last!=0){
        const Pad *one=region(g.stage)->pads+1;
        if((g.x>>8)<one->x-(g.last==1?6:one->r))return 0;
    }
    return g.aboard==1?2:1;
}
static void bearing(int pad){
    int i=target();
    const Pad *p=region(g.stage)->pads+i;
    int dx=p->x-(g.x>>8);
    static const char *const names[]={"HOME","ONE","TWO"};
    text(info,32,names[i],i?2:3);
    if(pad!=i)text(info,dx<0?30:37,dx<0?"<":">",i?2:3);
}
static int overhead(void){
    int x=g.x>>8;
    if(g.vy>=-70)return 0;
    const Map *m=region(g.stage);
    int roof=m->roof[x];
    for(int i=-7;i<=7;i+=14)if(roof<m->roof[x+i])roof=m->roof[x+i];
    /* At full ascent a Pilot needs ~40px just to stop. */
    int v=-g.vy;
    return (g.y>>8)-roof<22+(v>>5)+(v*v>>13);
}
/* Short messages sit on top of the moving rock. A normal approach
   already has C LAND and the lock brackets right beside the ship. */
static void popup(const char *msg,int ink){
    int n=0;
    while(msg[n])n++;
    for(int i=0;i<n;i++){
        int ch=msg[i]=='#'?'0'+stars(&g):msg[i];
        sprite(160-4*n+8*i,206,1,1,FRONT|TILE(ink,TYPE+ch-32));
    }
}
static void flight_event(void){
    if(overhead()){popup(" ROOF / B BRAKE ",2);return;}
    const Map *m=region(g.stage);
    for(int i=0;i<3;i++){
        const Pad *p=m->pads+i;
        if(absolute(p->x-(g.x>>8))>p->r)continue;
        if(i==g.last&&g.vy<=0&&g.assist!=2)break;
        if(absolute(g.vx)>345||g.vy>300||(!landed_ok(&g)&&p->y-(g.y>>8)<20)){
            popup(" B BRAKE ",2);return;
        }
        if(g.assist==2&&!g.lock){popup(" RELEASE L/R ",2);return;}
        break;
    }
    if(g.warning>1)popup(" LOW FUEL ",2);
    else if(g.ring)popup(" SONG #/8 ",3);
}
static void instruments(void){
    blank(hud);blank(info);
    text(hud,2,"M",2);num(hud,3,g.stage+1,1,2);
    text(hud,6,"F",3);
    bars(hud,7,(g.fuel*10+max_fuel(&g)-1)/max_fuel(&g),10,g.warning?BAR2:BAR0);
    text(hud,19,"X",3);num(hud,20,g.lives,1,3);
    num(hud,23,occupants(&g),1,2);text(hud,24,"/2",2);
    if(g.lights&(1<<g.stage))hud[28]=FRONT|TILE(2,TINY);
    if(g.state==SELECTOR){
        blank(hud);text(hud,3,"PRACTICE",2);num(hud,13,g.stage+1,2,3);
        text(hud,17,"<",2);text(hud,19,sectors[g.stage],3);text(hud,35,">",2);
        center(info,40,"< VALLEY >    START FLY    B BACK",3);
        return;
    }
    if(g.practice)text(hud,30,"PRACTICE",2);
    else if(g.demo)text(hud,33,"DEMO",2);else num(hud,32,g.score,6,3);
    if(g.demo&&(g.state==DOCK||g.state==FLIGHT)){
        const char *keys="RELEASE",*action="COAST";
        if(g.state==DOCK){keys="READY";action="A TO LIFT";}
        else switch(g.demo_pad){
        case A:keys="HOLD A";action="LIFT";break;
        case A|LEFT:keys="A + LEFT";action="BANK";break;
        case A|RIGHT:keys="A + RIGHT";action="BANK";break;
        case B:keys="HOLD B";action=absolute(region(g.stage)->pads[target()].x-(g.x>>8))<=18?"BRAKE":"HOVER";break;
        case B|LEFT:keys="B + LEFT";action="CRUISE";break;
        case B|RIGHT:keys="B + RIGHT";action="CRUISE";break;
        case C:keys="HOLD C";action=g.lock?"LAND":"DESCEND";break;
        }
        text(info,2,keys,2);text(info,14,action,3);
        if(g.alarm){
            text(info,29,"EVAC",2);num(info,34,(g.alarm+59)/60,2,2);
        }else bearing(g.lock-1);
        return;
    }
    if(g.state==FLIGHT){
        if(g.alarm){
            text(hud,30,"EVAC  ",2);num(hud,36,(g.alarm+59)/60,2,2);
        }
        flight_event();
    }else if(g.state==DOCK){
        if(g.alarm){text(info,2,"EVAC",2);num(info,7,(g.alarm+59)/60,2,2);text(info,12,"A LIFT",3);}
        else if(occupants(&g)==1)text(info,2,"A LIFT",3);
        else if(clocked_out(&g))text(info,2,"SHIFT OVER   /   A LIFT",3);
        else if(!g.stage)text(info,2,"A LIFT  B+L/R FLY  C LAND",3);
        else text(info,2,"A LIFT  B HOVER   C LAND",3);
        if(occupants(&g)==1){
            if(g.stage==5&&!g.pour)text(info,2,"A LIFT STARTS POUR  ",2);
            text(info,22,"< HOME",3);
            text(info,29,"OR",2);
            text(info,32,g.aboard==1?"TWO  >":"< ONE",2);
        }else bearing(-1);
    }else if(g.state==BOARD){
        blank(hud);
        center(hud,40,g.perfect?"SOFT LANDING   +1500":"LANDED   +1000",2);
        if(g.age<walk_frames(&g)){
            center(info,40,"PASSENGER BOARDING",3);
        }else{
            const char *where=g.aboard==3?"< HOME   /   BOTH SEATS FULL":
                g.aboard==1?"< HOME      OR      PAD TWO >":"< HOME      OR      < PAD ONE";
            if(g.stage==5&&!g.pour)where=g.aboard==1?"< HOME   LIFT STARTS POUR   TWO >":"< HOME   LIFT STARTS POUR   < ONE";
            center(info,40,where,3);
        }
    }else if(g.state==CRASH){
        static const char *const reason[]={"","ROCK CONTACT","TOO FAST   /   BRAKE B THEN HOLD C","TILT   /   RELEASE LEFT OR RIGHT","VENT BURN","DRILL STRIKE","FALLING ROCK","WINDOW CLOSED","OUT OF FUEL","HOT METAL   /   FLY LOW AFTER POUR"};
        if(!g.demo&&g.age>=35){blank(hud);center(hud,40,g.lives?"START   /   RETRY":"START   /   CONTINUE",2);}
        int roof=g.reason==ROCK&&(g.y>>8)<region(g.stage)->roof[g.x>>8]+20;
        center(info,40,roof?"ROOF   /   BRAKE EARLIER WITH B":reason[g.reason],2);
    }else if(!g.demo&&speaking(&g))center(info,40,"A OR START   /   SHOW LINE",3);
    else if(g.state==BRIEF)center(info,40,g.demo?"MICA   /   DISPATCH":"A   LIFT      START   READY",3);
    else if(g.state==REPORT)center(info,40,g.demo?"TRANSFER COMPLETE":g.age<walk_frames(&g)?"PASSENGERS LEAVING":g.practice?"START   /   STATION LIST":"START   /   NEXT VALLEY",3);
    else if(g.state==BASE)center(info,40,g.demo?"LARK 03   /   HOME PAD":g.aboard==3?"START   /   DEPART":"UP / DOWN    START   SELECT",3);
    else if(g.state==LOST)center(info,40,"UP / DOWN    START   SELECT",3);
    else if(g.state==PAUSE)center(info,40,g.controls_open?"B OR C   BACK TO PAUSE":g.book?"<  STARS  >   C LISTEN   B BACK":g.cursor==2?"L/R VOLUME   C CONTROLS   B RESUME":"START SELECT   C CONTROLS   B RESUME",3);
}
static void card_face(int smile){
    for(int x=0;x<5;x++)for(int y=0;y<5;y++)
        card[y+1][x+3]=FRONT|TILE(3,(smile?MICA1:MICA0)+x*5+y);
}
static int has_card(void){
    if(g.state==BOARD||g.state==REPORT||(g.state==BASE&&g.aboard==3))
        return g.age>=walk_frames(&g);
    return g.state==BRIEF||g.state==PAUSE||g.state==LOST||g.state==BASE;
}
static void transmit(u16 *row,int ink){
    const char *s=dialogue(&g);
    for(int i=0;i<g.letters&&s[i];i++)row[10+i]=FRONT|TILE(ink,TYPE+s[i]-32);
}
static const char *const crew_names[]={"NELL","KIT","PAX","UMA","TEO","BO","REED","FERN","LIO","JAN","SOL","WREN","ASH","ELI","JO","BEA"};
static const char *const crew_roles[]={"CAFE COOK","BARISTA","ICE SCOUT","SURVEYOR",
            "GEOLOGIST","TECHNICIAN","MACHINIST","RIGGER","DIVER","DIVER",
            "SMELTER","CASTER","BUILDER","WELDER","SHIFT LEAD","TIMEKEEPER"};
static void message(void){
    int id=has_card()?g.state+256*g.cursor+1024*g.mix+8192*g.controls_open+(g.mute?32:0)+(g.book?64+g.page:0):0;
    static int last_letters;
    card_dirty=id!=last_card||(id&&last_letters!=g.letters);
    last_letters=g.letters;last_card=id;
    if(!id||!card_dirty)return;
    for(int j=0;j<8;j++)blank(card[j]);
    if(g.state==BOARD){
        for(int x=0;x<4;x++)for(int y=0;y<4;y++)
            card[y+1][x+3]=FRONT|TILE(3,PASSENGER+x*4+y);
        int n=g.stage*2+g.dock-1;
        text(card[1],10,crew_names[n],2);text(card[1],15,"/",3);text(card[1],17,crew_roles[n],2);
        num(card[1],30,occupants(&g),1,2);text(card[1],31,"/2",2);
        transmit(card[3],3);
        text(card[5],10,g.demo?"LARK 03   /   DEMO":speaking(&g)?"A OR START   SHOW LINE":"A  LIFT     START  CLOSE",2);
        return;
    }
    card_face(g.state==REPORT||g.state==BASE);
    if(g.state==BRIEF){
        static const char *const advice[]={
          "GOLD PADS OUT. BLUE HOME.","CROSS HIGH WHEN VENTS GLOW.","SLIP UNDER THE DRILL BIT.","FLY LOW PAST THE DRILL.",
          "UNDER DRILL. UP PAST VENT.","FLY LOW AFTER THE POUR.","WAIT FOR THE ROCK TO FALL.","FIRST PICKUP STARTS EVAC."};
        text(card[1],10,"MICA /",2);text(card[1],17,sectors[g.stage],2);transmit(card[3],3);text(card[5],10,advice[g.stage],3);
    }else if(g.state==PAUSE){
        if(g.controls_open){
            text(card[1],10,"A OR UP     LIFT",2);
            text(card[3],10,"LEFT/RIGHT  BANK",3);
            text(card[5],10,"B HOVER   B + L/R CRUISE",2);
            text(card[7],10,"HOLD C      LAND ON PAD",3);
        }else if(g.book){
            static const char *const lines[]={
                "ONE CUP ON THE SILL.","STEAM WRITES ON THE GLASS.",
                "THE FOREST KNOCKS TWICE.","THE FACTORY STOPS TO HEAR.",
                "UNDER THREE MILES OF ICE","SOMEBODY HUMS THE NEXT BAR.",
                "A BRIDGE OF EIGHT NOTES","CARRIES THE NIGHT SHIFT HOME."};
            text(card[1],10,sectors[g.page],2);
            text(card[3],10,g.lights&(1<<g.page)?lines[g.page]:"A STAR IS STILL OUT THERE.",3);
            for(int j=0;j<8;j++){
                int col=11+j*3;
                card[5][col]=FRONT|TILE(2,g.lights&(1<<j)?TINY:TYPE+14);
                if(j==g.page){text(card[5],col-1,">",3);text(card[5],col+1,"<",3);}
            }
        }else{
            static const char *const choices[]={"RESUME FLIGHT","STAR LOG","MUSIC","END FLIGHT"};
            for(int j=0;j<4;j++){
                text(card[1+j*2],12,choices[j],j==g.cursor?2:3);
                if(j==g.cursor)text(card[1+j*2],10,">",2);
            }
            text(card[5],20,"<",2);text(card[5],29,">",2);
            if(g.mute)text(card[5],23,"OFF",2);
            else bars(card[5],23,g.mix,4,BAR0);
            num(card[3],30,stars(&g),1,2);text(card[3],31,"/8",2);
        }
    }else if(g.state==LOST){
        text(card[1],10,"RESERVE CRAFT DEPLETED",2);
        text(card[3],12,"RETRY THIS MISSION",g.cursor?3:2);
        text(card[5],12,g.practice?"STATION LIST":"RETURN TO TITLE",g.cursor?2:3);
        text(card[3+2*g.cursor],10,">",2);
    }else if(g.state==BASE){
        text(card[1],10,occupants(&g)==2?"BOTH SEATS FULL":"ONE STILL OUT THERE",2);
        if(occupants(&g)==2){
            transmit(card[3],3);
            text(card[5],10,"STRAP IN. WE ARE LEAVING.",3);
        }else{
            text(card[3],12,"GO BACK FOR ONE",g.cursor?3:2);
            text(card[5],12,"LEAVE NOW",g.cursor?2:3);
            text(card[3+2*g.cursor],10,">",2);
        }
    }else{
        transmit(card[1],2);
        num(card[3],10,g.crew,2,3);text(card[3],13,"MINERS SAFE",3);
        text(card[5],10,"FUEL BONUS",3);num(card[5],22,g.stamp,4,2);
    }
}
static void pilot(int x,int y,int angle,int engine){
    int n=(absolute(angle)+2)>>2;
    sprite(x-12,y-12,3,3,TILE(2,LARK0+9*n)|(angle<0?0x800:0));
    if(engine){
        int c=wave(16-n*2),s=wave(n*2);
        if(angle<0)s=-s;
        if(n<=1)sprite(x-4-(s>>2),y+7,1,2,TILE(2,engine==1||(g.frame&2)?JET1:JET0));
        else for(int d=8;d<=18;d+=3)sprite(x-4-(s*d>>5),y-4+(c*d>>5),1,1,TILE(3,d>15?DUST:GLINT));
    }
}
static void debris(int x,int y,int t){
    if(t>=43)return;
    for(int j=0;j<8;j++){
        int v=wave(j*8+t/4)*t;
        int w=wave(16+j*8+t/4)*t;
        sprite(x-4+(v>>5),y-4+(w>>5)+(t*t>>6),1,1,TILE(2,t<16?EMBER:j&1?DUST:GLINT));
    }
}
/* Everything here sits behind the ship in sprite order. Light sources
   respond to the rescued star without adding new collision surfaces. */
static void weather(int t){
    int offset=g.cam/3,lit=g.lights&(1<<g.stage);
    switch(g.stage){
    case 0:
        for(int j=0;j<4;j++){
            int n=(t/2+9*j)&31;
            sprite(84-offset+(wave(2*n)>>3),105-n,1,1,TILE(0,g.aboard==3&&j==2?HEART:lit&&j==2?GLINT:DUST));
        }
        break;
    case 1:case 5:
        if(g.stage==1){
            for(int j=0;j<3;j++){
                int x=(j==0?88:j==1?238:325)+wave((t>>3)+j*20);
                int y=x<143?92+(x-48)*14/95:106-(x-143)/10;
                sprite(x-11-offset,y,3,3,TILE(0,TRAM));
            }
        }
        for(int j=0;j<10;j++){
            int v=((t>>1)+j*43)%158;
            sprite(((j*107+(wave(j*47+t/2)>>2)-offset)&511)-8,g.stage==1?27+v:183-v,
                1,1,TILE(2,g.stage==1||j%3?DUST:EMBER));
        }
        break;
    case 2:{
        static const u16 tree[]={61,103,199,265,295,323,371};
        static const u8 peak[]={65,99,108,95,59,87,62};
        for(int j=0;j<7;j++){
            int echo=g.age-walk_frames(&g)-28-4*absolute(j-(g.dock==1?3:6));
            if(g.state==BOARD&&echo>=0&&echo<24)
                sprite(tree[j]-offset-3,peak[j]-4-(echo>>1),1,1,TILE(3,echo%12<6?NOTE:GLINT));
            else if(((t+19*j)&63)<(lit?32:10))sprite(tree[j]-offset-3,peak[j]-3,1,1,TILE(3,GLINT));
        }
        break;}
    case 3:
        if(g.aboard==3){
            sprite(54-offset,95,2,2,TILE(2,(t&32)?PUNCH0:PUNCH1));
        }else for(int j=0;j<5;j++)sprite(58-offset+(wave(t>>2)*j>>4),99-(wave((t>>2)+16)*j>>4),1,1,TILE(2,DUST));
        break;
    case 4:
        for(int j=0;j<6;j++){
            int u=26+61*j-offset+(wave(t/2+j*12)>>2);
            sprite(u,135+(j*9)%27,1,1,TILE(3,DUST));
        }
        /* One wish goes down, two come up holding hands. */
        if(g.aboard&2){
            for(int j=0;j<2;j++){
                int x=(g.x>>8)+18+j*10,y=144+(wave(t/2+j*5)>>2)+j*4;
                if(x<504&&region(g.stage)->floor[x+4]>y+12)
                    sprite(x-g.cam,y,1,1,TILE(0,FISH));
            }
        }
        break;
    case 6:
        for(int i=0;i<4;i++)sprite(150-offset+i*11,140+((t+i*11)&31),1,1,TILE(2,i&1?DUST:EMBER));
        if(lit&&g.aboard==3&&g.state!=CRASH)for(int i=0;i<8;i++){
            int n=(t>>2)&7;
            sprite(87-offset+i*20,102+(wave(4*i)>>3),1,1,TILE(3,n==i?NOTE:DUST));
        }
        break;
    case 7:
        for(int i=0;i<7;i++)sprite(26+i*51-offset,42+((t*(i%3+1)+i*71)&127),1,1,TILE(2,i&1?DUST:EMBER));
        break;
    }
}
/* A brief sweep from the radio towards the new line. The portrait and
   text never blink. Only the small transmitter changes brightness. */
static void signal(int x,int y,int elapsed,int talking){
    if(elapsed<0)return;
    int beat=elapsed%g.hz;
    if(elapsed<g.hz||talking){
        int lit=beat<g.hz/4||(beat>=g.hz/2&&beat<3*g.hz/4);
        sprite(x,y,2,2,FRONT|TILE(lit?3:2,SIGNAL));
    }
    if(elapsed<g.hz/2){
        int dx=(elapsed*208)/(g.hz/2);
        sprite(x+15+dx,y-5,1,1,FRONT|TILE(2,GLINT));
        sprite(x+5+dx,y-5,1,1,FRONT|TILE(3,DUST));
    }
}
static void flight(void){
    const Map *m=region(g.stage);
    int x=(g.x>>8)-g.cam,y=g.y>>8,t=g.clock;
    if(g.state==BRIEF||g.state==REPORT||g.state==BOARD||(g.state==BASE&&g.aboard==3)){
        int age=g.age-(g.state==BRIEF?0:walk_frames(&g));
        if(age>=0){
            signal(63,g.state==REPORT?20:36,age,speaking(&g));
            if(!g.demo&&!speaking(&g)){
                int start=g.state==REPORT?64:g.state==BRIEF?48:88;
                if(g.state==BOARD)sprite(61+((wave(g.frame)>>4)),52,2,2,FRONT|TILE(2,TURN)|0x800);
                else sprite(start-20+(wave(g.frame)>>4),204,2,2,FRONT|TILE(2,TURN)|0x800);
            }
        }else if(age>=-24){
            /* Carry the eye from the hatch to the arriving portrait. */
            int rise=24+age;
            sprite(x-8+((46-x)*rise)/24,y-27+((68-y)*rise)/24,2,2,
                   FRONT|TILE(3,SIGNAL));
        }
    }
    int sx=m->star[0]-g.cam,sy=m->star[1];
    if(!(g.lights&(1<<g.stage))){
        sprite(sx-8,sy-8+(wave(t>>1)>>4),2,2,TILE(2,t&16?STAR1:STAR0));
        for(int i=0;i<3;i++)sprite(sx-4+(wave(t+21*i)>>1),sy-4+(wave(t+21*i+16)>>2),1,1,TILE(3,DUST));
    }else if(g.ring>30){
        int n=78-g.ring;
        int lift=sy-35<n?sy-35:n;
        sprite(sx-16,sy-10-(lift>>1),4,1,TILE(2,STARPTS));
        for(int i=0;i<4;i++){
            int dx=(i&1?1:-1)*(8+(n>>1)+(i&2)*4);
            sprite(sx+dx-4,sy+4-(lift>>1)+(wave(n*2+13*i)>>2),1,1,TILE(2,i<2?NOTE:GLINT));
        }
    }
    /* The walking passenger passes in front of the landing gear. */
    if(g.state==BOARD&&g.age<walk_frames(&g)){
        const Pad *pad=m->pads+g.dock;
        int n=(g.age*32)/walk_frames(&g);
        int suit=g.dock==1?CREW0:MATE0;
        int dx=((32-n)*(pad->r-8))>>5;
        sprite(pad->x-g.cam+dx-8,pad->y-15-(n>>3)-((n>>2)&1),2,2,
               TILE(2,suit+(n&4?CREW1-CREW0:0))|0x800);
    }
    if(g.state==CRASH||g.state==LOST)debris(x,y,g.state==LOST?50:g.age);
    else pilot(x,y,g.angle,g.burn);
    /* Echo the held controls where the viewer is watching the ship. */
    if(g.demo&&g.state==FLIGHT){
        int key=g.demo_pad&A?'A':g.demo_pad&B?'B':g.demo_pad&C?'C':'-';
        int top=y<50?y+15:y-22;
        sprite(x-12,top,1,1,TILE(2,TYPE+((g.demo_pad&LEFT)?'<':' ')-32));
        sprite(x-4,top,1,1,TILE(2,TYPE+key-32));
        sprite(x+4,top,1,1,TILE(2,TYPE+((g.demo_pad&RIGHT)?'>':' ')-32));
    }
    for(int i=0;i<3;i++){
        const Pad *p=m->pads+i;
        int a=p->x-g.cam,b=p->y;
        int need=i?!(g.aboard&(1<<(i-1))):g.aboard;
        int close=g.state==FLIGHT&&absolute(x-a)<=p->r;
        int suit=i==2?MATE0:CREW0;
        int wavehand=(t&16)?CREW1-CREW0:0;
        int step=p->r-8;
        if(i&&need)sprite(a+step-8,b-15,2,2,TILE(2,suit+wavehand)|0x800);
        if(need&&g.dock!=i&&!close){
            int blink=(g.frame%g.hz)<g.hz/4;
            int h=b-43+(wave(g.frame>>1)>>3);
            sprite(a-8,h,2,2,TILE(blink?3:2,i?MARK1:MARK0));
        }
        /* Bring the first approach hint into the pilot's sightline. */
        if(!g.demo&&close&&need&&!g.lock&&g.vy>=0&&g.vy<=300&&absolute(g.vx)<=345
           &&absolute(x-a)<=p->r-7&&b-y>=29&&g.assist!=2&&!overhead())
        {
            sprite(x-20,y+14,3,1,TILE(2,LANDKEY));
            sprite(x+4,y+14,2,1,TILE(2,LANDKEY+3));
        }
        if(g.state==FLIGHT&&(g.lock==i+1||(close&&g.vy>=0&&b-y<=32))){
            int lock=absolute(x-a)<=p->r-7&&landed_ok(&g);
            int span=lock?14:18+((t>>3)&3);
            int shape=!lock?LOCK0:i&&need&&soft_landing(&g)?SOFT:LOCK1;
            for(int j=-1;j<=1;j+=2)
                sprite(a-4+j*span,b-11,1,1,TILE(2,shape)|(j>0?0x800:0));
        }
        if(!i&&(g.state==REPORT||(g.state==BASE&&g.aboard==3))){
            /* Run out of opposite hatches, then turn to wave. */
            for(int j=0;j<2;j++){
                if(!(g.aboard&(1<<j)))continue;
                int n=(g.age<walk_frames(&g)?(g.age*36)/walk_frames(&g):36+(g.age>>2))-8*j;
                if(n<0)continue;
                int walk=n>28?step:(step*n)/28;
                int flip=(n<28?!j:j)?0x800:0;
                int hand=(n<28?(n&4):(n&8))?CREW1-CREW0:0;
                sprite(a-8+(j?walk:-walk),b-15-(n<28?((n>>2)&1):0),2,2,TILE(2,(j?MATE0:CREW0)+hand)|flip);
            }
        }
        if((t&31)<10)for(int j=-1;j<=1;j+=2)sprite(a-4+j*(p->r-2),b-8,1,1,TILE(i?2:3,GLINT));
    }
    for(int i=0;i<m->count;i++){
        int a=g.hx[i]-g.cam,b=g.hy[i],r=g.extent[i];
        if(a<-16||a>348)continue;
        switch(m->hazard[i].type){
        case 1:
            if(r==-1){
                for(int j=0;j<3;j++)sprite(a-9+j*5,b-5-((t+5*j)&15),1,1,TILE(2,EMBER));
            }else if(r>0){
                int h=(r+7)>>3;
                sprite(a-8,b-h*8,1,h,TILE(2,(t&2)?GAS1:GAS0));
                sprite(a,b-h*8,1,h,TILE(2,4+((t&2)?GAS1:GAS0)));
            }
            break;
        case 2:{
            if(!r)break;
            int h=(b-m->roof[g.hx[i]]+3)>>3;
            sprite(a-8,b-8,2,2,TILE(2,(t&4)?BIT1:BIT0));
            if(h)sprite(a-4,b-h*8-4,1,h,TILE(2,SHAFT));
            break;}
        case 4:{
            int n=g.pour;
            int pot=(n>=84&&n<156)?POT2:(n>=42&&n<172)?POT1:POT0;
            sprite(a-24,b-22,4,3,TILE(2,pot));
            if(n>=42&&n<96){
                for(int j=0;j<3;j++)sprite(a-4+(wave(t+17*j)>>3),b-4+((t+11*j)&31),1,1,TILE(2,EMBER));
            }
            if(r){
                for(int v=0;v<r;v+=32){
                    int h=r-v>32?4:(r-v+7)>>3;
                    int pattern=(t&4)?FLOW1:FLOW0;
                    if(h==4)sprite(a-8,b+v,2,4,TILE(2,pattern));
                    else{
                        sprite(a-8,b+v,1,h,TILE(2,pattern));
                        sprite(a,b+v,1,h,TILE(2,pattern+4));
                    }
                }
            }
            if(n>=112&&n<171){
                int base=m->floor[g.hx[i]];
                for(int j=0;j<6;j++){
                    int u=(t+11*j)&15;
                    sprite(a-4+(j&1?u:-u),base-6-(u*(16-u)>>3),1,1,TILE(2,u<8?GLINT:EMBER));
                }
            }
            break;}
        case 3:
            if(r){
                sprite(a-8+((t&2)&&b<m->roof[g.hx[i]]+7),b-8,2,2,TILE(2,STONE));
                if(b<m->roof[g.hx[i]]+7){
                    int drop=t&15;
                    sprite(a-4,b+9+drop,1,1,TILE(2,drop<8?CRUMBLE:CHIPS));
                }
            }
            break;
        }
    }
    /* Repeat the inward direction beside the flight path. The warning
       remains visible on a CRT even when the edge rails are cropped. */
    if(g.state==FLIGHT||g.state==DOCK||g.state==BOARD){
        for(int side=0;side<2;side++){
            int at=(side?496:16)-g.cam,dir=side?-1:1;
            int mid=side?478:34;
            int cy=(m->roof[mid]+m->floor[mid])/2;
            int drift=(g.frame>>2)&7;
            for(int j=-1;j<=1;j++){
                int h=cy-8+j*26;
                if(h>m->roof[mid]&&h+16<m->floor[mid])
                    sprite(at-8+dir*(11+drift),h,2,2,TILE(2,TURN)|(side?0:0x800));
            }
        }
    }
    weather(t);
}
static void radio(int x,int y,int happy){
    int tile=happy?MICA1:MICA0;
    for(int i=0;i<5;i++){
        sprite(x+i*8,y,1,4,TILE(3,tile+5*i));
        sprite(x+i*8,y+32,1,1,TILE(3,tile+5*i+4));
    }
}
static void intro(void){
    const int t=g.age;
    const int page=INTRO_PAGE_SECONDS*g.hz;
    int p=(t>=page)+(t>=2*page);
    static const char *const line1[]={"02.14    SHACKLETON RIFT","MICA   /   NIGHT DISPATCH","LARK 03   /   TWO SEATS"};
    blank(hud);blank(info);blank(card[0]);
    text(hud,9,line1[p],2);
    const char *speech=dialogue(&g);
    int col=9;
    u16 *line=info;
    for(int i=0;i<g.letters&&speech[i];i++){
        if(speech[i]=='|'){line=card[0];col=9;}
        else line[col++]=FRONT|TILE(3,TYPE+speech[i]-32);
    }
    for(int i=2;i<=7;i++)hud[i]=info[i]=card[0][i]=0;
    radio(20,168,p==2);
    signal(56,180,t-p*page,speech[g.letters]!=0);
    sprite(100,90,2,2,TILE(2,t&16?CREW1:CREW0));
    sprite(203,96,2,2,TILE(2,t&16?CREW0:CREW1));
    for(int i=0;i<7;i++){
        int n=(t+9*i)&31;
        sprite((i&1?142:168)+((i&1?1:-1)*n>>2),110+(n*n>>5),1,1,TILE(2,n>13?DUST:EMBER));
    }
    /* Keep Lark in shot until Mica gives the order to fly. */
    int flight=t-2*page-2*g.hz;
    if(flight<0)flight=0;
    pilot(60+flight*2,64+(wave(t>>1)>>3)-(flight>>2),flight?10:0,1);
    /* Only change the strip of sky behind the hint, once per opening. */
    if(t==INTRO_HINT_SECONDS*g.hz){
        blank(card[1]);
        text(card[1],1,g.demo?"ANY BUTTON TO EXIT":"A OR START TO SKIP",3);
    }
}
static void ark(int x,int y,int thrust){
    for(int i=0;i<3;i++)for(int j=0;j<2;j++)sprite(x+i*32,y+j*32,4,4,TILE(2,ARK00+(i*2+j)*16));
    if(thrust)for(int j=0;j<3;j++)
        sprite(x+19+24*j,y+61,1,2,TILE(2,(g.frame&2)?JET1:JET0));
}
static void evacuation(void){
    int t=g.age;
    blank(hud);blank(info);
    center(hud,40,t<70?"CLAMPS RELEASED":"LANTERN   /   LIFTOFF",2);
    center(info,40,g.crew==16?"MICA    ALL LIGHTS GREEN":"MICA    HOLD ON TIGHT",3);
    int d=t>70?t-70:0;
    int y=98-(d*d>>7);
    ark(112+(t<96?(t&1):0),y,t>=58);
    for(int i=0;i<10;i++){
        int v=(t+i*37)&63;
        int a=110-((v*(1+(i&1)))>>1);
        if(i&2)a=312-a;
        sprite(a,154-(v>>1),1,1,TILE(2,(i&1)?EMBER:DUST));
    }
    for(int i=0;i<6;i++)sprite(8+i*53,((t*2+i*51)&255)-32,2,2,TILE(2,STONE));
}
static void ending(void){
    blank(hud);blank(info);blank(card[0]);blank(card[1]);
    int ending=g.crew==16?2:g.crew>=12?1:0;
    static const char *const titles[]={"A SECOND FLIGHT","SIGNAL FOUND","SIXTEEN LIGHTS"};
    static const char *const one[]={"THE EMPTY SEATS CAN WAIT.","ANOTHER CALL FROM THE RIFT.","THAT IS EVERY LAST ONE."};
    static const char *const two[]={"WE GO BACK AT SUNRISE.","THE RELIEF SHIP HEARD US.","I CAN TURN THE LIGHT OFF."};
    text(hud,9,titles[ending],2);text(info,9,one[ending],3);text(card[0],9,two[ending],3);
    if(!g.demo&&g.age>=5*g.hz)text(hud,31,"START >",3);
    text(card[1],3,"SAFE",2);num(card[1],8,g.crew,2,3);text(card[1],10,"/16",2);
    text(card[1],16,"SCORE",2);num(card[1],22,g.score,6,3);
    if(!g.used)text(card[1],33,"1CC",2);
    for(int i=2;i<=7;i++)hud[i]=info[i]=card[0][i]=0;
    radio(20,151,ending>0);
    signal(56,164,g.age,0);
    int t=g.age;
    if(g.lights==255){
        int cross=chime_frame(&g,8);
        if(g.tones){
            blank(card[0]);
            text(card[0],9,t<cross?"THERE IS OUR SONG.":"I CAN HEAR THE TRAIN AGAIN.",3);
        }
        /* Every recovered note builds one span. Keep the three bands
           separate so the train, truss and stars each fit an H40 line. */
        for(int i=0;i<g.tones;i++){
            int age=t-chime_frame(&g,i);
            int x=32+32*i;
            sprite(x,100,4,1,TILE(2,SPAN));
            sprite(x+8,108-(age<12?(12-age)>>1:0),2,2,TILE(2,(t&16)?STAR1:STAR0));
        }
        if(t>=cross&&t<cross+240){
            int head=(t-cross)*2-30;
            for(int j=0;j<3;j++)sprite(head-32*j,84,4,2,TILE(2,j?COACH:ENGINE));
        }
    }
    for(int i=2;i<=7;i++)card[0][i]=0;
    ark(112+(wave(t>>2)>>2),g.lights==255?14:19+(wave(t>>1)>>3),0);
    for(int i=0;i<16;i++){
        if(!(g.manifest&(1u<<i)))continue;
        int delta=t-i*9;
        if(delta>=0)sprite(32+16*i,124+(delta<15?delta-15:0),2,2,TILE(2,(i&1?MATE0:CREW0)+((t+7*i)&16?0:CREW1-CREW0)));
    }
}
static void flight_school(void){
    static const struct {const char *action,*why,*pad,*cue;} steps[]={
        {"HOLD A TO LIFT OFF.","TRAINING PAUSES EACH STEP.","A OR UP","A OR UP   LIFT"},
        {"SWITCH TO B AND HOLD.","B STOPS YOU IN MIDAIR.","B","HOLD B   HOVER"},
        {"LET GO OF B. HOLD RIGHT.","WATCH THE NOSE TILT.","RIGHT","RIGHT   BANK"},
        {"NOW LET GO OF RIGHT.","THE SHIP LEVELS ITSELF.","RELEASE","RELEASE RIGHT   LEVEL"},
        {"HOLD B AND RIGHT TOGETHER.","B HOLDS THE TILT AND HEIGHT.","B + RIGHT","B + RIGHT   CRUISE"},
        {"RELEASE RIGHT. HOLD B.","BRAKE OVER THE GOLD PAD.","B","HOLD B   BRAKE"},
        {"SWITCH TO C AND HOLD.","C CENTERS YOU AS YOU LAND.","C","HOLD C   LAND"},
        {"NICE LANDING. YOU ARE READY.","B + LEFT OR RIGHT TO CRUISE.","B + L/R","B + LEFT OR RIGHT   CRUISE"}
    };
    int n=g.lesson,done=n==CLEARED;
    int x=g.x>>8,y=g.y>>8;
    blank(card[0]);blank(card[1]);blank(card[2]);
    text(hud,9,"MICA / FLIGHT SCHOOL",2);
    if(done)text(hud,33,"PASS",2);
    else {num(hud,33,n+1,1,2);text(hud,34,"/7",2);}
    int held=n==TRY_LIFT&&!g.dock&&(g.previous&(A|UP));
    text(card[0],9,held?"LET GO. THEN HOLD A TO LIFT.":steps[n].action,3);
    text(card[1],9,steps[n].why,3);
    radio(20,9,done);
    center(info,40,steps[n].cue,2);
    if(done)center(card[2],40,g.from_guide?"A AGAIN     START GUIDE":"A AGAIN     START FLY",3);
    else center(card[2],40,"START   PAUSE / CONTROLS",3);
    pilot(x,y,g.angle,g.burn);
    /* Keep the cue in sight as the ship moves across the practice bay. */
    const char *key=steps[n].pad;
    if(n==TRY_LIFT)key="A";
    if(n==TRY_CRUISE)key="B >";
    if(n==TRY_BANK)key=">";
    if(!done){
        int len=0;while(key[len])len++;
        for(int i=0;i<len;i++)
            sprite(x-4*len+8*i,y-25,1,1,TILE(2,TYPE+key[i]-32));
    }
    if(n==TRY_CRUISE){
        for(int j=0;j<3;j++){
            int a=x+29+22*j+((g.frame>>2)&7);
            if(a<237)sprite(a-8,y-8,2,2,TILE((g.frame/12)%3==j?3:2,TURN)|0x800);
        }
    }
    if(n>=TRY_BRAKE){
        for(int j=-1;j<=1;j+=2)
            sprite(236+j*18,152,1,1,TILE(2,done?SOFT:n==TRY_LAND?LOCK1:LOCK0)|(j>0?0x800:0));
    }else sprite(232,134+(wave(g.frame>>1)>>3),2,2,TILE(2,MARK1));
}
static void menu(int scene){
    blank(hud);blank(info);
    switch(scene){
    case SC_TITLE:{
        static const char *const names[]={"GUIDE","DEMO","RADIO","ART","TEST"};
        static const u8 column[]={3,11,18,26,32};
        blank(card[0]);blank(card[1]);
        text(card[0],15,"START GAME",g.cursor?3:2);
        if(!g.cursor)text(card[0],13,">",2);
        text(hud,12,"<",2);text(hud,27,">",2);center(hud,40,modes[g.mode],3);
        for(int i=0;i<5;i++){
            int picked=g.cursor==i+1;
            text(card[1],column[i],names[i],picked?2:3);
            if(picked)text(card[1],column[i]-1,">",2);
        }
        text(info,14,"BEST",3);num(info,20,g.best[g.mode],6,2);
        if(g.bonus)sprite(224,199,2,2,TILE(2,(g.frame&16)?STAR0:STAR1));
        if((g.frame&63)<22)sprite(253,23,1,1,TILE(3,GLINT));
        if((g.frame&63)>=40)sprite(67,25,1,1,TILE(3,GLINT));
        for(int i=0;i<4;i++){
            int n=(g.frame+i*4)&15;
            sprite(220-(n>>1)+i,136+(n>>1),1,1,TILE(3,DUST));
        }
        break;}
    case SC_CALLS:{
        int i=g.call;
        blank(card[0]);blank(card[1]);
        text(hud,13,crew_names[i],2);text(hud,19,"/",3);text(hud,21,crew_roles[i],2);
        text(info,13,sectors[i>>1],3);num(info,29,i+1,2,2);text(info,31,"/16",3);
        sprite(43,56,4,4,FRONT|TILE(3,CONTACT0+16*i));
        const char *line=dialogue(&g);
        int r=0,col=4;
        for(int k=0;k<g.letters&&line[k];k++){
            if(line[k]=='|'){r=1;col=4;}
            else card[r][col++]=FRONT|TILE(3,TYPE+line[k]-32);
        }
        if(speaking(&g))sprite(80,64,2,2,FRONT|TILE(g.frame&16?2:3,SIGNAL));
        for(int j=0;j<2;j++)for(int k=0;k<3;k++){
            int angle=21*k+(speaking(&g)?g.age:0);
            sprite(131+j*50+(wave(angle)>>2),159+(wave(angle+16)>>2),1,1,TILE(3,GLINT));
        }
        break;}
    case SC_JUKE:
        num(hud,5,g.track+1,2,2);center(hud,40,tracks[g.track],3);
        if(g.notice)center(info,40,g.cab?"NIGHT CAB   /   ON DUTY":"LARK 03   /   BACK ON DUTY",2);
        else if(g.dial)center(info,40,g.dial==1?"TAPE   /   02  --  --":"TAPE   /   02  01  --",2);
        else if(g.age>7*g.hz&&((int)g.age/(5*g.hz))%2)
            center(info,40,"LOST TAPE   /   A ON 02  01  04",2);
        else center(info,40,g.mute?"MUSIC OFF":g.bonus?"13 TRACKS":"12 TRACKS",2);
        if(g.cab)sprite(190,42+(wave(g.frame)>>3),3,3,TILE(2,CAB_BADGE));
        radio(140,32,(g.frame&63)>47);
        for(int i=0;i<16;i++){
            int h=g.mute?0:1+((wave((g.frame>>1)+i*7)+32)>>4);
            for(int j=0;j<h;j++)sprite(65+i*12,114-j*8,1,1,TILE(j>2?2:3,VU));
        }
        break;
    case SC_THANKS:
        if(!g.demo&&g.lights==255&&g.age>=180)
            center(info,40,"RADIO   /   HOLD UP AND TAP ABACAB",2);
        else if(g.lights==255)center(info,40,"BORROWED STARS   /   TRACK 13",2);
        else {text(info,12,"STARS FOUND",3);num(info,25,stars(&g),1,2);text(info,26,"/8",2);}
        break;
    case SC_GUIDE:
        if(g.state==SCHOOL){
            for(int i=0;i<7;i++)blank(card[i]);
            center(card[0],40,"TRAINING PAUSED",2);
            text(card[2],14,"RESUME",g.cursor?3:2);
            text(card[4],14,g.from_guide?"BACK TO GUIDE":"SKIP TRAINING",g.cursor?2:3);
            text(card[2+2*g.cursor],12,">",2);
            center(info,40,"START SELECT     B RESUME",3);
        }
        break;
    case SC_SCHOOL:flight_school();break;
    case SC_INTRO:intro();break;
    case SC_LAUNCH:evacuation();break;
    case SC_HOME:ending();break;
    }
}
static int scene_for_game(void){
    switch(g.state){
    case TITLE:return SC_TITLE;
    case HELP:return g.guide?SC_GUIDE2:SC_GUIDE;
    case JUKE:return SC_JUKE;
    case CALLS:return SC_CALLS;
    case MUSEUM:return SC_ARCHIVE0+g.art;
    case CHECK:return SC_CHECK;
    case SCHOOL:return g.controls_open?SC_GUIDE:SC_SCHOOL;
    case INTRO:return SC_INTRO;
    case ESCAPE:return SC_LAUNCH;
    case ENDING:return SC_HOME;
    case CREDITS:return SC_THANKS;
    default:return SC_ZONE0+g.stage;
    }
}
static int music(void){
    switch(g.state){
    case JUKE:return g.track;
    case CALLS:return 9;
    case SCHOOL:case INTRO:return 9;
    case ESCAPE:return 10;
    case ENDING:return 11;
    case CREDITS:return g.lights==255?12:11;
    case TITLE:case CHECK:case HELP:case MUSEUM:return 0;
    default:return g.alarm?10:g.stage+1;
    }
}
/* A rescued note sends two wavefronts through the sky. Stay inside the
   four-pixel margin in valley() and never move the collidable plane. */
static void echo(int sy,int age){
    static const s8 shape[]={
        1,1,2,2,3,3,4,4,4,4,3,2,1,0,-1,-2,-3,-4,-4,-4,-4,-3,-3,-2,-2,-1,-1};
    int drift=g.cam/3;
    u32 terrain=(u32)(u16)-g.cam<<16;
    for(int i=0;i<(int)sizeof shape;i++){
        int r=3*age-i;
        if(r<0)break;
        int b=drift+shape[i];
        if(b<0)b=0;
        if(b>64)b=64;
        u32 v=terrain|(u16)-b;
        if(sy-r>=16)scroll[sy-r]=v;
        if(sy+r<208)scroll[sy+r]=v;
    }
}
static int old_cam,old_echo,scroll_dirty;
static int full_height,restore_rock;
static void prepare(int scene,int loading){
    count=0;priority=0;
    scroll_dirty=loading;
    if(scene<=SC_ZONE7){
        int pulse=g.ring>26?g.ring:0;
        int open=g.state==FLIGHT&&!g.demo;
        restore_rock=open&&!full_height&&!loading;
        if(loading||g.cam!=old_cam||pulse!=old_echo||open!=full_height){
            full_height=open;
            old_echo=pulse;
            scroll_dirty=1;old_cam=g.cam;
            u32 parallax=((u32)(u16)-g.cam<<16)|(u16)(-g.cam/3);
            for(int y=16;y<224;y++)scroll[y]=parallax;
            if(!open)for(int y=208;y<216;y++)scroll[y]=0;
        }
        instruments();message();flight();
    }else{
        if(loading)for(int y=0;y<224;y++)scroll[y]=0;
        if(scene==SC_CHECK)bench_prepare();else menu(scene);
    }
    if(scene==SC_ZONE4){
        scroll_dirty=1;
        int drift=g.cam/3;
        for(int y=136;y<194;y++){
            int ripple=wave(g.clock+(y-136)*4)>>4;
            if(drift+ripple<0||drift+ripple>64)ripple=0;
            scroll[y]=((u32)(u16)-g.cam<<16)|(u16)(-drift-ripple);
        }
    }
    if(scroll_dirty&&scene<=SC_ZONE7&&old_echo)echo(region(g.stage)->star[1],78-old_echo);
    if(!count)sprite(0,0,1,1,0);
    sat[count*4-3]&=0xff00;
}
static void row(int y,u16 *p){
    addr(MAP(y,0));stream(p,40);
}
static void paint(int scene,int loading){
    addr(TABLE);stream(sat,count*4);
    if(scroll_dirty){addr(0xfc00);send_scroll(scroll);}
    if(scene<=SC_ZONE7){
        /* Let the cockpit stay bright while the valley recedes on pause.
           Only planes 0 and 1 are dimmed. */
        static int dim;
        if(loading)dim=0;
        int wanted=g.state==PAUSE?4:0;
        if(dim!=wanted){
            dim+=dim<wanted?1:-1;
            COMMAND=0xc0000000;
            stream(art+DUSK_DATA+scene*512+(7-dim)*64,32);
        }
        if(g.lights&(1<<g.stage)){
            /* CRAM slot 14 lights up each station as its song returns. */
            COMMAND=0xc01c0000u;
            DATA=g.ring>63?0xeee:(g.clock&32)?0x6ee:0x4ac;
        }
        /* Four 8x8 tiles per frame during the walk. Finish long before
           the portrait is shown, even on PAL or an expedited boarding. */
        if(g.state==BOARD&&g.age<4){
            int n=g.stage*2+g.dock-1;
            addr(32*PASSENGER+128*g.age);
            stream(art+PORTRAIT_DATA+256*n+64*g.age,64);
        }
        if(card_dirty){
            if(last_card){
                for(int j=1;j<=7;j++){
                    addr(WIN(j+2,3));stream(card[j]+3,(j&1)?37:5);
                }
            }
            PORT=last_card?0x920a:0x9200;
        }
        if(last_card){addr(WIN(1,0));stream(hud,40);}
        else row(1,hud);
        /* Dock and menu text covers 40 cells of plane A. Put their original
           tiles back once on launch or resume, even at a stationary camera. */
        if(!full_height)row(26,info);
        else if(restore_rock){
            addr(MAP(26,0));stream(art+scenes[scene]+64+1792+26*64,40);
        }
    }else{
        if(loading)PORT=0x9200;
        switch(scene){
        case SC_CHECK:bench_paint();break;
        case SC_THANKS:row(24,info);break;
        case SC_TITLE:
            addr(MAP(19,12));stream(card[0]+12,16);
            row(21,hud);row(23,card[1]);row(25,info);break;
        case SC_CALLS:
            addr(MAP(7,12));stream(hud+12,23);
            addr(MAP(10,12));stream(info+12,23);
            for(int i=0;i<2;i++){addr(MAP(14+2*i,4));stream(card[i]+4,32);}
            break;
        case SC_JUKE:
            addr(MAP(10,3));stream(hud+3,34);
            addr(MAP(22,3));stream(info+3,34);
            break;
        case SC_GUIDE:
            if(g.state==SCHOOL){
                if(loading){row(25,info);row(26,hud);}
                for(int j=0;j<7;j++){
                    addr(MAP(16+j,2));stream(card[j]+2,36);
                }
            }
            break;
        case SC_SCHOOL:
            addr(MAP(1,9));stream(hud+9,29);
            addr(MAP(3,9));stream(card[0]+9,29);
            addr(MAP(5,9));stream(card[1]+9,29);
            row(23,info);row(25,card[2]);break;
        case SC_INTRO:
            row(21,hud);row(23,info);row(25,card[0]);
            if(g.age==INTRO_HINT_SECONDS*g.hz){
                addr(MAP(2,2));stream(card[1],20);
            }
            break;
        case SC_LAUNCH:row(23,hud);row(25,info);break;
        case SC_HOME:row(19,hud);row(21,info);row(23,card[0]);row(25,card[1]);break;
        }
    }
}
/* Palette steps are precomputed from each scene, including the final
   exact palette. No live flight frames or dialogue time elapse here. */
static void shade(int scene,int level){
    COMMAND=0xc0000000;
    stream(art+DUSK_DATA+scene*512+level*64,64);
}
static u8 buffered;
static void fade_step(int scene,int level){
    wait_vblank();
    shade(scene,level);
    /* Remember a quick tap, even if released before the new image settles.
       Holding the button that caused the cut must not confirm twice. */
    u8 pad=read_pad();
    g.previous&=pad;
    if(!buffered)buffered=pad&~g.previous;
}
static int cinematic(int scene){
    return scene<=SC_ZONE7||scene==SC_SCHOOL||scene==SC_INTRO||scene==SC_HOME||scene==SC_LAUNCH||scene==SC_THANKS;
}
int main(void){
    init();game_init(&g);
    if((*(volatile u8*)0xa10001)&64)g.hz=50;
    audio_init(g.hz);
    for(;;){
        game_step(&g,buffered?buffered:read_pad());buffered=0;
        int scene=scene_for_game(),loading=scene!=old_scene;
        int stride=2;
        if(loading){
            if(old_scene!=NO_SCENE&&(cinematic(scene)||cinematic(old_scene))&&g.state!=SELECTOR)stride=1;
            silence();
            if(old_scene!=NO_SCENE){
                if(old_scene!=SC_CHECK)
                    for(int level=7-stride;level>0;level-=stride)fade_step(old_scene,level);
                wait_vblank();
            }
            if(scene==SC_CHECK)bench_load();else screen(scene);
        }
        prepare(scene,loading);
        if(!loading)wait_vblank();
        paint(scene,loading);
        if(loading){
            if(scene!=SC_CHECK)shade(scene,0);
            while((*(volatile u16*)0xc00008 >> 8)!=224){}
            PORT=0x8144;
            if(scene!=SC_CHECK){
                for(int level=stride;level<7;level+=stride)fade_step(scene,level);
                fade_step(scene,7);
            }
        }
        int key=g.state==PAUSE?g.page:g.state==ENDING&&g.tones?g.tones-1:g.stage;
        music_tick(music(),g.mute||(g.state==PAUSE&&g.book)?0:g.mix,g.sound,key);
        syllable(g.chirp);
        old_scene=scene;
    }
}
