#include "game.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static void check(const Game *g){
    int stars=0;
    for(int i=0;i<COUNT;i++){
        assert(g->bricks[i]<=GOLD);
        stars+=g->bricks[i]==GOLD;
    }
    assert(g->boss ? (!stars && g->stars<=5) : stars==g->stars);
    assert(g->stage<STAGES && g->lives<=6 && g->chain<=9);
    assert(g->dirty_count<=6 && g->aim>=-6 && g->aim<=6);
    for(int i=0;i<3;i++)if(g->balls[i].active){
        const Ball *b=&g->balls[i];
        assert(b->x>=20*FP && b->x<=300*FP);
        assert(b->y>=28*FP && b->y<=229*FP);
    }
}
static void step(Game *g,int pad){game_step(g,pad);check(g);}
static void tap(Game *g,int pad){step(g,pad);step(g,0);}
static int autopilot(const Game *g){
    if(g->state==TITLE || g->state==CLEAR)return (g->previous&START)?0:START;
    if(g->state==LOST)return 0;
    int x=g->bat/FP,y=-1;
    for(int i=0;i<3;i++)if(g->balls[i].active && g->balls[i].held){
        /* Carry the ball directly below the lowest remaining star,
           approach the paddle target from rest and serve vertically. */
        if(g->boss){
            int target=(g->crown_x+g->crown_v*30)/FP;
            if(target>252)target=504-target;
            if(target<68)target=136-target;
            if(g->aim)return B|((g->previous&(UP|DOWN))?0:g->aim<0?DOWN:UP);
            if(abs(target-x)>6)return B|(x<target?RIGHT:LEFT);
            return A;
        }
        for(int n=COUNT-1;n>=0;n--)if(g->bricks[n]==GOLD){
            int target=28+24*(n%COLS);
            target=target<40?40:target>280?280:target;
            if(g->aim)return B|((g->previous&(UP|DOWN))?0:g->aim<0?DOWN:UP);
            if(abs(target-x)>2)return B|(x<target?RIGHT:LEFT);
            return A;
        }
    }
    int target=x;
    for(int i=0;i<3;i++){
        const Ball *b=&g->balls[i];
        if(b->active && b->vy>0 && b->y>y){
            target=b->x/FP;y=b->y;
        }
    }
    return B|(target>x+3?RIGHT:target<x-3?LEFT:0);
}
static void run(void){
    Game g;game_init(&g);
    int stage=-1,holds=0,drops=0;
    for(int t=0;t<60000;t++){
        int pad=autopilot(&g);
        step(&g,pad);
        if(g.stage!=stage){
            printf("Frame %5d: sector %d, %d stars, score %u\n",t,g.stage+1,g.stars,g.score);
            stage=g.stage;
        }
        holds+=g.sound==CATCH;
        drops+=g.sound==POWER;
        if(g.state==WIN){
            printf("Win at %d frames. %d catches, %d pickups, score %u\n",t,holds,drops,g.score);
            assert(holds && drops && g.score && g.best[0]==g.score);
            for(int i=0;i<25;i++)step(&g,0);
            tap(&g,START);assert(g.state==TITLE);
            tap(&g,START);assert(g.state==SERVE && g.score==0 && g.best[0]);
            return;
        }
        assert(g.state!=OVER);
    }
    fprintf(stderr,"Timed out in sector %d: %d stars remain, x %d aim %d\n",g.stage+1,g.stars,g.bat/FP,g.aim);
    exit(1);
}
int main(void){
    Game g;game_init(&g);
    tap(&g,C);assert(g.mute);
    tap(&g,START);assert(g.state==SERVE && g.lives==4);
    tap(&g,UP);assert(g.aim==-3);
    tap(&g,A);assert(g.state==PLAY);
    tap(&g,START);assert(g.state==PAUSE);
    Ball b=g.balls[0];
    for(int i=0;i<120;i++)step(&g,RIGHT);
    assert(!memcmp(&g.balls[0],&b,sizeof(b)));
    tap(&g,C);assert(!g.mute);
    tap(&g,START);assert(g.state==PLAY);
    for(int i=0;i<4;i++){
        g.balls[0]=(Ball){25*FP,228*FP,0,150,1,0};
        step(&g,0);
        assert(g.lives==3-i);
        for(int j=0;j<80;j++)step(&g,0);
    }
    assert(g.state==OVER);
    tap(&g,START);assert(g.state==TITLE);
    run();
    puts("PASS: motion, pause, mute, loss, replay, all stages and score retention");
}
