#include "game.h"

/* No platform I/O. The cartridge and the test runner share this simulation.
   Coordinates are centers. Ships and drops use integer pixels, projectiles
   and enemies have four fractional bits. */
static int absval(int n){return n<0?-n:n;}
static int clamp(int n,int low,int high){return n<low?low:n>high?high:n;}
int wave(int n){
    static const s8 sine[64]={0,3,6,9,12,15,18,20,23,25,27,28,30,31,31,32,
         32,32,31,31,30,28,27,25,23,20,18,15,12,9,6,3,
         0,-3,-6,-9,-12,-15,-18,-20,-23,-25,-27,-28,-30,-31,-31,-32,
         -32,-32,-31,-31,-30,-28,-27,-25,-23,-20,-18,-15,-12,-9,-6,-3};
    return sine[n&63];
}
int max_hp(const Game *g){return g->mode==CRUISE?7:g->mode==ACE?3:5;}
static void change(Game *g,int state){g->age=0;g->state=state;}
static void cue(Game *g,int sound){if(g->sound<sound)g->sound=sound;}
static void score(Game *g,int n){
    g->score+=n;
    if(g->score>999999)g->score=999999;
    if(!g->demo&&g->score>g->best[g->mode])g->best[g->mode]=g->score;
}
static void fill(Game *g,int n){
    g->energy=clamp(g->energy+n,0,MAX_ENERGY);
}
static void pop(Game *g,int x,int y){
    Effect *f=&g->fx[g->nextfx];
    f->x=x;f->y=y;f->age=18;
    if(++g->nextfx==EFFECTS)g->nextfx=0;
}
static void fade(Game *g){
    for(int i=0;i<EFFECTS;i++)if(g->fx[i].age){g->fx[i].age--;g->fx[i].x--;}
    if(g->pulse)g->pulse--;
    if(g->flash)g->flash--;
}
static void purge(Game *g){
    for(int i=0;i<ORBS;i++)g->orb[i].active=0;
}
static void empty(Game *g){
    purge(g);
    for(int i=0;i<RAYS;i++)g->ray[i].active=0;
    for(int i=0;i<FOES;i++)g->enemy[i].hp=0;
    for(int i=0;i<ITEMS;i++)g->item[i].type=0;
    for(int i=0;i<EFFECTS;i++)g->fx[i].age=0;
}
static void launch(Game *g){
    empty(g);
    g->boss=g->flash=g->charge=g->dive=g->pulse=g->bank=g->focus=0;
    g->saved=g->signal=0;g->pod_x=-32;
    g->cool=g->clock=g->kills=g->streak=g->combo=0;
    g->distance=g->mode==RUSH?INTRO:INTRO+(13+g->stage*2)*WAVE+115+RESCUE+ENCOUNTER;
    g->x=50;g->y=114;g->invuln=75;
    g->armor=g->hull=136+38*g->stage+(g->mode==ACE?62:g->mode==CRUISE?-34:0);
    change(g,PLAY);
    cue(g,LIFT);
}
static void new_game(Game *g,int demo){
    g->demo=demo;g->stage=g->score=g->used=g->peak=g->rescued=0;
    g->hp=max_hp(g);g->energy=MAX_ENERGY;g->drones=g->mode==RUSH?2:0;
    g->credits=g->mode==ACE?1:g->mode==CRUISE?5:3;
    launch(g);
}
void game_init(Game *g){
    u8 *p=(u8*)g;
    for(unsigned i=0;i<sizeof *g;i++)p[i]=0;
    g->hz=60;g->mode=ARCADE;
}
static void hurt(Game *g){
    if(g->invuln||!g->hp)return;
    pop(g,g->x,g->y);g->invuln=105;g->streak=g->combo=0;
    if(g->drones)g->drones--;
    fill(g,16);purge(g);cue(g,HURT);
    if(!--g->hp){change(g,DOWNED);cue(g,BREAK);}
}
static void drop(Game *g,int x,int y,int type){
    for(int i=0;i<ITEMS;i++)if(!g->item[i].type){
        g->item[i].x=x;g->item[i].y=y;g->item[i].type=type;return;
    }
}
static void scrap(Game *g,Enemy *e){
    int x=e->x>>4,y=e->y>>4;
    e->hp=0;g->kills++;
    pop(g,x,y);cue(g,SCRAP);
    if(g->streak<99)g->streak++;
    if(g->streak>g->peak)g->peak=g->streak;
    g->combo=110;
    score(g,(100+50*e->type)*clamp(1+(g->streak>>2),1,5));
    fill(g,3);
    if(g->kills%12==0)drop(g,x,y,2);
    else if(g->kills%6==0||g->kills==3)drop(g,x,y,1);
}
static void collect(Game *g){
    for(int i=0;i<ITEMS;i++){
        Pickup *p=g->item+i;
        if(!p->type)continue;
        int dx=g->x-p->x,dy=g->y-p->y;
        if(absval(dx)<20&&absval(dy)<17){
            if(p->type==2&&g->hp<max_hp(g))g->hp++;
            else if(p->type==1&&g->drones<2)g->drones++;
            else{fill(g,16);score(g,500);}
            p->type=0;cue(g,TAKE);continue;
        }
        if(absval(dx)<55&&absval(dy)<42){
            p->x+=clamp(dx,-4,4);p->y+=clamp(dy,-4,4);
        }else if((p->x-=2)<-9)p->type=0;
    }
}
static void bolt(Game *g,int x,int y,int dy,int damage){
    for(int i=0;i<RAYS;i++)if(!g->ray[i].active){
        Shot *p=g->ray+i;
        p->x=x*FP;p->y=y*FP;p->dx=FP*9;p->dy=dy;p->active=damage;return;
    }
}
static void pulse(Game *g){
    g->energy=0;g->pulse=28;g->invuln=95;cue(g,PULSE);purge(g);
    for(int i=0;i<FOES;i++)if(g->enemy[i].hp)scrap(g,g->enemy+i);
    if(g->boss>ARRIVAL&&g->hull){g->hull=g->hull>18?g->hull-18:0;g->flash=9;}
}
static void pilot(Game *g,int pad,int edge){
    if(g->invuln)g->invuln--;
    if(g->combo&&!--g->combo)g->streak=0;
    if((g->clock&31)==0)fill(g,1);
    int focus=g->focus=!!(pad&B);
    int speed=focus?2:4;
    int dx=!!(pad&RIGHT)-!!(pad&LEFT),dy=!!(pad&DOWN)-!!(pad&UP);
    if(dx&&dy&&!focus)speed=3;
    g->bank=dy+1;
    g->x=clamp(g->x+dx*speed,22,292);
    g->y=clamp(g->y+dy*speed,35,197);
    if((edge&C)&&g->energy==MAX_ENERGY)pulse(g);
    if(g->cool)g->cool--;
    if(!g->cool&&(pad&(A|B))){
        g->cool=focus?6:8;cue(g,SHOT);
        bolt(g,g->x+17,g->y,0,2);
        if(g->drones)bolt(g,g->x-6,g->y-11,focus?1:-21,1);
        if(g->drones>1)bolt(g,g->x-6,g->y+11,focus?-1:21,1);
    }
}
/* Type 0 flies in ribbons, type 1 slows down to fire, type 2
   steers toward the courier and type 3 is a heavily armored hauler. */
