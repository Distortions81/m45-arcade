#include "game.h"
#include <assert.h>
#include <stdio.h>
static unsigned seed=0x48415242;
static unsigned next(void){seed=seed*1664525u+1013904223u;return seed>>16;}
int main(void){
    Game g;
    for(int n=0;n<160;n++){
        game_init(&g);g.mode=n%4;game_step(&g,START);
        int pad=0;
        for(int t=0;t<15000;t++){
            if(!(t%9)){
                pad=next()&127;
                if((next()&15)==0)pad=START;
            }
            if(g.state==DOWNED)pad=g.age==40?START:0;
            if(g.state==PAUSE)pad=g.age==7?START:0;
            if(g.state==OVER||g.state==ENDING){game_init(&g);g.mode=next()%4;pad=START;}
            game_step(&g,pad);
            assert(g.stage<4&&g.mode<4&&g.hp<=max_hp(&g)&&g.energy<=64);
            assert(g.drones<=2&&g.streak<=99&&g.score<=999999&&g.hull<=g.armor);
            assert(g.nextfx<EFFECTS&&g.rescued<=4);
            if(g.state==PLAY){assert(g.x>=22&&g.x<=292&&g.y>=35&&g.y<=197);}
            for(int i=0;i<FOES;i++)assert(g.enemy[i].type<=7);
            for(int i=0;i<EFFECTS;i++)assert(g.fx[i].age<=18);
        }
    }
    puts("2,400,000 deterministic mixed-input steps passed");
}
