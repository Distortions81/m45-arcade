#include "game.h"
/* The PSG carries short game cues and snare/hat sounds. The note table
   starts at A2. The FM sequencer below uses A1 as its origin. */
#define PSG (*(volatile u8*)0xc00011)
static const u16 divider[]={1017,960,906,855,807,762,719,679,641,605,571,539,508,480,453,428,404,381,360,339,320,302,285,269,254,240,226,214,202,190,180,170,160,151,143,135,127,120,113,107,101,95,90,85,80,76,71,67,64,60,57,53,50,48,45,42,40,38,36,34};
static u8 current,step,tick,fx,age,key,pal;
static void all_off(void);
static void voice(int n,int note,int volume){
    unsigned v=divider[note];
    PSG=0x80|(n<<5)|(v&15);
    PSG=(v>>4)&63;
    PSG=0x90|(n<<5)|volume;
}
void silence(void){
    PSG=0x9f;PSG=0xbf;PSG=0xdf;PSG=0xff;
    if(current)all_off();
    current=0;fx=0;
}
static void cue(void){
    int note=0,vol=4;
    switch(fx){
    case SHOT:note=36-age*6;vol=11+age;break;
    case PING:note=20+age*5;vol=10+age;break;
    case SCRAP:note=17-age*2;vol=10;break;
    case TAKE:note=24+((age>>2)&3)*5;vol=6;break;
    case ALERT:note=20+((age>>3)&1)*7;vol=8;break;
    case PULSE:note=16+(age*2)%36;vol=6+(age>>3);break;
    case HURT:note=27-age;vol=6+(age>>2);break;
    case BREAK:note=25-(age>>1);vol=6+(age>>3);break;
    case VICTORY:case LIFT:{
        static const u8 tune[]={12,19,24,26,31,36,38,43};
        note=tune[age>>2]+(key&1);
        vol=6;
        break;
    }
    }
    if(fx==SCRAP||fx==HURT||fx==BREAK){
        if(!age)PSG=0xe6;
        PSG=0xf0|(fx==SCRAP?8+age:5+(age>>2));
    }
    voice(2,note,vol);
    static const u8 length[]={0,3,4,7,16,32,28,26,40,32,32};
    if(++age>=length[fx]){
        if(fx==SCRAP||fx==HURT||fx==BREAK)PSG=0xff;
        fx=0;
    }
}
/* Algorithm 4 gives two independent modulator/carrier pairs. The patches
   here are in musical order (M1,C1,M2,C2), not the chip's slot order. */
typedef struct {u8 mul,level,attack,decay,fade,sustain;} Slot;
typedef struct {u8 feedback,pan; Slot op[4];} Patch;
static const Patch instruments[6]={
    /* Muted bass */
    {4,0xc0,{{1,24,31,16,5,0x39},{1,7,31,10,6,0x3c},
             {2,28,31,19,5,0x59},{1,16,31,13,6,0x4c}}},
    /* Bell */
    {1,0xc0,{{3,28,31,18,9,0x59},{1,21,30,13,7,0x5b},
             {7,35,31,17,7,0x59},{2,32,30,16,8,0x6b}}},
    /* Lead */
    {3,0xc0,{{2,22,28,15,4,0x3b},{1,12,27,10,3,0x2a},
             {1,26,25,14,5,0x4b},{0x31,20,27,9,4,0x2a}}},
    /* Left and right detuned chords */
    {1,0x80,{{1,33,18,9,3,0x29},{1,23,17,8,2,0x18},
             {2,37,16,10,2,0x39},{0x22,28,17,8,2,0x18}}},
    {1,0x40,{{2,35,16,9,3,0x29},{0x51,22,17,8,2,0x18},
             {1,32,18,9,2,0x39},{2,28,17,8,2,0x18}}},
    /* Kick */
    {5,0xc0,{{1,16,31,26,14,0x8f},{1,6,31,17,14,0x8f},
             {4,17,31,30,18,0x9f},{2,19,31,24,14,0x9f}}}
};
static volatile u8 *const fm=(volatile u8 *)0xa04000;
static void write_fm(int bank,int reg,int value){
    while(fm[0]&128){}
    fm[bank]=reg;
    fm[bank+1]=value;
}
static void key_on(int channel,int on){
    int id=channel<3?channel:channel+1;
    write_fm(0,0x28,id|(on?0xf0:0));
}
static void all_off(void){
    for(int i=0;i<6;i++)key_on(i,0);
}
void audio_init(int hz){
    pal=hz==50;
    write_fm(0,0x22,0);
    write_fm(0,0x27,0);
    write_fm(0,0x2b,0);
    all_off();
    for(int i=0;i<6;i++){
        int bank=i<3?0:2,local=i<3?i:i-3;
        const Patch *patch=&instruments[i];
        write_fm(bank,0xb0+local,4|(patch->feedback<<3));
        write_fm(bank,0xb4+local,patch->pan);
        static const u8 order[]={0,8,4,12};
        for(int j=0;j<4;j++){
            int r=local+order[j];
            const Slot *op=&patch->op[j];
            write_fm(bank,0x30+r,op->mul);
            write_fm(bank,0x40+r,op->level);
            write_fm(bank,0x50+r,op->attack);
            write_fm(bank,0x60+r,op->decay);
            write_fm(bank,0x70+r,op->fade);
            write_fm(bank,0x80+r,op->sustain);
            write_fm(bank,0x90+r,0);
        }
    }
}
static void pitch(int ch,int note){
    static const u16 scale[]={541,574,608,644,682,723,766,811,860,911,965,1022};
    int block=2;
    while(note>=12){note-=12;block++;}
    int f=scale[note];
    if(pal)f+=f/110;
    int bank=ch<3?0:2,local=ch<3?ch:ch-3;
    write_fm(bank,0xa4+local,(block<<3)|(f>>8));
    write_fm(bank,0xa0+local,f);
}
static void play(int ch,int note){
    key_on(ch,0);pitch(ch,note);key_on(ch,1);
}
/* Sixteen bars. The second eight answer the first in a higher register.
   Each row contains root notes (minor encoded as -root-1), two alternating
   two-bar lead phrases, a bass rhythm, drum pattern and sixteenth length. */