static void spawn(Game *g,int kind,int y){
    static const u8 hp[]={2,4,3,9,8,3,6,2};
    for(int i=0;i<FOES;i++)if(!g->enemy[i].hp){
        Enemy *e=g->enemy+i;
        e->type=kind;e->hp=hp[kind];e->age=e->flash=0;
        e->x=332*FP;e->y=y*FP;e->base=y;return;
    }
}
/* An optional distress call in each sector. The capsule drifts in from
   the right with a different trajectory each time. It never takes damage. */
static void rescue(Game *g,int t){
    int stage=g->stage;
    if(t==0){g->signal=1;cue(g,ALERT);}
    if(t==86)g->signal=0;
    if(t==100||t==144||t==188||t==232){
        spawn(g,stage&1?1:0,t%8==4?46:180);
        if(stage>1)spawn(g,2,t%8==4?190:50);
    }
    if(t<94||g->saved)return;
    int age=t-94;
    int x=334-age-(age>>2);
    int y=114+wave((age>>2)+stage*16)*(stage+3)/3;
    g->pod_x=x;g->pod_y=y;
    if(absval(g->x-x)<22&&absval(g->y-y)<22){
        g->saved=1;g->pod_x=-32;g->rescued++;
        fill(g,MAX_ENERGY);score(g,5000);cue(g,VICTORY);
        if(g->hp<max_hp(g))g->hp++;
    }
}
/* One local encounter per route, following the rescue. */
static void encounter(Game *g,int t){
    if(t==0){g->signal=2;cue(g,ALERT);}
    if(t==68)g->signal=0;
    if(t<60||t>445)return;
    t-=60;
    switch(g->stage){
    case 0:
        if(t%86==0){
            int n=t/86;
            spawn(g,4,52+n*17);
            spawn(g,4,182-n*14);
        }
        break;
    case 1:
        if(t%19==0)spawn(g,5,42+((t/19)*53)%132);
        break;
    case 2:
        if(t%94==0){
            spawn(g,6,42);spawn(g,6,189);
        }
        if(t%94==52)spawn(g,0,114+wave(t));
        break;
    case 3:
        if(t%24==0){
            spawn(g,7,113);spawn(g,7,115);
        }
        break;
    }
}
static void formation(Game *g){
    static const u8 route[STAGES][19]={
        {0,1,2,3,4,0,5,1,6,3,2,7,8},
        {2,5,0,6,4,7,1,8,3,5,6,9,7,4,8},
        {7,6,4,8,9,2,5,7,1,8,6,4,9,0,7,8,9},
        {9,0,5,7,6,4,8,3,9,7,8,5,4,6,9,7,8,9,8}};
    int clock=g->clock-INTRO;
    if(clock<0||g->clock>=g->distance-115)return;
    int call=WAVE*(6+g->stage);
    if(clock>=call){
        if(clock<call+RESCUE){rescue(g,clock-call);return;}
        clock-=RESCUE;
    }
    int local=call+WAVE*3;
    if(clock>=local){
        if(clock<local+ENCOUNTER){encounter(g,clock-local);return;}
        clock-=ENCOUNTER;
    }
    int index=clock/WAVE,t=clock%WAVE;
    switch(route[g->stage][index]){
    case 0:case 1:
        if(t<100&&t%20==0)spawn(g,0,(route[g->stage][index]?167:60)+(t>>2)-12);
        break;
    case 2:if(t<100&&t%24==0)spawn(g,0,48+t+8);break;
    case 3:if(t==0||t==36)spawn(g,1,t?154:80);break;
    case 4:if(t<105&&t%28==0)spawn(g,2,t&4?45:185);break;
    case 5:if(t==0)spawn(g,3,116);else if(t==40||t==68)spawn(g,0,t==40?64:168);break;
    case 6:if(t==0||t==38||t==76)spawn(g,1,170-t-t/2);break;
    case 7:if(t<72&&t%24==0){spawn(g,0,56+t);spawn(g,0,164-t);}break;
    case 8:if(t==0||t==55)spawn(g,3,t?150:80);else if(t==30||t==90)spawn(g,2,112);break;
    case 9:if(t<110&&t%22==0)spawn(g,t&2?2:1,t&2?177:52+t/2);break;
    }
}
static void fire(Game *g,int x,int y,int dx,int dy){
    if(g->pulse||x<18)return;
    for(int i=0;i<ORBS;i++)if(!g->orb[i].active){
        Shot *p=g->orb+i;
        p->x=x*FP;p->y=y*FP;p->dx=dx;p->dy=dy;p->active=1;p->grazed=0;return;
    }
}
static void aimed(Game *g,int x,int y,int spread){
    int dx=g->x-x,dy=g->y-y;
    int len=absval(dx)+absval(dy);
    if(len<48)return;
    int speed=(g->mode==CRUISE?33:g->mode==ACE?60:43)+g->stage*4;
    dx=dx*speed/len;dy=dy*speed/len;
    fire(g,x,y,dx,dy);
    if(spread){
        fire(g,x,y,dx+dy/3,dy-dx/3);
        fire(g,x,y,dx-dy/3,dy+dx/3);
    }
}
static void enemies(Game *g){
    for(int i=0;i<FOES;i++){
        Enemy *e=g->enemy+i;
        if(!e->hp)continue;
        int t=e->age++,speed=g->stage*2;
        int x=e->x>>4,y=e->y>>4;
        if(e->flash)e->flash--;
        switch(e->type){
        case 0:
            speed+=44;e->y=e->base*FP+wave(t>>1)*10;
            if(t==34&&g->mode==ACE)aimed(g,x,y,0);
            break;
        case 1:
            speed+=t<35||t>104?52:8;
            e->y=e->base*FP+wave(t)*7;
            if(t==32||(t==86&&g->mode!=CRUISE))aimed(g,x,y,0);
            break;
        case 2:
            speed+=54;
            if(x>g->x+45)e->y+=clamp(g->y-y,-19,19);
            break;
        case 4:
            speed+=t<58?24:64;
            e->y=e->base*FP+wave(t>>1)*6;
            if(t==55)fire(g,x-9,y,-57,0);
            break;
        case 5:
            speed+=50;
            e->y=e->base*FP+wave((t>>1)+e->base)*8;
            break;
        case 6:
            speed+=36;
            if(t==37||t==84){
                fire(g,x,y,-25,e->base<100?35:-35);
                if(g->mode!=CRUISE)fire(g,x,y,-40,e->base<100?25:-25);
            }
            break;
        case 7:
            speed+=49;
            e->y=114*FP+wave(t>>1)*(e->base>114?32:-32);
            break;
        default:
            speed+=26;e->y=e->base*FP+wave(t>>1)*9;
            if(t==40||t==105)aimed(g,x,y,g->mode!=CRUISE);
        }
        e->x-=speed;
        if(e->x<-12*FP){e->hp=0;continue;}
        if(absval((e->x>>4)-g->x)<13&&absval((e->y>>4)-g->y)<11&&!g->invuln){
            e->hp=0;hurt(g);
            if(!g->hp)return;
        }
    }
}

