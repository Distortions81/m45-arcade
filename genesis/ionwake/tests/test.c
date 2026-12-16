#include "game.h"
#include <assert.h>
#include <stdio.h>

static Game g;
static void tap(int key){game_step(&g,key);game_step(&g,0);}
static void reset(void){game_init(&g);tap(START);assert(g.state==PLAY);}
static void menu(void){
    game_init(&g);
    assert(g.state==TITLE&&g.mode==ARCADE&&!g.demo);
    tap(DOWN);assert(g.state==CHECK);tap(START);
    tap(A);assert(g.state==GUIDE);tap(A);
    tap(C);assert(g.state==JUKE);tap(LEFT);assert(g.track==TRACKS-1);
    tap(RIGHT);assert(!g.track);tap(C);assert(g.mute);tap(C);tap(START);
    tap(LEFT);assert(g.mode==CRUISE);tap(LEFT);assert(g.mode==RUSH);
    tap(B);assert(g.demo);tap(START);assert(!g.demo&&g.state==TITLE);
    for(int i=0;i<1300;i++)game_step(&g,0);
    assert(g.demo);tap(A);assert(!g.demo&&g.state==TITLE);
    reset();tap(START);assert(g.state==PAUSE);
    int frame=g.frame,x=g.x;
    for(int t=0;t<30;t++)game_step(&g,RIGHT);
    assert(g.x==x&&g.frame==frame);
    tap(C);assert(g.mute);tap(START);assert(g.state==PLAY);
    tap(START);tap(A);assert(g.state==TITLE);
}
static void inputs(void){
    reset();
    int x=g.x,y=g.y;
    game_step(&g,UP|RIGHT|A);
    assert(g.x==x+3&&g.y==y-3&&g.ray[0].active);
    for(int t=0;t<10;t++)game_step(&g,0);
    g.drones=2;
    game_step(&g,B|DOWN);
    assert(g.focus&&g.y==y-1&&g.ray[3].active);
    game_step(&g,C);
    assert(g.pulse==28&&!g.energy&&g.invuln);
    for(int i=0;i<30;i++)game_step(&g,C);
    assert(!g.pulse);
    for(int i=0;i<55;i++)game_step(&g,UP|LEFT);
    assert(g.x==22&&g.y==35);
    for(int i=0;i<100;i++)game_step(&g,DOWN|RIGHT);
    assert(g.x==292&&g.y==197);
}
static void hits(void){
    reset();g.energy=0;g.invuln=0;
    Shot s={g.x*FP,(g.y+10)*FP,0,0,1,0};
    g.orb[0]=s;game_step(&g,0);
    assert(g.energy==6&&g.score==50&&g.orb[0].grazed);
    game_step(&g,0);assert(g.energy==6);
    g.orb[0].y=g.y*FP;game_step(&g,0);
    assert(g.hp==4&&g.invuln&&!g.orb[0].active);
    g.orb[0]=s;g.orb[0].y=g.y*FP;game_step(&g,0);assert(g.hp==4);
    g.item[0]=(Pickup){g.x,g.y,1};game_step(&g,0);assert(g.drones==1);
    g.item[0]=(Pickup){g.x,g.y,2};game_step(&g,0);assert(g.hp==5);
    g.hp=1;g.invuln=0;g.orb[0]=s;g.orb[0].y=g.y*FP;game_step(&g,0);
    assert(g.state==DOWNED);
    for(int i=0;i<30;i++)game_step(&g,0);
    tap(START);assert(g.state==PLAY&&g.credits==2&&g.hp==5&&g.used==1);
    g.credits=0;g.hp=1;g.invuln=0;g.orb[0]=s;g.orb[0].y=g.y*FP;
    for(int i=0;i<80;i++)game_step(&g,0);
    assert(g.state==OVER);tap(START);assert(g.state==TITLE);
    assert(g.best[ARCADE]==50);
}
static void campaign(int mode){
    game_init(&g);g.mode=mode;game_step(&g,B);
    unsigned bosses=0,cleared=0,local=0;
    int t;
    for(t=0;t<30000&&g.state!=ENDING;t++){
        game_step(&g,0);
        assert(g.demo&&g.stage<STAGES&&g.hp<=max_hp(&g));
        if(g.boss>ARRIVAL)bosses|=1u<<g.stage;
        if(g.state==CLEAR)cleared|=1u<<g.stage;
        for(int i=0;i<FOES;i++){
            Enemy *e=g.enemy+i;
            if(e->hp&&e->type>=4)local|=1u<<(e->type-4);
        }
    }
    assert(bosses==15&&cleared==15&&g.state==ENDING);
    assert(g.rescued==(mode==RUSH?0:4)&&local==(mode==RUSH?0:15));
    assert(g.score>0&&!g.best[mode]);
    printf("Mode %d, %d frames, %u points, %d rescues, %d continues\n",mode,t,g.score,g.rescued,g.used);
    for(int i=0;i<370;i++)game_step(&g,0);
    assert(g.state==TITLE&&!g.demo);
}
int main(void){
    menu();inputs();hits();
    for(int i=0;i<MODES;i++)campaign(i);
    puts("Controls, hits, power-ups, continues and endings passed.");
}
