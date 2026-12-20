/* Exercise the real sprite builder, including the VDP's per-line limits.
   Stub hardware only. All simulation and frame construction are production. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define main game_main
#include "../src/main.c"
#undef main
const u16 art[64]={0};
const volatile u16 cart_header[256]={0};
void stream(const u16 *data,unsigned n){(void)data;(void)n;}
void send_scroll(const u32 *d){(void)d;}
void wait_vblank(void){}
unsigned read_pad(void){return 0;}
void audio_init(int hz){(void)hz;}
void silence(void){}
void syllable(int tag){(void)tag;}
void music_tick(int t,int m,int e,int v){(void)t;(void)m;(void)e;(void)v;}
static int frames,hi,px,maxcount;
static void render(void){
    int scene=scene_for_game();
    prepare(scene,scene!=old_scene);
    old_scene=scene;
    assert(count&&count<=80&&music()>=0&&music()<TRACKS);
    if(maxcount<count)maxcount=count;
    int num[224]={0},size[224]={0};
    for(int s=0;s<count;s++){
        u16 *q=sat+4*s;
        int y=q[0]-128;
        int h=((q[1]>>8&3)+1)*8,w=((q[1]>>10&3)+1)*8;
        static const int limit[]={ZONE0_SPRITE_END,ZONE1_SPRITE_END,ZONE2_SPRITE_END,
            ZONE3_SPRITE_END,ZONE4_SPRITE_END,ZONE5_SPRITE_END,ZONE6_SPRITE_END,ZONE7_SPRITE_END};
        int last=scene<8?limit[scene]:scene==SC_HOME?HOME_SPRITE_END:scene==SC_CALLS?CALLS_SPRITE_END:scene==SC_JUKE?JUKE_SPRITE_END:SHARED;
        assert((q[2]&2047)+(h*w/64)<=last);
        assert((q[1]&127)==(s==count-1?0:s+1));
        for(int j=y;j<y+h&&j<224;j++)if(j>=0){
            num[j]++;size[j]+=w;
            if(hi<num[j])hi=num[j];
            if(px<size[j])px=size[j];
            if(num[j]>20||size[j]>320){
                fprintf(stderr,"line %d overload in scene %d, state %d t=%d x=%d y=%d (%d, %d)\n",j,scene,g.state,g.clock,g.x>>8,g.y>>8,num[j],size[j]);
                abort();
            }
        }
    }
    if(scene<=SC_ZONE7){
        assert(!scroll[8]);
        assert(full_height==(g.state==FLIGHT&&!g.demo));
        for(int y=16;y<224;y++){
            if(y>=208&&y<216&&!full_height){assert(!scroll[y]);continue;}
            assert((s16)(scroll[y]>>16)==-g.cam);
            int b=-(s16)scroll[y];assert(b>=0&&b<=64&&abs(b-g.cam/3)<=4);
        }
    }
    frames++;
}
/* Freeze the camera at each edge and in mid-flight. The note must
   disturb the sky, freeze on pause, then clean up on crash or expiry. */
