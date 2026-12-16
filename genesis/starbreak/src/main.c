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
static const unsigned scenes[]=SCENES;
static const char *const sectors[]={"AZURE RING","ROSE CITY","JADE TWIN","NEON SPIRE","SOLAR CROWN"};
static Game g;
static u16 sat[56*4],hud[40],banner[6][32],bricks[COUNT][3];
static int count,old_scene,old_mode,old_mute,old_demo,old_boss,card_changed;
static u16 record[24],mode[10],sea[78];
static int serve_help,old_help;
static void waves(void){
    /* Alternate short and long waves, increasing displacement near shore. */
    static const s8 swell[32]={0,1,1,2,3,3,4,4,4,4,4,3,3,2,1,1,0,-1,-1,-2,-3,-3,-4,-4,-4,-4,-4,-3,-3,-2,-1,-1};
    int phase=g.frame>>1;
    for(int i=0;i<39;i++){
        int amplitude=i<12?2:i<24?1:0;
        int v=swell[(phase+i*5)&31]+(swell[((phase>>1)+i*11)&31]>>1);
        sea[2*i+1]=v>>amplitude;
    }
}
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
}
static void init(void){
    COMMAND=0x40000010;
    for(int i=0;i<40;i++)DATA=0;
    addr(0xfc00);for(int i=0;i<448;i++)DATA=0;
    addr(0);stream(art,SHARED*16);
    old_scene=NO_SCENE;old_mode=-1;
}
static void text(u16 *line,int pos,const char *s,int p){
    while(*s)line[pos++]=TILE(p,FONT+*s++-32);
}
/* On-cartridge checkout. The 68000 sums one page per frame, leaving the
   display, sound and controls live during a check of the declared image. */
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
    stream(art+scenes[1],32);
    /* Two palettes contain four ramps, zero supplied by the backdrop. */
    for(int i=0;i<16;i++)DATA=i<8?i*2:(i-8)*32;
    for(int i=0;i<16;i++)DATA=i<8?i*512:(i-8)*0x222;
    addr(0xe000);for(int i=0;i<1792;i++)DATA=0;
    for(int i=0;i<28;i++)for(int x=0;x<40;x++)check_rows[i][x]=0;
    centered(1,"STARBREAK  /  CART CHECK");
    centered(3,g.hz==50?"PAL   50 HZ":"NTSC   60 HZ");
    text(check_rows[5],4,"HEADER",1);hex4(check_rows[5],11,expected);
    text(check_rows[5],19,"READ",1);
    if(!check_end)text(check_rows[5],30,"FAIL",1);
    centered(7,"- RGB AND GREY -");
    for(int y=0;y<4;y++)for(int x=0;x<32;x++){
        int c=x>>2;
        check_rows[8+y][4+x]=c?TILE(2+(y>>1),RAMP-1+c+8*(y&1)):TILE(1,RAMP);
    }
    centered(13,"- PLAYER ONE -");
    centered(17,"- SOUND TEST -");
    centered(21,"LEFT/RIGHT  TRACK    C  MUTE");
    centered(22,"A  POWER UP     B  STAR");
    centered(25,"START  RETURN TO TITLE");
    for(int i=0;i<28;i++){addr(MAP(i,0));stream(check_rows[i],40);}
}
static void bench_prepare(void){
    static const char *const tracks[]={"STARBREAK","AZURE RING","ROSE CITY","JADE TWIN","NEON SPIRE","SOLAR CROWN","ALL CLEAR","SUN CROWN"};
    if(check_at<check_end){
        const volatile u16 *page=cart_header+(check_at>>1);
        u16 acc=sum;
        for(int i=0;i<768 && check_at<check_end;i++){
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
    for(int x=0;x<40;x++)check_rows[19][x]=0;
    text(check_rows[19],6,"<",1);
    check_rows[19][8]=TILE(1,FONT+17+g.track);
    text(check_rows[19],10,">",1);
    text(check_rows[19],13,tracks[g.track],1);
    text(check_rows[19],28,g.mute?"MUTED":"ON",1);
}
static void bench_paint(void){
    addr(MAP(5,0));stream(check_rows[5],40);
    addr(MAP(15,0));stream(check_rows[15],40);
    addr(MAP(19,0));stream(check_rows[19],40);
}

static void num(u16 *line,int pos,u32 value,int p){
    static const u32 places[]={100000,10000,1000,100,10,1};
    for(int i=0;i<6;i++){
        int digit=0;
        while(value>=places[i]){
            digit++;value-=places[i];
        }
        line[pos+i]=TILE(p,FONT+16+digit);
    }
}
static void center(int row,const char *s,int p){
    int n=0;while(s[n])n++;
    text(banner[row],(32-n)/2,s,p);
}
static void status(void){
    text(hud,1,g.boss?"VS":"S",1);
    if(!g.boss)hud[2]=TILE(1,FONT+17+g.stage);
    num(hud,4,g.score,1);
    hud[12]=TILE(2,CORE);hud[13]=TILE(2,CORE+1);hud[14]=TILE(2,CORE+2);
    hud[16]=TILE(2,FONT+16+g.stars/10);
    hud[17]=TILE(2,FONT+16+g.stars%10);
    text(hud,20,"X",3);hud[21]=TILE(3,FONT+16+(g.chain?g.chain:1));
    for(int i=0;i<6;i++)hud[33+i]=0;
    if(g.demo)text(hud,33,"DEMO",2);
    else if(g.rush){
        int p=g.seconds>20?1:2;
        hud[33]=TILE(p,FONT+16+g.seconds/60);
        hud[34]=TILE(p,FONT+':'-32);
        hud[35]=TILE(p,FONT+16+(g.seconds%60)/10);
        hud[36]=TILE(p,FONT+16+g.seconds%10);
    }else for(int i=0;i<g.lives;i++)hud[33+i]=TILE(1,HEART);
    text(hud,24,g.wide?"W":" ",1);
    text(hud,26,g.fire?"F":" ",2);
    text(hud,29,g.mute?"M":" ",3);
}
static void card(void){
    if(g.state==SERVE){
        if(old_mode!=SERVE)serve_help=1;
        if(g.previous&(LEFT|RIGHT|UP|DOWN))serve_help=0;
    }else serve_help=0;
    card_changed=old_mode!=g.state||old_mute!=g.mute||old_help!=serve_help;
    if(!card_changed)return;
    for(int i=0;i<6;i++)for(int x=0;x<32;x++)banner[i][x]=0;
    if(g.state==SERVE&&!serve_help)return;
    switch(g.state){
    case SERVE:
        center(1,g.boss?"THE SUN CROWN":sectors[g.stage],2);
        center(3,g.boss?"HIT THE CROWN FIVE TIMES":"UP/DOWN AIM   A/C LAUNCH",1);
        center(4,g.boss?"CENTER SHOTS SCORE DOUBLE":"HOLD B TO CATCH",3);
        break;
    case PAUSE:
        center(1,"- PAUSED -",2);
        center(2,"A+B  QUIT TO TITLE",1);
        center(3,g.mute?"C  SOUND OFF":"C  SOUND ON",1);
        center(4,"START  RESUME",1);
        break;
    case LOST: center(2,"BALL LOST",2);break;
    case CLEAR:
        center(1,g.boss?"SUN CROWN DEFEATED":"SECTOR CLEAR",2);
        center(3,g.boss?"ALL SYSTEMS CLEAR":g.stage==4?"THE SUN CROWN AWAKENS":"ALL STARS RECOVERED",1);
        center(4,g.boss?"FLIGHT COMPLETE":g.rush?"+20 SECONDS":g.lives>=6?"NEXT SECTOR  >":"+1 LIFE",3);break;
    case OVER:
        center(1,g.timeout?"TIME UP":"GAME OVER",2);
        text(banner[2],10,"BEST",1);num(banner[2],15,g.best[g.rush],1);
        center(4,"PRESS START",2);break;
    }
    if(g.state!=PLAY){
        for(int y=0;y<6;y++)for(int x=0;x<32;x++){
            u16 *p=&banner[y][x];
            if(x==0||x==31)*p=TILE(1,x?PANEL_RIGHT:PANEL_LEFT);
            else if(y==0||y==5)*p=TILE(1,y?PANEL_BOTTOM:PANEL_TOP);
            else *p=*p?*p+(SOLID-FONT):TILE(1,SOLID);
            *p|=FRONT;
        }
    }
}
static void brick(int n){
    static const u16 types[]={0,TILE(2,CYAN),TILE(2,ROSE),TILE(2,SUN),TILE(3,CYAN),TILE(3,ROSE),
        TILE(3,SUN),TILE(1,ARMOR),TILE(2,CORE)};
    u16 t=types[g.bricks[n]];
    for(int x=0;x<3;x++)bricks[n][x]=t?t+x:0;
}
static void sprite(int x,int y,int w,int h,int tile){
    if(count>=56||x>=320||y>=224||x+w*8<=0||y+h*8<=0)return;
    u16 *p=sat+4*count;
    count++;
    p[0]=y+128;
    p[1]=((w-1)<<10)|((h-1)<<8)|count;
    p[2]=tile|FRONT;
    p[3]=x+128;
}
static void ship(void){
    int wide=g.wide>0,mag=g.previous&B;
    int base=mag?(wide?MAG72:MAG48):(wide?BAT72:BAT48);
    int w=wide?36:24,x=g.bat/FP-w;
    for(int i=0;i<w*2;i+=32){
        int n=w*2-i;
        sprite(x+i,BAT_Y,n>32?4:n/8,2,TILE(1,base+i/4));
    }
    if(mag){
        for(int j=-1;j<=1;j+=2)
            sprite(g.bat/FP+j*(w-5)-4,BAT_Y-6-(g.frame&7),1,1,TILE(3,DOT));
    }
}
static void orbs(void){
    for(int i=0;i<3;i++){
        const Ball *b=&g.balls[i];
        if(!b->active)continue;
        int x=b->x/FP-4,y=b->y/FP-4;
        sprite(x,y,1,1,TILE(g.fire?2:1,BALL));
        if(b->held){
            s16 dx,dy;aim_velocity(g.aim,g.stage,&dx,&dy);
            for(int j=1;j<=(serve_help?2:5);j++){
                int ox=x+dx*j/16;
                int oy=y+dy*j/16;
                if(ox<16)ox=32-ox;
                if(ox>296)ox=592-ox;
                sprite(ox,oy,1,1,TILE(1,DOT));
            }
        }else{
            int p=g.fire?2:3;
            sprite(x-b->vx/32,y-b->vy/32,1,1,TILE(p,TAIL));
            sprite(x-b->vx/16,y-b->vy/16,1,1,TILE(p,DOT));
        }
    }
    for(int i=0;i<3;i++){
        Drop *d=&g.drops[i];
        if(d->type)sprite(d->x-8,d->y/FP-8,2,2,TILE(2,EXPAND+4*(d->type-1)));
    }
}
static void crown(void){
    int x=g.crown_x/FP,y=crown_y(&g);
    int rise=(g.frame>>1)&15;
    if(rise>=8)rise=15-rise;
    int p=(g.flash&4)?1:2;
    int eye=(g.bat/FP-x)/32;
    if(eye>2)eye=2;
    if(eye< -2)eye=-2;
    sprite(x-4+eye,y+1,1,1,TILE(2,PUPIL));
    sprite(x-16,y-24,4,3,TILE(p,CROWN_TOP));
    sprite(x-16,y,4,3,TILE(p,CROWN_BASE));
    sprite(x-48,y-20+rise,4,4,TILE(p,WING));
    sprite(x+16,y-20+rise,4,4,TILE(p,WING)|0x800);
    for(int i=0;i<g.stars;i++)
        sprite(x-4+10*i-5*(g.stars-1),y-35,1,1,TILE(2,TWINKLE));
    if(g.flash>6){
        sprite(x-55,y+rise,1,1,TILE(2,TWINKLE));
        sprite(x+47,y+rise,1,1,TILE(2,TWINKLE));
    }
}
static void effects(void){
    for(int i=0;i<5;i++)if(g.bursts[i].age){
        Burst *b=&g.bursts[i];int r=13-b->age;
        int t=TILE(b->kind==GOLD?2:1,r<6?TWINKLE:DOT);
        sprite(b->x-r-4,b->y-r-4,1,1,t);
        sprite(b->x+r-4,b->y+r-4,1,1,t);
        sprite(b->x+r-4,b->y-r-2,1,1,t);
        sprite(b->x-r-4,b->y+r-6,1,1,t);
    }
    if(g.state==CLEAR||g.state==WIN){
        for(int i=0;i<18;i++){
            int x=((g.age+i*37)&255)+28;
            int y=(g.age*2+29*i)&255;
            sprite(x,y,1,1,TILE(i&1?2:3,i%3?TWINKLE:DOT));
        }
    }
}
static void title(int scene){
    for(int i=0;i<24;i++)record[i]=0;
    text(record,6,scene?"SCORE":"BEST",1);
    num(record,12,scene?g.score:g.best[g.rush],2);
    text(mode,0,g.rush?"   RUSH   ":"  ARCADE  ",2);
    if(g.mute)text(record,21,"M",3);
    if(!scene){
        int wave=(g.frame>>2)&15;
        if(wave>7)wave=15-wave;
        sprite(103+wave,120,1,1,TILE(2,FONT+'<'-32));
        sprite(209-wave,120,1,1,TILE(2,FONT+'>'-32));
    }
    static const u8 locations[][2]={{19,23},{71,42},{222,33},{120,13},{204,98},{35,103}};
    int i=(g.frame>>5)%6,x=locations[i][0],y=locations[i][1];
    int t=g.frame&31;
    sprite(x,y,1,1,TILE(1,t<8?DOT:t<16?TAIL:t<24?TWINKLE:DOT));
    int meteor=(g.frame+128)&255;
    if(meteor<72)sprite(320-5*meteor,meteor*2-12,4,2,TILE(1,METEOR));
    effects();
}
static void prepare(int scene,int loading){
    waves();
    count=0;
    if(scene==8)bench_prepare();
    else if(scene==7)sprite(0,0,1,1,0);
    else if(scene==0||scene==6)title(scene);
    else {
        status();card();
        if(loading)for(int i=0;i<COUNT;i++)brick(i);
        else for(int i=0;i<g.dirty_count;i++)brick(g.dirty[i]);
        if(g.state==SERVE||g.state==PLAY){
            ship();orbs();
        }
        if(g.state==PLAY||g.state==CLEAR)effects();
        if(g.boss&&g.stars)crown();
    }
    if(!count)sprite(0,0,1,1,0);
    sat[count*4-3]&=0xff00;
}
static void paint(int scene,int loading){
    addr(TABLE);stream(sat,count*4);
    addr(0xfc00+185*4);stream(sea,78);
    if(scene==8){bench_paint();return;}
    if(scene==7)return;
    if(scene==0||scene==6){
        addr(MAP(25,8));stream(record,24);
        if(!scene){addr(MAP(15,15));stream(mode,10);}
    }else{
        addr(MAP(1,0));stream(hud,40);
        if(loading||!(g.frame&15)){
            addr(32*CORE);stream(art+16*((g.frame&16)?GLOW:CORE),48);
        }
        if(loading){
            for(int y=0;y<ROWS;y++){
                addr(MAP(4+y,2));stream(bricks[COLS*y],36);
            }
        }else for(int i=0;i<g.dirty_count;i++){
            int n=g.dirty[i];
            addr(MAP(4+n/COLS,2+3*(n%COLS)));
            stream(bricks[n],3);
        }
        if(card_changed){
            for(int i=0;i<6;i++){
                addr(MAP(15+i,4));stream(banner[i],32);
            }
        }
    }
}
int main(void){
    init();game_init(&g);
    if((*(volatile u8*)0xa10001)&64)g.hz=50;
    audio_init(g.hz);
    for(;;){
        game_step(&g,read_pad());
        int scene=g.state==BENCH?8:g.state==GUIDE?7:g.state==TITLE?0:g.state==WIN?6:g.stage+1;
        int loading=scene!=old_scene||old_demo!=g.demo||old_boss!=g.boss;
        if(loading){
            silence();
            if(old_scene!=NO_SCENE)wait_vblank();
            if(scene==8)bench_load();else screen(scene);
            old_mode=-1;
        }
        prepare(scene,loading);
        if(!loading)wait_vblank();
        paint(scene,loading);
        /* With display disabled the VBlank status bit stays asserted.
           Turn the display on at scanline 224 using the counter instead. */
        if(loading){
            while((*(volatile u16*)0xc00008 >> 8)!=224){}
            PORT=0x8144;
        }
        music_tick(scene==8?g.track:scene==7?0:(scene==5&&g.boss)?7:scene,g.mute||g.state==PAUSE,g.sound,g.chain);
        old_mode=g.state;old_mute=g.mute;old_scene=scene;old_demo=g.demo;old_boss=g.boss;old_help=serve_help;
    }
}
