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
    case BOUNCE:note=22;vol=9;break;
    case PADDLE:note=15+age*2;vol=7;break;
    case LAUNCH:note=19+age*3;break;
    case CATCH:note=35-age*2;vol=7;break;
    case HIT:note=24+key*2;vol=5+(age>>1);break;
    case POWER:note=24+((age>>1)&3)*5;break;
    case STAR:note=31+(age/4)*4;break;
    case DEATH:note=36-age;vol=5+(age>>2);break;
    case SUCCESS:case NEWGAME:{
        static const u8 tune[]={12,19,24,28,31,36,40,43};
        note=tune[age>>2];
        vol=5;
        break;
    }
    }
    voice(2,note,vol+1);
    static const u8 length[]={0,2,5,9,7,6,16,18,35,32,32};
    if(++age>=length[fx])fx=0;
}
/* Algorithm 4 gives two independent modulator/carrier pairs. The patches
   here are in musical order (M1,C1,M2,C2), not the chip's slot order. */
typedef struct {u8 mul,level,attack,decay,fade,sustain;} Slot;
typedef struct {u8 feedback,pan; Slot op[4];} Patch;
static const Patch instruments[6]={
    /* Muted bass */
    {4,0xc0,{{1,24,31,16,5,0x39},{1,10,31,10,6,0x3c},
             {2,28,31,19,5,0x59},{1,16,31,13,6,0x4c}}},
    /* Bell */
    {1,0xc0,{{3,28,31,18,9,0x59},{1,15,30,13,7,0x5b},
             {7,35,31,17,7,0x59},{2,26,30,16,8,0x6b}}},
    /* Lead */
    {3,0xc0,{{2,28,25,15,4,0x3b},{1,11,27,10,3,0x2a},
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
/* Eight bars per loop. A negative root is a minor chord, encoded -1-root.
   Melody values select chord degrees, -1 ties, -2 rests. */
static const s8 chords[8][8]={
    {-1,8,3,10,-1,8,3,7}, {-6,1,8,3,-6,1,3,8},
    {-4,11,6,1,-4,6,11,10}, {3,10,-1,8,3,10,8,10},
    {-8,3,10,5,-8,3,-1,5}, {-1,8,-6,7,-1,3,8,7},
    {3,8,10,3,8,10,3,3}, {-1,-1,8,7,-6,-6,8,7}
};
static const s8 melody[8][16]={
    {4,-1,3,2, 1,2,3,-1, 0,-1,2,3, 4,-1,5,-2},
    {0,1,2,-1, 3,-1,1,2, 4,-1,3,-2, 2,1,2,-1},
    {2,-2,3,4, 2,-1,0,1, 2,1,3,-1, 4,3,2,-2},
    {0,-1,1,2, 4,-1,3,-1, 1,-2,0,1, 2,-1,-1,-2},
    {3,2,-2,1, 2,0,1,-1, 2,1,0,3, 4,-2,3,2},
    {2,0,1,0, 3,2,1,2, 4,-1,3,-1, 5,4,3,2},
    {0,-1,2,-1, 3,-1,4,-1, 5,-1,4,3, 3,-1,-1,-2},
    {0,2,3,2, 4,3,2,1, 0,3,2,3, 5,4,3,2}
};
static const u8 bassline[16]={1,0,0,1,0,0,2,0,1,0,1,0,0,3,2,0};
static const u8 arp[8]={0,2,1,3,2,4,3,1};
static const u8 rates[]={8,8,7,9,7,6,10,5};
static u8 drum;
static void beat(int track){
    int chord=chords[track][step>>4];
    int root=chord<0?-1-chord:chord;
    int third=chord<0?3:4;
    int off[]={0,third,7,12,12+third,19};
    int bass=bassline[step&15];
    if(bass)play(0,root+(bass==1?0:bass==2?12:7));
    if(!(step&15)){
        play(3,root+12+third);play(4,root+19);
    }
    if((step&1) || track==1 || track==4)
        play(1,24+root+off[arp[step&7]]);
    if(!(step&1)){
        int degree=melody[track][(step>>1)&15];
        if(degree>=0)play(2,24+root+off[degree]+((step&32)?0:12));
        if(degree==-2)key_on(2,0);
    }
    drum=((step&7)==0||(step&15)==10||((track==5||track==7)&&(step&3)==3));
    if(drum)play(5,23);
    if((step&7)==4){PSG=0xe5;PSG=0xf7;}
    else if(!(step&1)){PSG=0xe4;PSG=0xfb;}
    else if((step&15)>=13){PSG=0xe4;PSG=0xfc;}
}
void music_tick(int track,int muted,int event,int chain){
    if(muted){if(current)silence();return;}
    if(current!=track+1){if(current)all_off();step=tick=0;current=track+1;}
    if(!tick)beat(track);
    if(tick==1 && drum)pitch(5,8);
    if(tick==2){PSG=0xff;if(drum)pitch(5,0);}
    if(event && (!fx||event>=fx)){fx=event;age=0;key=chain;}
    if(fx)cue();
    else PSG=0xdf;
    if(++tick>=rates[track]-pal){tick=0;step=(step+1)&127;}
}
