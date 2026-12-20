#include "game.h"
/* The PSG carries short game cues and snare/hat sounds. The note table
   starts at A2. The FM sequencer below uses A1 as its origin. */
#define PSG (*(volatile u8*)0xc00011)
static const u16 divider[]={1017,960,906,855,807,762,719,679,641,605,571,539,508,480,453,428,404,381,360,339,320,302,285,269,254,240,226,214,202,190,180,170,160,151,143,135,127,120,113,107,101,95,90,85,80,76,71,67,64,60,57,53,50,48,45,42,40,38,36,34};
static u8 current,step,tick,fx,age,key,pal;
static void all_off(void);
static u8 left;
static void voice(int n,int note,int volume){
    unsigned v=divider[note];
    PSG=0x80|(n<<5)|(v&15);
    PSG=(v>>4)&63;
    PSG=0x90|(n<<5)|volume;
}
void silence(void){
    PSG=0x9f;PSG=0xbf;PSG=0xdf;PSG=0xff;
    if(current)all_off();
    current=0;fx=left=0;
}
static void cue(void){
    int note=0,vol=15;
    switch(fx){
    case THRUST:
        if(!age)PSG=0xe6;
        PSG=0xf3;break;
    case INCOMING:{
        /* Call sign: two rising pips with a gap before the reply. */
        static const u8 call[]={27,34,0,39,39,39};
        note=call[age/3];vol=note?6+(age%3)+(age>=12?age-12:0):15;
        break;}
    case CAPTURE:note=age<5?32:27;vol=7+(age%5);break;
    case BOOTSTEP:note=age<2?14:4;vol=8+age;break;
    case READY:note=age<4?27:34;vol=9+(age>>1);break;
    /* A pair of eighth notes at Peridot's 145 BPM, answered a
       fifth up. The punch clock strikes C over Lost Frequency. */
    case TAP:note=age<2?31:19;vol=7+age;break;
    case ANSWER:note=38;vol=7+(age>>1);break;
    case BELL:note=age<3?46:39;vol=7+(age>>2);break;
    case CHIME:{
        /* The title refrain, one star per syllable. */
        static const u8 notes[]={34,39,38,36,34,31,29,27};
        note=notes[key&7];vol=6+(age>>2);break;}
    case SELECT:note=24+age*2;vol=7+age/2;break;
    case RELEASE:note=32-age*2;vol=7+(age>>1);break;
    case PICKUP:{
        static const u8 pickup[]={15,22,27,31,34,39};
        note=pickup[age>>2];vol=7+(age&3);break;}
    case WARNING:note=29+((age>>3)&1)*6;vol=9;break;
    case RETRO:note=22-age;vol=11;break;
    case IMPACT:case COLLAPSE:
        note=23-(age>>1);vol=8+(age>>3);
        if(!age)PSG=0xe6;
        PSG=0xf0|(5+(age>>2));break;
    case LIFT:note=7+(age*3>>1);vol=7+(age>>3);break;
    case VICTORY:{
        static const u8 tune[]={15,19,22,27,29,31,34,39};
        note=tune[age>>2]+(key&1);vol=8;
        break;
    }
    }
    /* A PSG step is 2 dB. Keep true rests silent and give short
       transients enough level to clear the FM lead. */
    if(vol<15)vol=vol<7?0:vol-7;
    voice(2,note,vol);
    static const u8 length[]={0,3,8,12,24,20,16,32,39,32,20,34,8,12,30,18,10,6,10};
    if(++age>=length[fx]){
        if(fx==THRUST||fx==IMPACT||fx==COLLAPSE)PSG=0xff;
        fx=0;
    }
}
/* Algorithm 4 gives two independent modulator/carrier pairs. The patches
   here are in musical order (M1,C1,M2,C2), not the chip's slot order. */