static void check_echo(void){
    game_init(&g);old_scene=255;
    for(int stage=0;stage<8;stage++)for(int cam=0;cam<=192;cam+=96){
        g.stage=stage;g.state=BRIEF;game_step(&g,0);
        g.x=(cam+160)*256;g.y=100*256;g.cam=cam;g.dock=3;
        g.state=FLIGHT;g.lights=1<<stage;
        u32 base[224],pulse[224];
        render();memcpy(base,scroll,sizeof base);
        g.ring=68;render();
        assert(scroll_dirty&&memcmp(base,scroll,sizeof base));
        memcpy(pulse,scroll,sizeof pulse);
        game_step(&g,START);game_step(&g,0);render();
        /* The menu pins just its own text row to the screen. */
        u32 paused[224];memcpy(paused,pulse,sizeof pulse);
        memset(paused+208,0,8*sizeof *paused);
        assert(g.state==PAUSE&&g.ring==68&&!memcmp(paused,scroll,sizeof paused));
        game_step(&g,START);render();
        assert(g.state==FLIGHT&&!memcmp(pulse,scroll,sizeof pulse));
        g.ring=0;g.state=CRASH;render();
        memcpy(paused,base,sizeof base);memset(paused+208,0,8*sizeof *paused);
        assert(scroll_dirty&&!memcmp(paused,scroll,sizeof paused));
        g.state=FLIGHT;
        for(int n=78;n>=0;n--){g.ring=n;render();}
        assert(!memcmp(base,scroll,sizeof base));
    }
}
static int sprite_tile(int tile){
    for(int i=0;i<count;i++)if((sat[4*i+2]&2047)==tile)return 1;
    return 0;
}
static void check_flight_events(void){
    for(int hz=50;hz<=60;hz+=10){
        game_init(&g);g.hz=hz;old_scene=NO_SCENE;
        g.state=BRIEF;game_step(&g,START);render();
        game_step(&g,A);render();
        assert(restore_rock&&scroll_dirty);
        g.x=188*256;g.cam=28;g.y=108*256;g.vy=0;g.burn=0;
        render();assert(!restore_rock&&!sprite_tile(TYPE+'V'-32));
        game_step(&g,START);render();assert(!full_height);
        game_step(&g,B);render();assert(restore_rock&&scroll_dirty);
        assert((s16)(scroll[211]>>16)==-28);
        g.ring=78;g.lights=1;render();
        assert(sprite_tile(TYPE+'S'-32)&&sprite_tile(TYPE+'1'-32));
        g.fuel=max_fuel(&g)/5;
        game_step(&g,B);render();
        assert(g.warning&&sprite_tile(TYPE+'F'-32)&&!sprite_tile(TYPE+'S'-32));
        for(int t=0;t<2*hz;t++)game_step(&g,B);
        render();assert(g.warning&&!sprite_tile(TYPE+'F'-32));
        g.alarm=900;g.y=(region(0)->roof[188]+17)*256;g.vy=-200;
        render();assert(sprite_tile(TYPE+'R'-32)&&(hud[30]&2047)==TYPE+'E'-32);
        g.x=region(0)->pads[1].x*256;g.y=105*256;g.vy=410;
        render();assert(sprite_tile(TYPE+'B'-32));
        g.assist=2;g.vy=103;render();assert(sprite_tile(TYPE+'/'-32));
    }
    puts("Full-height scrolling, pause restoration, song, fuel, roof, approach and EVAC cues passed");
}
static void check_hints(void){
    game_init(&g);old_scene=NO_SCENE;
    g.state=BRIEF;game_step(&g,START);
    const Pad *p=region(0)->pads+1;
    g.state=FLIGHT;g.dock=3;g.x=p->x*256;g.y=(p->y-40)*256;g.cam=60;g.fuel=max_fuel(&g);
    render();assert(sprite_tile(LANDKEY));
    g.demo=ATTRACT;g.demo_pad=B|RIGHT;render();
    assert(!sprite_tile(LANDKEY)&&sprite_tile(TYPE+'B'-32)&&sprite_tile(TYPE+'>'-32));
    g.demo=PLAYING;
    game_step(&g,C);render();assert(!sprite_tile(LANDKEY));
    g.y=(p->y-14)*256;g.vy=60;render();assert(sprite_tile(SOFT));
    g.vy=150;render();assert(!sprite_tile(SOFT));
    u16 earned[40];
    blank(earned);center(earned,40,"RADIO   /   HOLD UP AND TAP ABACAB",2);
    g.state=CREDITS;
    for(int demo=0;demo<3;demo++)for(int notes=254;notes<=255;notes++)
        for(int time=179;time<=180;time++){
            g.age=time;g.lights=notes;g.demo=demo;render();
            int shown=!memcmp(info,earned,sizeof earned);
            assert(shown==(!demo&&notes==255&&time==180));
        }
}
/* Check real-time caption changes, including the two kinds of demo.
   The prompt is uploaded once, then remains in the plane until the cut. */