typedef struct {
    s8 chord[8],lead[32];
    u16 bass,kick,pluck;
    u8 rate;
} Song;
#define T -1
#define R -2
static const Song songs[TRACKS]={
    {{-1,8,3,10,-1,8,5,7},
     {0,T,2,3,T,2,4,T, 3,T,2,T,1,2,1,R, 3,2,T,1,2,T,3,5, T,T,4,3,2,T,1,T},0x4949,0x0501,0xAAAA,7},
    {{-6,1,8,3,-6,10,1,3},
     {3,T,2,3,5,T,4,3, 2,T,R,1,2,1,0,1, 3,T,T,2,4,3,2,T, 1,2,3,T,2,T,R,2},0x595D,0x4541,0xDADA,6},
    {{-8,3,10,5,-8,3,-1,2},
     {5,T,T,4,3,T,2,T, R,0,1,T,2,T,4,T, 3,T,1,T,2,4,T,3, 2,T,T,R,0,2,1,0},0x2129,0x0901,0xB6B6,8},
    {{-4,-4,11,6,-4,8,11,10},
     {0,0,R,2,1,0,2,R, 3,T,2,1,2,T,R,1, 2,2,R,4,2,1,2,R, 0,1,2,3,T,4,3,2},0x6D6D,0x4941,0x4444,6},
    {{-1,5,8,10,-1,5,-6,7},
     {2,3,4,T,5,T,T,4, 3,T,1,2,T,T,0,R, 4,T,3,2,4,5,T,T, 2,3,1,2,0,T,R,2},0x4555,0x1111,0xEEEE,6},
    {{-6,-6,1,0,-6,8,10,0},
     {0,R,0,3,2,T,1,R, 2,2,3,1,0,T,R,3, 4,3,2,3,1,T,0,R, 2,T,0,1,2,4,3,2},0x555D,0x4545,0xAAAA,5},
    {{-8,0,-8,3,-8,5,0,2},
     {2,T,0,2,3,R,4,3, 1,2,T,1,0,R,3,T, 5,T,3,5,4,R,3,2, 1,3,2,1,2,T,0,T},0x2B2B,0x2521,0xDB6D,6},
    {{-4,4,-4,10,-4,4,11,10},
     {0,0,1,R,0,0,2,R, 2,1,3,2,1,0,1,2, 3,R,3,3,2,R,2,2, 4,3,T,2,1,0,R,2},0xDDDD,0x1555,0x8888,5},
    {{-1,8,-1,7,-6,3,8,7},
     {5,T,4,3,2,3,T,1, 0,1,0,2,1,3,2,R, 0,2,3,T,4,T,5,T, 3,2,1,T,2,3,4,2},0x7575,0x5545,0xFFFF,5},
    {{3,10,-1,8,3,5,8,3},
     {0,T,2,T,3,T,T,4, 5,T,T,3,4,T,3,T, 2,3,4,T,3,T,1,T, 0,T,2,T,3,T,T,T},0x1121,0x0101,0xA2A2,9}
};
static u8 drum;
static void beat(int track){
    const Song *s=songs+track;
    int chord=s->chord[(step>>4)&7];
    int root=chord<0?-1-chord:chord;
    int third=chord<0?3:4;
    int off[]={0,third,7,12,12+third,19};
    int pulse=step&15,mask=1<<pulse;
    if(s->bass&mask)play(0,root+((pulse&3)?(pulse==6?7:12):0));
    if(!pulse||(step&128&&pulse==10)){
        play(3,root+12+third);play(4,root+19+((step&128)&&pulse?5:0));
    }
    static const u8 arp[16]={0,1,2,3,1,2,3,4,2,1,0,2,3,4,3,2};
    if(s->pluck&mask)play(1,24+root+off[arp[(step+(step>>4))&15]]);
    if(!(step&1)){
        int degree=s->lead[(step>>1)&31];
        if(degree>=0)play(2,24+root+off[degree]+((step&128)&&root<5?12:0));
        if(degree==R)key_on(2,0);
    }
    drum=!!(s->kick&mask);
    if(drum)play(5,21);
    if((step&7)==4){PSG=0xe5;PSG=0xf7;}
    else if(!(step&1)){PSG=0xe4;PSG=0xfb;}
    else if((step&63)>=59){PSG=0xe5;PSG=0xfa;}
}
void music_tick(int track,int muted,int event,int chain){
    if(muted){if(current)silence();return;}
    if(current!=track+1){if(current)all_off();step=tick=0;current=track+1;}
    if(!tick)beat(track);
    if(tick==1&&drum)pitch(5,8);
    if(tick==2){PSG=0xff;if(drum)pitch(5,0);}
    if(event&&(!fx||event>=fx)){fx=event;age=0;key=chain;}
    if(fx)cue();
    else PSG=0xdf;
    if(++tick>=songs[track].rate-pal){tick=0;step++;}
}