typedef struct {u8 mul,level,attack,decay,fade,sustain;} Slot;
typedef struct {u8 feedback,pan; Slot op[4];} Patch;
static const Patch instruments[]={
    /* Round bass */
    {2,0xc0,{{1,32,31,16,6,0x39},{1,10,31,9,3,0x3c},
             {2,34,31,19,5,0x59},{1,18,31,13,6,0x4c}}},
    /* Pick bass */
    {5,0xc0,{{1,19,31,15,5,0x49},{1,10,31,11,4,0x3d},
             {3,22,31,23,8,0x69},{1,20,31,16,8,0x4c}}},
    /* Porcelain */
    {1,0xc0,{{3,29,31,19,9,0x59},{1,18,31,13,7,0x5b},
             {7,34,31,17,7,0x59},{2,30,31,16,8,0x6b}}},
    /* Low reed */
    {3,0xc0,{{2,31,25,12,3,0x29},{1,16,23,10,2,0x1b},
             {1,29,22,11,3,0x3b},{0x31,24,22,10,2,0x2a}}},
    /* Section brass */
    {4,0xc0,{{1,23,24,12,5,0x2b},{1,17,24,9,3,0x2a},
             {1,27,21,15,5,0x3b},{0x52,27,21,9,4,0x2a}}},
    /* Strings */
    {1,0xc0,{{1,33,18,9,3,0x29},{1,22,17,8,2,0x18},
             {2,37,16,10,2,0x39},{0x22,28,17,8,2,0x18}}},
    /* Tines */
    {2,0xc0,{{1,27,31,18,8,0x69},{1,15,31,12,4,0x4a},
             {5,34,31,19,6,0x59},{2,27,30,17,8,0x5b}}},
    /* Wire */
    {6,0xc0,{{1,23,29,16,4,0x39},{1,19,28,11,4,0x3b},
             {2,24,29,17,5,0x49},{0x51,21,26,12,4,0x3b}}},
    /* Drawbars */
    {2,0xc0,{{2,34,28,14,4,0x39},{1,18,28,11,3,0x2b},
             {3,36,25,14,5,0x49},{2,26,27,9,3,0x2a}}},
    /* Breath */
    {1,0xc0,{{1,42,22,10,3,0x29},{1,14,21,9,2,0x1a},
             {2,36,23,13,5,0x49},{0x51,24,22,9,2,0x29}}},
    /* Kick */
    {5,0xc0,{{1,16,31,26,14,0x8f},{1,8,31,17,14,0x8f},
             {4,17,31,30,18,0x9f},{2,19,31,24,14,0x9f}}}
};
#include "score.h"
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
}
static void arrange(int song){
    for(int i=0;i<6;i++){
        int bank=i<3?0:2,local=i<3?i:i-3;
        const Patch *patch=&instruments[i==5?10:bands[song][i]];
        write_fm(bank,0xb0+local,4|(patch->feedback<<3));
        write_fm(bank,0xb4+local,i==3?0x80:i==4?0x40:patch->pan);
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
/* Pitch in sixteenths of one semitone, starting at A1. */
static void pitch(int ch,int n){
    int block=2;
    if(n<0)n=0;
    while(n>=192){n-=192;block++;}
    int f=fnum[n];
    if(pal)f+=f/110;
    int bank=ch<3?0:2,local=ch<3?ch:ch-3;
    write_fm(bank,0xa4+local,(block<<3)|(f>>8));
    write_fm(bank,0xa0+local,f);
}
static u16 phase;
static u8 gate[5],held,drum;
static s16 lead,goal;
static u8 attenuation;
static s8 dynamics[6];
static void volume(int ch,int patch,int delta){
    /* Back down only the carriers. The timbre and score stay intact. */
    dynamics[ch]=delta;delta+=attenuation;
    int bank=ch<3?0:2,local=ch<3?ch:ch-3;
    write_fm(bank,0x48+local,instruments[patch].op[1].level+delta);
    write_fm(bank,0x4c+local,instruments[patch].op[3].level+delta);
}
static void beat(int track){
    const u8 *p=score[track][step++];
    for(int i=0;i<5;i++,p+=2){
        if(gate[i]&&!--gate[i]&&!p[0])key_on(i,0);
        if(!p[0])continue;
        int bend=(p[1]&64)&&i==2&&held;
        if(!bend)key_on(i,0);
        gate[i]=p[1]&15;
        int note=(p[0]-33)*16;
        int level=(i==1?5:i>=3?4:0)+((p[1]&48)==48?9:p[1]&16?-3:p[1]&32?4:0);
        volume(i,bands[track][i],level);
        if(i==2){
            if(!bend)lead=note;
            goal=note;held=1;
        }
        if(!bend){pitch(i,note);key_on(i,1);}
    }
    if(!gate[2])held=0;
    drum=*p;
    if(drum==1||drum==2){
        key_on(5,0);volume(5,10,drum==1?7:0);pitch(5,21*16);key_on(5,1);
    }
    if(drum==4&&attenuation<24){PSG=0xe5;PSG=0xf7+(attenuation*3>>3);}
    if(drum==3&&attenuation<16){PSG=0xe4;PSG=0xfc+(attenuation*3>>3);}
}
static void effects(int event,int stage){
    /* An engine hold sustains noise without resetting the shift register.
       A new notification may interrupt a softer sound, never the reverse. */
    if(event==THRUST&&fx==THRUST)age=1;
    else if(event&&(!fx||event>=fx||event==IMPACT||event==CHIME||
            event==WARNING||event==PICKUP||event==LIFT||event==VICTORY)){
        if(fx==THRUST||fx==IMPACT||fx==COLLAPSE)PSG=0xff;
        fx=event;age=0;key=stage;
    }
    if(fx)cue();else PSG=0xdf;
}
void music_tick(int track,int level,int event,int stage){
    if(!level){
        if(current)silence();
        effects(event,stage);
        return;
    }
    int limit=pal?750:900;
    if(current!=track+1){
        silence();arrange(track);
        for(int i=0;i<5;i++)gate[i]=0;
        step=held=0;phase=limit;current=track+1;
    }
    if(attenuation!=(4-level)*8){
        attenuation=(4-level)*8;
        for(int i=0;i<6;i++)volume(i,i==5?10:bands[track][i],dynamics[i]);
    }
    if(phase>=limit){phase-=limit;tick=0;beat(track);}
    if(held){
        int shift=(goal-lead)/2;
        lead+=shift?shift:goal-lead;
        int vibrato=held>12?wave(held*5)>>3:0;
        pitch(2,lead+vibrato);
        if(held<255)held++;
    }
    if(drum==1||drum==2){
        if(tick==1)pitch(5,8*16);
        if(tick==2)pitch(5,0);
    }
    if(tick==2&&fx!=THRUST)PSG=0xff;
    effects(event,stage);
    phase+=tempos[track];tick++;
}

/* Two otherwise idle PSG tones form a short, inflected radio syllable.
   Keep the third tone free for the ship, chimes and station replies. */
void syllable(int tag){
    typedef struct {u8 pitch,color,hold; s8 bend,melody[7];} Talker;
    static const Talker cast[]={
        {17,12,6, 1,{0,3,2,0,5,2,-2}},  /* Mica */
        {19, 7,7,-1,{0,2,5,4,2,0,2}},  /* Nell */
        {25,12,4, 2,{0,5,0,3,7,3,0}},  /* Kit */
        {10,19,8,-2,{0,0,2,-2,0,3,0}}, /* Pax */
        {22, 7,5, 2,{0,4,7,4,2,4,7}},  /* Uma */
        {16,12,4, 0,{0,0,5,5,0,2,0}},  /* Teo */
        {13, 7,6, 2,{0,3,5,3,0,-2,0}}, /* Bo */
        { 8,12,8,-1,{0,-2,0,1,0,-2,0}},/* Reed */
        {21,19,6,-2,{0,2,0,7,5,4,0}},  /* Fern */
        {15,19,7, 2,{0,2,3,7,5,3,0}},  /* Lio */
        {24, 7,5,-1,{0,7,5,3,2,5,0}},  /* Jan */
        {11, 7,7,-2,{0,1,-2,0,3,1,0}}, /* Sol */
        {23,12,4, 1,{0,2,4,2,5,7,4}},  /* Wren */
        {12,12,8, 1,{0,-2,0,2,0,-3,0}},/* Ash */
        {18,19,5,-2,{0,5,3,0,2,3,0}},  /* Eli */
        {14, 7,7,-1,{0,4,2,-1,0,2,5}}, /* Jo */
        {26,12,4,-2,{0,3,5,0,7,5,3}}}; /* Bea */
    static u8 person,note;
    if(tag>0&&tag<=136){
        person=(tag-1)>>3;
        int n=(tag-1)&7;
        const Talker *v=cast+person;
        note=v->pitch+(n==7?7:v->melody[n]);
        left=v->hold;
    }
    if(!left)return;
    const Talker *v=cast+person;
    int age=v->hold-left;
    int pitch=note+(age<2?0:age<4?v->bend:v->bend*2);
    voice(0,pitch,age<2?1:age<4?3:6);
    voice(1,pitch+v->color,age<2?5:8);
    if(!--left){PSG=0x9f;PSG=0xbf;}
}
