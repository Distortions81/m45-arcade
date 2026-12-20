#include "game.h"
#include <assert.h>
#include <stdio.h>
static unsigned state=0x9e838607;
static int random16(void){
    state^=state<<13;state^=state>>17;state^=state<<5;
    return (int)(state>>16);
}
int main(void){
    Game g;
    u8 key=0;
    int crashes=0,impacts[10]={0},landings=0;
    for(int i=0;i<2500000;i++){
        if(i%1000==0||g.state==TITLE||g.state==LOST||g.state==REPORT){
            game_init(&g);g.taught=1;g.mode=random16()%MODES;
            game_step(&g,START);game_step(&g,0);g.stage=random16()%8;
            game_step(&g,START);game_step(&g,0);game_step(&g,START);game_step(&g,0);game_step(&g,A);key=0;
        }
        if(i%24==0){static const u8 keys[]={A,A|RIGHT,A|LEFT,0,RIGHT,LEFT,B|RIGHT,B,C,C|LEFT,B|LEFT,B|RIGHT};key=keys[random16()%12];}
        if((random16()&255)==0)key=START;
        if(g.state==DOCK)key=A;
        if(g.state==CRASH)key=(i&1)?START:0;
        else if(g.state==FLIGHT&&(random16()&15)==0)key=pilot_input(&g);
        else if(g.state==PAUSE)key=(i&1)?START:0;
        game_step(&g,key);
        assert(g.stage<8&&g.state<=CREDITS&&g.cam>=0&&g.cam<=192);
        assert(g.fuel>=0&&g.fuel<=MAX_FUEL&&occupants(&g)<=2);
        assert(g.angle>=-24&&g.angle<=24&&g.vy>=-610&&g.vy<=720);
        if(g.state==CRASH&&!g.age){assert(g.reason&&g.reason<=POUR);impacts[g.reason]++;crashes++;}
        if(g.state==BOARD&&!g.age)landings++;
    }
    printf("2,500,000 mixed-input frames, %d crashes, %d pickups\n",crashes,landings);
    for(int i=1;i<=POUR;i++)fprintf(stderr,"reason %d = %d\n",i,impacts[i]);
    assert(crashes>5000&&impacts[ROCK]&&impacts[HEAT]&&impacts[DRILL]&&impacts[FALL]);
    return 0;
}
