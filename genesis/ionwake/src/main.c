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
static const char *const sectors[]={"SUNDOWN PORT","GLASS TIDE","CINDER VAULT","HALO ENGINE"};
static const char *const names[]={"KESTREL","MARINER","BASTION","SOLSTICE"};
static const char *const modes[]={"CRUISE","ARCADE","ACE","BOSS RUSH"};
static const char *const tracks[]={"FIRST LIGHT","BURNING RUNWAY","GLACIAL CURRENT","FAULT LINE",
    "THE LAST ORBIT","CROSSWINDS","SUNKEN LANTERN","IRON TOWER","BLACK SUN","FOLLOW ME HOME"};
static const u16 sentinel[]={BOSS_ZONE0,BOSS_ZONE1,BOSS_ZONE2,BOSS_ZONE3};
static Game g;
static u16 sat[80*4],hud[40],info[40],card[5][30];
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
    last_card=-1;
}
static void init(void){
    COMMAND=0x40000010;
    for(int i=0;i<40;i++)DATA=0;
    addr(0xfc00);for(int i=0;i<448;i++)DATA=0;
    addr(0);stream(art,SHARED*16);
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
    centered(1,"IONWAKE  /  CART CHECK");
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
    centered(17,"- CARTRIDGE  02 -");
    centered(19,"IONWAKE    /    REV 1.0");
    centered(21,"M45  ARCADE    ASTRA    2026");

    centered(25,"START  RETURN TO TITLE");
    for(int i=0;i<28;i++){addr(MAP(i,0));stream(check_rows[i],40);}
}
static void bench_prepare(void){

    if(check_at<check_end){
        const volatile u16 *page=cart_header+(check_at>>1);
        u16 acc=sum;
        for(int i=0;i<640 && check_at<check_end;i++){
            acc+=*page++;check_at+=2;
        }
        sum=acc;
        hex4(check_rows[5],24,sum);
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

}

static void instruments(void){
    blank(hud);blank(info);
    text(hud,2,"H",2);bars(hud,3,g.hp,max_hp(&g),BAR1);
    text(hud,11,"C",3);bars(hud,12,g.energy>>3,8,g.energy==MAX_ENERGY?BAR2:BAR1);
    if(g.demo)text(hud,22,"DEMO",3);
    else{text(hud,22,"X",2);num(hud,23,g.streak>=16?5:1+(g.streak>>2),1,3);}
    if(g.mode!=RUSH){
        hud[27]=FRONT|TILE(2,FIND);
        num(hud,28,g.rescued,1,3);
    }
    num(hud,32,g.score,6,2);
    if(g.signal==2){
        static const char *const calls[]={"PORT PATROL","CRYSTAL STORM","TWIN FORGES","HALO SPIRAL"};
        center(info,40,calls[g.stage],3);
    }
    else if(g.signal)center(info,40,"DISTRESS CALL   /   CATCH THE POD",3);
    else if(g.boss){
        text(info,2,names[g.stage],3);
        int hp=(g.hull*24+g.armor-1)/g.armor;
        bars(info,14,hp,24,BAR2);
    }else{
        num(info,2,g.stage+1,2,3);text(info,5,sectors[g.stage],2);
        bars(info,20,g.clock*18/g.distance,18,BAR1);
    }
}
static void portrait(u16 panel[][30],int happy){
    int tile=happy?MICA1:MICA0;
    for(int i=0;i<5;i++)for(int j=0;j<5;j++)
        panel[j][i]=FRONT|TILE(2,tile+5*i+j);
}
static void message(void){
    int id=0;
    if(g.state==PAUSE)id=1+g.mute;
    else if(g.state==DOWNED)id=3;
    else if(g.state==OVER)id=4;
    else if(g.state==CLEAR&&g.age>=80)id=5;
    else if(g.state==PLAY&&g.clock<138)id=6;
    else if(g.state==PLAY&&g.boss&&g.boss<=78)id=7;
    card_dirty=id!=last_card;
    priority=id?0:FRONT;
    if(!card_dirty)return;
    last_card=id;
    for(int j=0;j<5;j++)for(int i=0;i<30;i++)
        card[j][i]=!id?0:FRONT|TILE(2,j==0?EDGE:j==4?EDGE|0x1000:TYPE);
    if(!id)return;
    u16 *top=card[1],*low=card[3];
    if(id<=2){
        center(top,30,g.mute?"PAUSE   /   SOUND OFF":"PAUSE   /   SOUND ON",3);
        center(low,30,"START FLY   C SOUND   A EXIT",2);
    }else if(id==3){
        center(top,30,"SIGNAL LOST",3);
        if(g.credits){text(low,4,"START  CONTINUE     X",2);num(low,25,g.credits,1,3);}
        else center(low,30,"NO CREDITS LEFT",2);
    }else if(id==4){
        center(top,30,"GAME OVER",3);center(low,30,"START TO RETURN",2);
    }else if(id==5){
        static const char *const report[]={"THE HARBOR IS CLEAR","THE ICE FLEET IS MOVING",
          "ONE LIGHT TO GO","WELCOME HOME COURIER"};
        portrait(card,1);
        center(card[1]+5,25,"BEACON ONLINE",3);
        center(card[2]+5,25,report[g.stage],2);
        center(card[3]+5,25,g.mode==RUSH?"GUARDIAN DOWN":g.saved?"CREW SAFE  +5000":"POD MISSED",1);
    }else if(id==6){
        static const char *const call[]={"THE BEACONS WENT DARK","WATCH THE ICE BELOW",
          "THE CORE IS UNSTABLE","THAT IS THE LAST ONE"};
        static const char *const order[]={"LIGHT OUR WAY HOME","LOOK FOR SURVIVORS",
          "MIND THE TWIN BEAMS","BRING THEM ALL HOME"};
        portrait(card,0);
        num(card[1],7,g.stage+1,2,3);
        text(card[1],11,sectors[g.stage],3);
        center(card[2]+5,25,g.mode==RUSH?"BOSS RUSH":call[g.stage],2);
        center(card[3]+5,25,g.mode==RUSH?names[g.stage]:order[g.stage],1);
    }else{
        center(top,30,"GUARDIAN INBOUND",3);
        center(low,30,names[g.stage],2);
    }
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
static void ship(void){
    if(!g.hp)return;
    int x=g.x,y=g.y;
    if(g.invuln&&g.state==PLAY&&(g.frame&4)&&!g.pulse&&g.clock>=INTRO)return;
    sprite(x-16,y-8,4,2,TILE(2,g.bank==1?JET0:g.bank?JET2:JET1));
    sprite(x-30,y-4,2,1,TILE(2,(g.frame&2)?FIRE1:FIRE0));
    if(g.drones)sprite(x-18,y-15,2,1,TILE(2,DRONE));
    if(g.drones>1)sprite(x-18,y+7,2,1,TILE(2,DRONE));
    if(g.focus||g.invuln)sprite(x+4,y-16,2,4,0x800|TILE(2,ARC));
}
static void guardian(void){
    if(!g.boss||(g.state==CLEAR&&g.age>=80))return;
    int x=g.bx-38,y=g.by-48;
    int flap=wave(g.boss>>1)>>2;
    if(g.stage==2)flap>>=1;
    if(g.stage==3)flap=0;
    if(g.charge){
        for(int i=0;i<9;i++){
            int xx=g.bx-36-(i<<5);
            if(g.stage==2){
                sprite(xx,g.by-32,1,1,TILE(3,DASH));
                sprite(xx,g.by+24,1,1,TILE(3,DASH));
            }else sprite(xx,g.by-4,1,1,TILE(3,DASH));
        }
    }
    sprite(g.bx-8,g.by-8,2,2,TILE(g.flash?2:3,EYE0+4*((g.boss>>3)&3)));
    int t=sentinel[g.stage];
    for(int i=0;i<3;i++){
        int xx=x+i*32;
        int offset=flap;
        sprite(xx,y+32,4,4,TILE(g.flash>2?2:3,t+48+i*16));
        sprite(xx+offset,y,4,4,TILE(3,t+i*16));
        sprite(xx-offset,y+64,4,4,TILE(3,t+96+i*16));
    }
    if(g.stage==3){
        for(int i=0;i<4;i++){
            int a=(g.boss>>1)+16*i;
            sprite(g.bx+5+wave(a)*3/2,g.by-4+wave(a+16)*3/2,1,1,TILE(2,SPARK));
        }
    }
}
static void flight(void){
    ship();
    if(g.pod_x>-12){
        sprite(g.pod_x-12,g.pod_y-12,3,3,TILE(2,POD));
        sprite(g.pod_x-4,g.pod_y-24+(wave(g.frame)>>4),1,1,TILE(2,FIND));
    }
    for(int i=0;i<ORBS;i++)if(g.orb[i].active)
        sprite((g.orb[i].x>>4)-4,(g.orb[i].y>>4)-4,1,1,TILE(3,ORB));
    for(int i=0;i<ITEMS;i++)if(g.item[i].type)
        sprite(g.item[i].x-8,g.item[i].y-8,2,2,TILE(2,g.item[i].type==1?CELL0:CELL1));
    for(int i=0;i<EFFECTS;i++){
        Effect *f=g.fx+i;
        if(f->age)sprite(f->x-12,f->y-12,3,3,TILE(2,POP0+9*((18-f->age)/3)));
    }
    for(int i=0;i<FOES;i++){
        Enemy *e=g.enemy+i;
        if(!e->hp)continue;
        int x=e->x>>4,y=e->y>>4;
        int tile=e->type<4?FOE0+9*e->type:LOCAL00+18*(e->type-4)+9*((e->age>>3)&1);
        sprite(x-12,y-12,3,3,TILE(e->flash?2:3,tile));
        if(e->type<4&&e->type!=1&&(g.frame&2))sprite(x+10,y-4,1,1,TILE(3,SPARK));
    }
    guardian();
    for(int i=0;i<RAYS;i++){
        Shot *p=g.ray+i;
        if(!p->active)continue;
        int x=p->x>>4,y=p->y>>4;
        if(p->active==1)sprite(x-4,y-4,1,1,TILE(2,DART));
        else sprite(x-8,y-4,2,1,TILE(2,g.focus?RAY1:RAY0));
    }
    if(g.pulse){
        int radius=(30-g.pulse)*11;
        for(int i=0;i<16;i+=2){
            int a=i*4+g.pulse;
            int sy=g.y-4+((wave(a+16)*radius)>>5);
            if(sy>=24&&sy<=200)sprite(g.x-4+((wave(a)*radius)>>5),sy,1,1,TILE(2,SPARK));
        }
    }
}
static void parallax(void){
    int n=g.frame;
    /* Plane A carries the cockpit display, streaks and foreground.
       Plane B carries sky, horizon and a faster moving lower strip. */
    u32 sky=(-(n>>2))&65535;
    u32 close=(u32)((-n*2)&65535)<<16;
    u32 high=((u32)((-n)&65535)<<16)|sky;
    u32 near=close|((-(n>>1))&65535);
    for(int i=0;i<24;i++)scroll[i]=0;
    for(int i=24;i<80;i++)scroll[i]=high;
    for(int i=80;i<168;i++)scroll[i]=sky;
    for(int i=168;i<184;i++)scroll[i]=close|sky;
    for(int i=184;i<208;i++)scroll[i]=near;
    for(int i=208;i<224;i++)scroll[i]=0;
}
static void menu(int scene){
    priority=FRONT;
    if(scene==SC_END){
        int x=g.age<105?g.age*2-30:180;
        int y=64+(wave(g.frame>>2)>>3);
        sprite(x,y,4,2,TILE(2,JET0));
        sprite(x-14,y+4,2,1,TILE(2,(g.frame&2)?FIRE1:FIRE0));
        for(int j=0;j<g.rescued;j++){
            int xx=x-56-44*(j>>1),yy=y+(j&1?12:-12);
            sprite(xx,yy,4,2,TILE(2,JET0));
            sprite(xx-14,yy+4,2,1,TILE(2,(g.frame&2)?FIRE1:FIRE0));
        }
        for(int i=0;i<3;i++){
            int dy=((g.frame+(i*11))&31);
            sprite(155,87-dy,1,1,TILE(2,SPARK));
        }
    }
    if(scene==SC_GUIDE){
        sprite(56,134,2,2,TILE(2,CELL0));sprite(167,134,2,2,TILE(2,CELL1));
    }else if(scene==SC_JUKE){
        blank(hud);blank(info);
        num(hud,6,g.track+1,2,3);center(hud,40,tracks[g.track],2);
        center(info,40,g.mute?"MUTED":"STEREO",3);
        for(int i=0;i<16;i++){
            int h=g.mute?0:1+((wave((g.frame>>1)+i*7)+32)>>4);
            for(int j=0;j<h;j++)sprite(64+i*12,120-j*8,1,1,TILE(j>3?3:2,DASH));
        }
    }else{
        blank(hud);blank(info);
        if(scene==SC_TITLE){
            text(hud,12,"<",3);text(hud,27,">",3);center(hud,40,modes[g.mode],2);
            text(info,14,"BEST",2);num(info,20,g.best[g.mode],6,3);
        }else{
            if(g.mode==RUSH)center(hud,40,"BOSS RUSH COMPLETE",3);
            else if(g.rescued==4)center(hud,40,"ALL CREWS HOME   /   RESCUE ACE",3);
            else{
                text(hud,9,"CREWS SAVED",2);num(hud,22,g.rescued,1,3);
                text(hud,24,"OF 4",2);
            }
            text(info,6,"SCORE",2);num(info,12,g.score,6,3);
            text(info,21,"CHAIN",2);num(info,27,g.peak,2,3);
            text(info,31,g.demo?"DEMO":g.used?"":"1CC",3);
        }
        if(scene==SC_TITLE)for(int i=0;i<5;i++){
            int x=310-((g.frame*2+69*i)&511);
            int y=78+((i*19)&63);
            if(x<62||x>265)sprite(x,y,1,1,TILE(2,SPARK));
        }
        if(scene==SC_TITLE&&(g.frame&63)<14)sprite(210,77,1,1,TILE(2,SPARK));
    }
}
static void prepare(int scene,int loading){
    count=0;
    if(scene>=SC_ZONE0&&scene<=SC_ZONE3){
        parallax();instruments();message();flight();
    }else{
        if(loading)for(int y=0;y<224;y++)scroll[y]=0;
        if(scene==SC_CHECK)bench_prepare();else menu(scene);
    }
    if(!count)sprite(0,0,1,1,0);
    sat[count*4-3]&=0xff00;
}
static void paint(int scene,int loading){
    addr(TABLE);stream(sat,count*4);
    if(loading||(scene>=SC_ZONE0&&scene<=SC_ZONE3)){
        addr(0xfc00);send_scroll(scroll);
    }
    if(scene==SC_CHECK){bench_paint();return;}
    if(scene==SC_GUIDE)return;
    if(scene==SC_TITLE){
        addr(MAP(20,0));stream(hud,40);
        addr(MAP(26,0));stream(info,40);
    }else if(scene==SC_END){
        addr(MAP(22,0));stream(info,40);
        addr(MAP(24,0));stream(hud,40);
    }else if(scene==SC_JUKE){
        addr(MAP(10,0));stream(hud,40);
        addr(MAP(20,0));stream(info,40);
    }else{
        addr(MAP(1,0));stream(hud,40);
        addr(MAP(26,0));stream(info,40);
        if(card_dirty)for(int j=0;j<5;j++){
            addr(MAP(12+j,8));stream(card[j],30);
        }
    }
}
int main(void){
    init();game_init(&g);
    if((*(volatile u8*)0xa10001)&64)g.hz=50;
    audio_init(g.hz);
    for(;;){
        game_step(&g,read_pad());
        int scene=g.state==CHECK?SC_CHECK:g.state==JUKE?SC_JUKE:g.state==GUIDE?SC_GUIDE:g.state==TITLE?SC_TITLE:
                  g.state==ENDING?SC_END:SC_ZONE0+g.stage;
        int loading=scene!=old_scene;
        if(loading){
            silence();
            if(old_scene!=NO_SCENE)wait_vblank();
            if(scene==SC_CHECK)bench_load();else screen(scene);
        }
        prepare(scene,loading);
        if(!loading)wait_vblank();
        paint(scene,loading);
        if(loading){
            /* VBlank status stays asserted with the display disabled. */
            while((*(volatile u16*)0xc00008 >> 8)!=224){}
            PORT=0x8144;
        }
        int track=scene==SC_JUKE?g.track:scene==SC_END?9:
            scene==SC_TITLE||scene==SC_GUIDE||scene==SC_CHECK?0:g.stage+(g.boss?5:1);
        music_tick(track,g.mute||g.state==PAUSE,g.sound,g.streak);
        old_scene=scene;
    }
}
