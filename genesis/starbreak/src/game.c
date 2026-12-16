#include "game.h"

/* 1-6: crystals, 7: two-hit steel, 8: a star to recover. */
static const char levels[STAGES][ROWS][COLS+1]={
 {
  "............",
  "..111..111..",
  ".1122112211.",
  "128322223821",
  ".2233333322.",
  "..33444433..",
  "...481184...",
  "....1551....",
  "............",
  "............",
 },{
  "..54....45..",
  ".5814..4185.",
  ".5441771445.",
  "..51688615..",
  "...167761...",
  "..166..661..",
  ".116....611.",
  "188......881",
  "............",
  "............",
 },{
  "116..33..611",
  "187..88..781",
  "167447744761",
  ".6644114466.",
  "..41166114..",
  "...176671...",
  "..176..671..",
  ".186....681.",
  ".66......66.",
  "............",
 },{
  "....5445....",
  "..55488455..",
  ".5441771445.",
  "548177771845",
  ".4452222544.",
  "..55288255..",
  ".7..5225..7.",
  "787..55..787",
  ".7........7.",
  "............",
 },{
  ".3..2772..3.",
  "338728827833",
  "327772277723",
  ".2555225552.",
  ".8585775858.",
  ".7577887757.",
  "..7.7227.7..",
  "..2.3553.2..",
  ".72.7..7.27.",
  "38..3..3..83",
 }
};
static int clip(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static int absolute(int n){return n<0?-n:n;}
static void change(Game *g,int state){g->state=state;g->age=0;}
static void sound(Game *g,int event){if(g->sound<event)g->sound=event;}
static void points(Game *g,int n){
    g->score+=n;
    if(g->score>999999)g->score=999999;
    if(!g->demo && g->best[g->rush]<g->score)g->best[g->rush]=g->score;
}
static void burst(Game *g,int x,int y,int type){
    Burst *b=&g->bursts[g->burst_index++];
    if(g->burst_index==5)g->burst_index=0;
    b->x=x;b->y=y;b->age=12;b->kind=type;
}
void aim_velocity(int a,int stage,s16 *dx,s16 *dy){
    static const s16 horizontal[]={0,31,58,83,108,132,151};
    static const s16 vertical[]={184,181,175,164,149,128,105};
    int i=absolute(a);
    int x=horizontal[i]+i*stage;
    *dx=a<0?-x:x;
    *dy=-(vertical[i]+5*stage);
}
static void serve(Game *g){
    g->bat=160*FP;g->speed=0;g->chain=0;
    g->wide=0;g->fire=0;g->catch_time=0;
    g->aim=(g->stage&1)?2:-2;
    for(int i=0;i<3;i++){
        g->balls[i].active=0;
        g->drops[i].type=0;
    }
    for(int i=0;i<5;i++)g->bursts[i].age=0;
    Ball *b=&g->balls[0];
    b->active=b->held=1;
    b->x=g->bat;b->y=(BAT_Y-4)*FP;
    b->vx=b->vy=0;
    change(g,SERVE);
}
static void stage(Game *g,int n){
    g->boss=0;g->flash=0;
    g->stage=n;g->stars=0;g->round_hits=0;
    for(int y=0;y<ROWS;y++)for(int x=0;x<COLS;x++){
        int v=levels[n][y][x]-'0';
        g->bricks[COLS*y+x]=v<0?0:v;
        if(v==GOLD)g->stars++;
    }
    serve(g);
}
void game_init(Game *g){
    u8 *bytes=(u8 *)g;
    for(unsigned i=0;i<sizeof(*g);i++)bytes[i]=0;
    g->hz=60;
}
static void drop_item(Game *g,int x,int y){
    static const u8 items[]={WIDE,MULTI,FIRE,MULTI,WIDE,FIRE,MULTI,FIRE};
    for(int i=0;i<3;i++)if(!g->drops[i].type){
        Drop *d=&g->drops[i];
        d->type=items[((g->round_hits>>2)+g->stage)&7];
        d->x=x;d->y=y*FP;
        break;
    }
}
static void hit(Game *g,int n,int kind){
    int x=(n%COLS)*24+28,y=TOP+(n/COLS)*8+4;
    g->dirty[g->dirty_count++]=n;
    if(kind==STEEL && !g->fire){
        g->bricks[n]=BLUE;
        points(g,25);
        sound(g,HIT);
    }else{
        g->bricks[n]=0;
        g->round_hits++;
        if(g->chain<9)g->chain++;
        if(g->chain>g->best_chain)g->best_chain=g->chain;
        if(kind==GOLD){
            g->stars--;
            points(g,500+50*g->chain);
            sound(g,STAR);
        }else{
            points(g,50*g->chain);
            sound(g,HIT);
        }
        if((g->round_hits&3)==3)drop_item(g,x,y);
    }
    burst(g,x,y,kind);
}
static void pickup(Game *g,int item){
    if(item==WIDE)g->wide=10*g->hz;
    if(item==FIRE)g->fire=6*g->hz;
    if(item==MULTI){
        for(int i=0;i<3;i++)if(!g->balls[i].active){
            Ball *b=&g->balls[i];
            b->active=1;b->held=0;
            b->x=g->bat;b->y=(BAT_Y-5)*FP;
            aim_velocity(i==1?-4:4,g->stage,&b->vx,&b->vy);
        }
    }
    points(g,250);
    sound(g,POWER);
}
static void move_bat(Game *g,int pad){
    int dir=!!(pad&RIGHT)-!!(pad&LEFT);
    int bound=(g->wide?52:40)*FP;
    int v=g->speed;
    if(dir){
        if(v*dir<0)v=0;
        v=clip(v+dir*55,-320,320);
    }else{
        v=v>75?v-75:v< -75?v+75:0;
    }
    g->bat=clip(g->bat+v,bound,320*FP-bound);
    g->speed=v;
}
static void move_drops(Game *g){
    for(int i=0;i<3;i++){
        Drop *d=&g->drops[i];
        if(!d->type)continue;
        d->y+=92;
        int y=d->y/FP;
        if(y>=BAT_Y-6 && y<=BAT_Y+12 && absolute(d->x-g->bat/FP)<(g->wide?42:30)){
            pickup(g,d->type);
            d->type=0;
        }else if(y>=230)d->type=0;
    }
}
/* Each half-step is shorter than the radius. Test the leading edges
   against at most four blocks. Resolve the approach axis, not the center. */
static void collide(Game *g,Ball *b,int ox,int oy){
    int x=b->x/FP,y=b->y/FP;
    if(y+3<TOP || y-3>=TOP+ROWS*8)return;
    int left=(x-3-16)/24;
    int right=(x+3-16)/24;
    int top=clip((y-3-TOP)>>3,0,ROWS-1);
    int bottom=clip((y+3-TOP)>>3,0,ROWS-1);
    for(int row=top;row<=bottom;row++)for(int col=left;col<=right;col++){
        int n=row*COLS+col,kind=g->bricks[n];
        if(!kind)continue;
        int bx=col*24+16,by=TOP+row*8;
        hit(g,n,kind);
        if(g->fire)return;
        if(oy+3<by || oy-3>=by+8){
            b->y=(b->vy>0?by-4:by+11)*FP;
            b->vy=-b->vy;
        }else if(ox+3<bx || ox-3>=bx+24){
            b->x=(b->vx>0?bx-4:bx+27)*FP;
            b->vx=-b->vx;
        }else{
            b->vy=-b->vy;
        }
        return;
    }
}
int crown_y(const Game *g){
    int wave=(g->frame>>1)&63;
    if(wave>31)wave=63-wave;
    return 64+wave/2;
}
static void awaken(Game *g){
    for(int i=0;i<COUNT;i++)g->bricks[i]=0;
    g->boss=1;g->stars=5;g->flash=0;
    g->crown_x=160*FP;g->crown_v=50;
    serve(g);
}
static void move_crown(Game *g){
    if(g->flash)g->flash--;
    g->crown_x+=g->crown_v;
    if(g->crown_x<68*FP || g->crown_x>252*FP){
        g->crown_x=clip(g->crown_x,68*FP,252*FP);
        g->crown_v=-g->crown_v;
    }
}
static void crown_hit(Game *g,Ball *b){
    int x=b->x/FP,y=b->y/FP;
    int dx=x-g->crown_x/FP,dy=y-crown_y(g);
    if(g->flash || absolute(dx)>46 || absolute(dy)>(absolute(dx)<17?22:14))return;
    /* A hit anywhere on a wing damages the boss. Direct hits to the
       central jewel also award precision points. */
    points(g,absolute(dx)<12?2000:1000);
    sound(g,STAR);
    g->stars--;g->flash=18;
    g->crown_v=g->crown_v<0?60+8*(5-g->stars):-60-8*(5-g->stars);
    if(g->stars==3||g->stars==1){
        Drop *d=&g->drops[0];
        d->x=x;d->y=y*FP;d->type=g->stars==3?WIDE:MULTI;
    }
    burst(g,x,y,GOLD);
    burst(g,x-8,y-5,PINK);
    burst(g,x+9,y-2,ICE);
    if(!g->stars){
        burst(g,x-16,y+6,GOLD);
        burst(g,x+16,y+6,GOLD);
    }
    b->vy=absolute(b->vy);
    b->y=(crown_y(g)+24)*FP;
}
static void advance(Game *g,Ball *b,int pad,int *held){
    for(int sub=0;sub<2;sub++){
        int ox=b->x/FP,oy=b->y/FP;
        b->x+=sub?b->vx-b->vx/2:b->vx/2;
        b->y+=sub?b->vy-b->vy/2:b->vy/2;
        if(b->x<20*FP || b->x>300*FP){
            b->x=clip(b->x,20*FP,300*FP);b->vx=-b->vx;
            sound(g,BOUNCE);
        }
        if(b->y<28*FP){
            b->y=28*FP;b->vy=-b->vy;
            sound(g,BOUNCE);
        }
        if(g->boss)crown_hit(g,b);
        else collide(g,b,ox,oy);
        if(!g->stars)return;
        if(b->vy>0 && oy<BAT_Y-4 && b->y>=(BAT_Y-4)*FP){
            int delta=(b->x-g->bat)/FP;
            if(absolute(delta)<=(g->wide?39:27)){
                g->chain=0;
                b->y=(BAT_Y-4)*FP;
                if((pad&B)&&!*held){
                    b->held=1;*held=1;g->catch_time=0;
                    g->aim=b->vx<0?-2:2;
                    b->x=g->bat;
                    sound(g,CATCH);
                    return;
                }
                int angle=clip(delta/(g->wide?6:4)+g->speed/160,-6,6);
                if(!angle)angle=b->vx<0?-1:1;
                aim_velocity(angle,g->stage,&b->vx,&b->vy);
                sound(g,PADDLE);
            }
        }
        if(b->y>=229*FP){b->active=0;return;}
    }
}
static void action(Game *g,int pad,int press){
    if(g->boss)move_crown(g);
    move_bat(g,pad);
    move_drops(g);
    int held=0,alive=0;
    for(int i=0;i<3;i++)if(g->balls[i].active && g->balls[i].held)held=1;
    for(int i=0;i<3;i++){
        Ball *b=&g->balls[i];
        if(!b->active)continue;
        if(b->held){
            b->x=g->bat;
            g->aim=clip(g->aim+!!(press&DOWN)-!!(press&UP),-6,6);
            int release=(press&(A|C)) || (!(pad&B)&&g->state==PLAY);
            if(g->state==SERVE && (pad&B))g->catch_time=1;
            if(g->state==SERVE && !(pad&B)&&g->catch_time)release=1;
            if(release){
                aim_velocity(g->aim,g->stage,&b->vx,&b->vy);
                b->held=0;held=0;
                if(g->state==SERVE)change(g,PLAY);
                sound(g,LAUNCH);
            }
        }else advance(g,b,pad,&held);
        if(b->active)alive++;
        if(!g->stars){
            points(g,1000+(g->rush?0:250*g->lives));
            if(g->rush && g->boss)points(g,50*g->seconds);
            change(g,CLEAR);sound(g,SUCCESS);
            return;
        }
    }
    if(!alive){
        if(g->rush)g->seconds=g->seconds>3?g->seconds-3:0;
        else g->lives--;
        if(g->rush && !g->seconds)g->timeout=1;
        change(g,g->lives && !g->timeout?LOST:OVER);
        sound(g,DEATH);
    }
    if(g->wide)g->wide--;
    if(g->fire)g->fire--;
    for(int i=0;i<5;i++)if(g->bursts[i].age)g->bursts[i].age--;
}
static int demo_input(const Game *g){
    if(g->state==TITLE || g->state==CLEAR)return (g->previous&START)?0:START;
    if(g->state==LOST)return 0;
    int x=g->bat/FP,y=-1;
    for(int i=0;i<3;i++)if(g->balls[i].active && g->balls[i].held){
        if(g->boss){
            int target=(g->crown_x+g->crown_v*32)/FP;
            if(target>252)target=504-target;
            if(target<68)target=136-target;
            if(g->aim)return B|((g->previous&(UP|DOWN))?0:g->aim<0?DOWN:UP);
            if(absolute(target-x)>8)return B|(x<target?RIGHT:LEFT);
            return A;
        }
        /* Carry the ball directly below the lowest remaining star,
           approach the paddle target from rest and serve vertically. */
        for(int n=COUNT-1;n>=0;n--)if(g->bricks[n]==GOLD){
            int target=28+24*(n%COLS);
            target=target<40?40:target>280?280:target;
            if(g->aim)return B|((g->previous&(UP|DOWN))?0:g->aim<0?DOWN:UP);
            if(absolute(target-x)>2)return B|(x<target?RIGHT:LEFT);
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

static void begin(Game *g,int demonstration){
    g->demo=demonstration;g->wait_release=demonstration;
    g->lives=4;g->score=0;g->best_chain=0;
    g->seconds=120;g->subsec=0;g->timeout=0;
    stage(g,0);sound(g,NEWGAME);
}
void game_step(Game *g,u8 pad){
    if(g->demo){
        if(!pad)g->wait_release=0;
        if(g->wait_release)pad=0;
        if(pad || (g->state==WIN && g->age>=180) || g->state==OVER){
            g->demo=0;g->previous=pad;g->dirty_count=0;g->sound=0;
            change(g,TITLE);
            if(pad&START)begin(g,0);
            return;
        }
        pad=demo_input(g);
    }
    int press=pad&~g->previous,released=g->previous&~pad;
    g->previous=pad;g->age++;g->sound=0;g->dirty_count=0;
    if(g->state!=PAUSE)g->frame++;
    switch(g->state){
    case TITLE:
        if(press&C)g->mute^=1;
        if(press&(LEFT|RIGHT)){g->rush^=1;g->age=0;sound(g,CATCH);}
        if(press&START)begin(g,0);
        else if(press&A)change(g,GUIDE);
        else if(press&DOWN){g->track=0;change(g,BENCH);}
        else if((press&B)||(!pad && g->age>=30*g->hz))begin(g,1);
        break;
    case BENCH:
        if(press&LEFT)g->track=g->track==0?7:g->track-1;
        if(press&RIGHT)g->track=g->track==7?0:g->track+1;
        if(press&A)sound(g,POWER);
        if(press&B)sound(g,STAR);
        if(press&C)g->mute^=1;
        if(released&START)change(g,TITLE);
        break;
    case GUIDE:
        if(press&START)begin(g,0);
        else if(press&(A|B|C))change(g,TITLE);
        break;
    case SERVE:case PLAY:
        if(press&START){
            g->paused_from=g->state;change(g,PAUSE);
        }else if(g->rush && ++g->subsec>=g->hz){
            g->subsec=0;
            if(!--g->seconds){g->timeout=1;change(g,OVER);sound(g,DEATH);}
            else action(g,pad,press);
        }else action(g,pad,press);
        break;
    case PAUSE:
        if(press&C)g->mute^=1;
        if((pad&(A|B))==(A|B))change(g,TITLE);
        else if(press&START)change(g,g->paused_from);
        break;
    case LOST:
        if(g->age>=65 || (g->age>15 && (press&(A|C))))serve(g);
        break;
    case CLEAR:
        for(int i=0;i<5;i++)if(g->bursts[i].age)g->bursts[i].age--;
        if(g->age>=150 || (g->age>24 && (press&(START|A|C)))){
            if(g->boss)change(g,WIN);
            else {
                if(g->rush)g->seconds+=20;
                else if(g->lives<6)g->lives++;
                if(g->stage==STAGES-1)awaken(g);
                else stage(g,g->stage+1);
            }
        }
        break;
    case OVER:case WIN:
        if(g->age>20 && (press&START))change(g,TITLE);
        break;
    }
}