static void check_opening(void){
    for(int hz=50;hz<=60;hz+=10)for(int demo=PLAYING;demo<=ATTRACT;demo++){
        game_init(&g);old_scene=NO_SCENE;
        g.hz=hz;g.state=INTRO;g.demo=demo;
        u16 hint[40]={0};
        blank(hint);text(hint,1,demo?"ANY BUTTON TO EXIT":"A OR START TO SKIP",3);
        memset(card[1],0,sizeof card[1]);
        const char *first[]={"02.14","MICA","LARK"};
        for(int t=0;t<21*hz;t++){
            render();
            assert(g.state==INTRO&&g.age==t);
            const char *heading=first[t/(7*hz)];
            for(int i=0;heading[i];i++)assert((hud[9+i]&2047)==TYPE+heading[i]-32);
            assert((memcmp(hint,card[1],sizeof hint)==0)==(t>=4*hz));
            game_step(&g,0);
        }
        assert(g.state==(demo?BRIEF:SCHOOL));
        if(!demo){
            static const u8 inputs[]={A,B,RIGHT,0,B|RIGHT,B,C};
            for(int n=0;n<CLEARED;n++){
                assert(g.lesson==n);
                game_step(&g,START);render();assert(scene_for_game()==SC_GUIDE);
                game_step(&g,0);game_step(&g,START);render();
                assert(g.lesson==n&&scene_for_game()==SC_SCHOOL);
                for(int i=0;i<5*hz&&g.lesson==n;i++){
                    render();
                    assert(scene_for_game()==SC_SCHOOL);
                    if(n==TRY_CRUISE){
                        const char *cue="B + RIGHT   CRUISE";
                        for(int j=0;cue[j];j++)assert((info[11+j]&2047)==TYPE+cue[j]-32);
                    }
                    game_step(&g,inputs[n]);
                }
            }
            render();assert(g.lesson==CLEARED);
        }
    }
    puts("Seven seconds per caption, four-second prompt delay and demo exit hints passed");
}
int main(void){
    game_init(&g);old_scene=255;
    for(int i=0;i<TITLE+5;i++){
        if(i==CHECK)continue;
        g.state=i;
        for(int j=0;j<1024;j++){g.frame=j;g.track=j%TRACKS;render();}
    }
    for(int mode=0;mode<MODES;mode++){
        game_init(&g);g.mode=mode;game_step(&g,B);
        for(int i=0;i<30000&&g.demo;i++){
            game_step(&g,0);render();
            if(g.state==FLIGHT){
                Game saved=g;
                g.demo=0;render();
                g.state=CRASH;g.age=i%43;render();
                g=saved;
            }
        }
        assert(g.state==TITLE&&g.crew==16);
    }
    for(int i=0;i<8;i++){
        game_init(&g);g.stage=i;g.state=BRIEF;game_step(&g,0);g.x=region(i)->pads[0].x*256;g.y=(region(i)->pads[0].y-10)*256;
        g.state=DOCK;g.demo=0;
        for(int j=0;j<1200;j++){
            game_step(&g,0);
            Game saved=g;
            g.state=CRASH;g.age=j%43;g.x=((j*91)%485+12)*256;g.y=((j*17)%142+40)*256;g.cam=(g.x>>8)-160;if(g.cam<0)g.cam=0;if(g.cam>192)g.cam=192;
            render();g=saved;
        }
    }
    game_init(&g);g.state=CALLS;
    for(int i=0;i<16;i++){
        for(int f=0;f<320;f++){
            game_step(&g,0);
            render();
            assert(sprite_tile(CONTACT0+16*i));
        }
        assert(!speaking(&g));
        game_step(&g,RIGHT);
    }
    assert(!g.call);
    check_echo();check_flight_events();check_hints();check_opening();
    game_init(&g);g.state=PAUSE;
    for(int j=0;j<4;j++){
        render();
        assert(g.cursor==j&&card_dirty);
        for(int k=0;k<4;k++)assert(((card[1+2*k][10]&2047)==TYPE+'>'-32)==(k==j));
        game_step(&g,DOWN);game_step(&g,0);
    }
    printf("%d frames, sprite peaks %d/frame, %d/line, %d px/line\n",frames,maxcount,hi,px);
}