static void boss(Game *g){
    if(!g->boss){
        empty(g);cue(g,ALERT);
        g->bx=370;g->by=114;
    }
    if(g->boss<60000)g->boss++;
    if(g->boss<=ARRIVAL){
        g->bx=370-g->boss;return;
    }
    int t=g->boss-ARRIVAL;
    int rage=g->hull<=g->armor/2;
    int x=249+(wave(t>>2)>>1),y=114+(wave(t>>1)*3>>1);
    int period=g->mode==CRUISE?90:g->mode==ACE?54:72;
    if(rage)period-=12;
    g->charge=0;g->dive=0;
    switch(g->stage){
    case 0:{
        int phase=t%252;
        if(phase<120&&phase%period==1)aimed(g,x-10,y,g->mode!=CRUISE||rage);
        if(phase>=120&&phase<168){
            g->charge=1;
            if(phase==120)cue(g,ALERT);
        }
        if(phase>=168){
            int travel=42-absval(phase-210);
            x-=travel*4;g->dive=1;
        }
        if(phase>=120)y=114+wave((t-phase+120)>>1);
        break;
    }
    case 1:
        y=114+wave(t>>2);
        if(t%period==1){
            aimed(g,x-12,y-34,rage);
            aimed(g,x-12,y+34,0);
        }
        if(t%128==60||t%128==83)spawn(g,2,t%128==60?54:172);
        break;
    case 2:{
        int phase=t%204;
        if(phase<90&&phase%period==0)aimed(g,x-8,y,1);
        if(phase>=90){
            y=114+wave((t-phase+90)>>1);
            if(phase<126){
                g->charge=1;
                if(phase==90)cue(g,ALERT);
            }else if(phase<178&&phase%9==0){
                fire(g,x-15,y-28,-82,0);fire(g,x-15,y+28,-82,0);
                if(rage)fire(g,x-15,y,-78,0);
            }
        }
        break;
    }
    default:{
        int phase=t%240;
        x=243+wave(t>>2);y=114+wave(t>>1);
        if(phase<140&&phase%(period>>1)==0){
            int bias=wave(t>>1);
            for(int i=-2;i<=2;i++)fire(g,x-14,y,-44,bias+i*16);
        }
        if(phase==152||phase==210)aimed(g,x-4,y,1);
        if(rage&&phase==193)spawn(g,1,y>114?54:174);
        break;
    }
    }
    g->bx=x;g->by=y;
    int dx=g->x-x,dy=absval(g->y-y);
    if((dx>=-24&&dx<=50&&dy<17)||(dx>=-16&&dx<=34&&dy<42))hurt(g);
}
static void projectiles(Game *g){
    for(int i=0;i<RAYS;i++){
        Shot *p=g->ray+i;
        if(!p->active)continue;
        p->x+=p->dx;p->y+=p->dy;
        int x=p->x>>4,y=p->y>>4;
        if(x>=330||y<26||y>205){p->active=0;continue;}
        if(g->boss>ARRIVAL&&absval(x-g->bx)<22&&absval(y-g->by)<21){
            g->hull=g->hull>p->active?g->hull-p->active:0;
            p->active=0;g->flash=4;cue(g,PING);
            continue;
        }
        for(int j=0;j<FOES;j++){
            Enemy *e=g->enemy+j;
            if(!e->hp||absval((e->x>>4)-x)>15||absval((e->y>>4)-y)>11)continue;
            if(e->hp<=p->active)scrap(g,e);
            else{e->hp-=p->active;e->flash=5;cue(g,PING);}
            p->active=0;break;
        }
    }
    for(int i=0;i<ORBS;i++){
        Shot *s=g->orb+i;
        if(!s->active)continue;
        s->x+=s->dx;s->y+=s->dy;
        int x=s->x>>4,y=s->y>>4;
        if(x<-4||x>328||y<26||y>207){s->active=0;continue;}
        int dx=absval(g->x-x),dy=absval(g->y-y);
        if(dx<8&&dy<6){
            s->active=0;hurt(g);
        }else if(!s->grazed&&dx<18&&dy<15&&!g->invuln){
            s->grazed=1;fill(g,6);score(g,50);
        }
    }
}
/* Demo steers through the same input path including the pulse edge. */
static int auto_pad(Game *g){
    int goal=114,near=400,pad=A;
    if(g->boss){
        goal=g->by;pad=B;
    }
    for(int i=0;i<FOES;i++){
        Enemy *e=g->enemy+i;
        if(!e->hp)continue;
        int x=e->x>>4;
        if(x>g->x&&x<near){
            goal=e->y>>4;near=x;pad=A;
        }
    }
    for(int i=0;i<ITEMS;i++){
        Pickup *p=g->item+i;
        if(p->type&&p->x<144&&p->x>g->x-32){
            goal=p->y;break;
        }
    }
    if(g->pod_x>0&&g->pod_x<186){pad=A;goal=g->pod_y;}
    if(!g->invuln){
        int danger=0;
        for(int i=0;i<ORBS;i++){
            Shot *p=g->orb+i;if(!p->active)continue;
            int x=(p->x>>4)-g->x,y=((p->y+p->dy*4)>>4)-g->y;
            if(x>-7&&x<42&&absval(y)<15){
                goal=g->y+(g->y>176||(g->y>52&&y>0)?-18:18);
                pad=A;danger=1;
            }
        }
        if(g->energy==MAX_ENERGY&&(danger||(g->boss>ARRIVAL&&g->hull>20)))pad|=C;
    }
    if(goal>g->y+2)pad|=DOWN;
    if(goal<g->y-2)pad|=UP;
    return pad;
}
static void play(Game *g,int pad,int edge){
    fade(g);
    if(g->demo){pad=auto_pad(g);edge=pad&C;}
    pilot(g,pad,edge);
    if(g->clock<g->distance){formation(g);g->clock++;}
    else{
        boss(g);
        if(!g->hp)return;
        if(g->clock<60000)g->clock++;
    }
    enemies(g);
    if(!g->hp)return;
    collect(g);projectiles(g);
    if(!g->hull&&g->hp){
        empty(g);change(g,CLEAR);cue(g,BREAK);
        g->pulse=0;g->invuln=0;g->charge=0;
        score(g,5000+500*g->hp);
        g->bank=1;g->focus=0;
    }
}
static void title(Game *g){g->demo=0;change(g,TITLE);}
void game_step(Game *g,u8 pad){
    int edge=pad&~g->previous;
    g->previous=pad;g->sound=QUIET;
    if(g->state!=PAUSE)g->frame++;
    if(g->age<60000)g->age++;
    if(g->demo&&edge){title(g);return;}
    switch(g->state){
    case TITLE:
        if(edge&(LEFT|RIGHT)){
            g->mode=(g->mode+((edge&RIGHT)?1:MODES-1))%MODES;
            g->age=0;cue(g,PING);
        }
        if(edge&START)new_game(g,0);
        else if(edge&DOWN)change(g,CHECK);
        else if(edge&A)change(g,GUIDE);
        else if(edge&C)change(g,JUKE);
        else if((edge&B)||g->age>1200)new_game(g,1);
        break;
    case CHECK:
        if(edge&START)title(g);
        break;
    case GUIDE:
        if(edge&START)new_game(g,0);
        else if(edge)title(g);
        break;
    case JUKE:
        if(edge&(LEFT|RIGHT))g->track=(g->track+((edge&RIGHT)?1:TRACKS-1))%TRACKS;
        if(edge&A)cue(g,TAKE);
        if(edge&B)cue(g,PULSE);
        if(edge&C)g->mute^=1;
        if(edge&START)title(g);
        break;
    case PLAY:
        if(edge&START)change(g,PAUSE);
        else play(g,pad,edge);
        break;
    case PAUSE:
        if(edge&C)g->mute^=1;
        if(edge&A)title(g);
        else if(edge&START)change(g,PLAY);
        break;
    case DOWNED:
        fade(g);
        if(!g->credits&&g->age>60)change(g,OVER);
        else if(g->credits&&((edge&START&&g->age>25)||(g->demo&&g->age>65))){
            g->credits--;g->used++;
            g->hp=max_hp(g);g->invuln=145;g->energy=MAX_ENERGY;
            g->x=50;g->y=114;g->drones=1;purge(g);
            change(g,PLAY);cue(g,LIFT);
        }else if(g->age>660||(edge&A&&g->age>60))change(g,OVER);
        break;
    case CLEAR:
        fade(g);
        if(g->age<80){
            if(!(g->age&3)){
                pop(g,g->bx+wave(g->age*3),g->by+wave(g->age*7));
                cue(g,SCRAP);
            }
        }else if(g->age==80)cue(g,VICTORY);
        if(g->age>99&&g->x<362)g->x+=5;
        if(g->age>268||((edge&START)&&g->age>110)){
            if(g->stage==STAGES-1)change(g,ENDING);
            else{
                g->stage++;
                if(g->hp<max_hp(g))g->hp++;
                fill(g,32);launch(g);
            }
        }
        break;
    case OVER:case ENDING:
        if((edge&START)||(g->demo&&g->age>360))title(g);
        break;
    }
}
