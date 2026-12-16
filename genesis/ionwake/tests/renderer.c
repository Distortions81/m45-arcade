/* Exercise the same SAT builder as the cartridge, with VDP I/O omitted. */
#include <assert.h>
#include <stdio.h>
#define main cartridge
#include "../src/main.c"
#undef main
const volatile u16 cart_header[256]={0};
const u16 art[1]={0};
void wait_vblank(void){}
unsigned read_pad(void){return 0;}
void stream(const u16 *ptr,unsigned n){(void)ptr;(void)n;}
void send_scroll(const u32 *ptr){(void)ptr;}
void music_tick(int a,int b,int c,int d){(void)a;(void)b;(void)c;(void)d;}
void audio_init(int hz){(void)hz;}
void silence(void){}
static int high,wide,depth,overflow;
static void check_sat(void){
    int width[224]={0},hits[224]={0},over=0;
    assert(count>0&&count<=80);
    if(count>high)high=count;
    for(int j=0;j<count;j++){
        u16 *s=sat+j*4;
        int h=8*((s[1]>>8&3)+1),w=8*((s[1]>>10&3)+1);
        int y=s[0]-128;
        assert((s[1]&127)==(j+1==count?0:j+1));
        assert((s[2]&2047)+(w*h)/64<=1536);
        for(int row=y;row<y+h;row++){
            if(row<0||row>=224)continue;
            hits[row]++;width[row]+=w;
            if(width[row]>wide)wide=width[row];
            if(hits[row]>depth)depth=hits[row];
            if(width[row]>320||hits[row]>20)over=1;
        }
    }
    if(over)printf("stage %d boss %d pulse %d clock %d frame %d\n",g.stage,g.boss,g.pulse,g.clock,g.frame);
    overflow+=over;
}
int main(void){
    for(int m=0;m<MODES;m++){
        game_init(&g);g.mode=m;
        prepare(SC_TITLE,1);check_sat();
        for(int i=0;i<TRACKS;i++){g.track=i;prepare(SC_JUKE,1);check_sat();}
        prepare(SC_GUIDE,1);check_sat();
        game_step(&g,B);
        for(int t=0;t<30000&&g.state!=ENDING;t++){
            game_step(&g,0);
            prepare(SC_ZONE0+g.stage,0);check_sat();
        }
        assert(g.state==ENDING);prepare(SC_END,1);check_sat();
    }
    assert(!overflow);
    unsigned rng=444;
    for(int r=0;r<40;r++){
        game_init(&g);g.mode=r%4;game_step(&g,START);
        int pad=0;
        for(int i=0;i<12000;i++){
            if(!(i%12)){rng=rng*1664525u+1013904223u;pad=(rng>>18&95)|A;}
            if(g.state==DOWNED)pad=g.age==44?START:0;
            if(g.state==OVER||g.state==ENDING)break;
            game_step(&g,pad);
            prepare(SC_ZONE0+g.stage,0);check_sat();
        }
    }
    assert(!overflow);
    printf("Peak %d sprites / frame, %d / line, %d pixels / line, %d frames over budget\n",high,depth,wide,overflow);
    return 0;
}
