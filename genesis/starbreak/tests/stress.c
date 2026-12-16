#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"

static unsigned seed=0x2f678907;
static unsigned roll(void){
    seed=seed*1664525u+1013904223u;
    return seed>>16;
}
static void press(Game *g,int key){
    game_step(g,key);
    game_step(g,0);
}
static void demo(int rush,int hz){
    Game g;game_init(&g);g.hz=hz;
    press(&g,A);assert(g.state==GUIDE);
    press(&g,B);assert(g.state==TITLE);
    if(rush)press(&g,RIGHT);
    game_step(&g,B);
    for(int i=0;i<30;i++)game_step(&g,B);
    assert(g.demo);
    for(int i=0;i<20000 && g.state!=WIN;i++)game_step(&g,0);
    assert(g.state==WIN && !g.best[0] && !g.best[1]);
    printf("Demo %s at %d Hz: %u points, %d seconds left\n",
           rush?"Rush":"Arcade",hz,g.score,g.seconds);
    game_step(&g,START);
    assert(!g.demo && g.state==SERVE && g.rush==rush && !g.score);
    if(rush){
        for(int i=0;i<119*hz;i++)game_step(&g,0);
        assert(g.seconds==1);
        press(&g,START);assert(g.state==PAUSE);
        for(int i=0;i<3*hz;i++)game_step(&g,0);
        assert(g.seconds==1);
        press(&g,START);
        for(int i=0;i<hz;i++)game_step(&g,0);
        assert(g.state==OVER && g.timeout);
    }
}
int main(void){
    demo(0,60);demo(1,60);demo(1,50);demo(0,50);
    Game g;
    unsigned hits=0,losses=0,fire=0,n_plays=0;
    for(int trial=0;trial<500;trial++){
        game_init(&g);
        if(trial&1)press(&g,LEFT);
        press(&g,START);
        int pad=0;
        for(int frame=0;frame<12000;frame++){
            if(g.state==OVER||g.state==WIN)break;
            if(!frame || roll()%12==0)pad=roll()&127;
            if(g.state==SERVE && g.age>20)pad=frame%2?A:0;
            if((roll()%170)==0 && g.state==PLAY){
                /* Force different combinations of simultaneous pickups. */
                int i=roll()%3;
                g.drops[i].x=g.bat/FP;
                g.drops[i].y=(BAT_Y-3)*FP;
                g.drops[i].type=1+roll()%3;
            }
            game_step(&g,pad);
            assert(g.stars<=12 && g.lives<=6);
            assert(g.bat>=40*FP && g.bat<=280*FP);
            assert(g.dirty_count<=6);
            assert(g.chain<=9);
            int held=0;
            for(int i=0;i<3;i++){
                Ball *b=&g.balls[i];
                if(!b->active)continue;
                assert(b->x>=20*FP && b->x<=300*FP);
                assert(b->y>=28*FP && b->y<229*FP);
                held+=b->held;
            }
            assert(held<=1);
            if(g.dirty_count){
                int remaining=0;
                for(int k=0;k<COUNT;k++)remaining+=g.bricks[k]==GOLD;
                assert(g.stars==remaining);
            }
            n_plays+=g.state==PLAY;
            hits+=g.dirty_count;
            losses+=g.sound==DEATH;
            fire+=!!g.fire;
        }
    }
    printf("%u play frames, %u damaged bricks, %u losses, %u frames of fire\n",n_plays,hits,losses,fire);
}
