#include "game.h"
#include <assert.h>
#include <stdio.h>
static void press(Game *g,u8 key){game_step(g,key);game_step(g,0);}
static void setup(Game *g,int mode,int level){
    game_init(g);g->mode=mode;g->taught=1;
    press(g,START);assert(g->state==INTRO);g->stage=level;
    press(g,START);assert(g->state==BRIEF);
    press(g,START);assert(g->state==BRIEF&&!speaking(g));
    press(g,START);assert(g->state==DOCK&&g->dock==0);
}
static void land(Game *g,int pad,int offset,int speed,int angle){
    const Pad *p=region(g->stage)->pads+pad;
    g->state=FLIGHT;g->dock=3;
    g->x=(p->x+offset)*256;g->y=(p->y-10)*256-1;
    g->vx=0;g->vy=speed;g->angle=angle;g->previous=0;
    game_step(g,0);
}
static void skip(Game *g,int n){for(int t=0;t<n;t++)game_step(g,0);}
static void menu_test(void){
    static const int destinations[]={INTRO,HELP,INTRO,JUKE,MUSEUM,CHECK};
    Game g;
    for(int i=0;i<6;i++){
        game_init(&g);
        for(int j=0;j<i;j++)press(&g,DOWN);
        assert(g.cursor==i);
        press(&g,i%2?A:START);
        assert(g.state==destinations[i]&&g.demo==(i==2?FULL_DEMO:PLAYING));
    }
    game_init(&g);
    press(&g,LEFT);assert(g.mode==CADET);
    press(&g,LEFT);assert(g.mode==VETERAN);
    press(&g,RIGHT);assert(g.mode==CADET);
    press(&g,UP);assert(g.cursor==5);
    press(&g,RIGHT);assert(g.cursor==1&&g.mode==CADET);
    press(&g,LEFT);assert(g.cursor==5&&g.mode==CADET);
    press(&g,B);assert(!g.cursor&&!g.demo);
    for(int i=0;i<45;i++)game_step(&g,DOWN);
    assert(g.cursor==1);
    game_step(&g,0);press(&g,UP);assert(!g.cursor);
    setup(&g,PILOT,0);
    press(&g,START);press(&g,C);assert(g.controls_open&&g.resume==DOCK);
    press(&g,B);assert(!g.controls_open&&g.state==PAUSE);
    press(&g,UP);assert(g.cursor==3);
    press(&g,DOWN);assert(!g.cursor);
    press(&g,LEFT);assert(!g.mute&&g.mix==3);
    press(&g,DOWN);press(&g,DOWN);assert(g.cursor==2);
    for(int n=2;n>=0;n--){press(&g,LEFT);assert((g.mute?0:g.mix)==n);}
    press(&g,LEFT);assert(g.mute);
    for(int n=1;n<=4;n++){press(&g,RIGHT);assert(!g.mute&&g.mix==n);}
    press(&g,RIGHT);assert(g.mix==4);
    press(&g,START);assert(g.state==DOCK);
    g.state=LOST;
    press(&g,RIGHT);press(&g,START);assert(g.state==TITLE);
    puts("All title choices, held arrows, wrapping, difficulty, pause and retry menus passed");
}
static void flight_test(void){
    Game g;
    setup(&g,PILOT,0);
    for(int i=0;i<18;i++)game_step(&g,A);
    assert(g.state==FLIGHT&&g.vy<0&&g.fuel<max_fuel(&g));
    int h=g.y;
    for(int i=0;i<30;i++)game_step(&g,B);
    assert(g.vy==0&&g.y<h);
    for(int i=0;i<30;i++)game_step(&g,B|RIGHT);
    assert(g.vx>0&&g.angle>0);
    int x=g.x,clock=g.clock,f=g.fuel;
    press(&g,START);skip(&g,73);
    assert(g.state==PAUSE&&clock==g.clock&&f==g.fuel&&x==g.x);
    press(&g,DOWN);press(&g,C);assert(g.controls_open&&g.resume==FLIGHT);
    press(&g,DOWN);skip(&g,300);press(&g,C);
    assert(g.cursor==1&&!g.controls_open&&g.state==PAUSE&&clock==g.clock&&f==g.fuel&&x==g.x);
    press(&g,START);assert(g.book);press(&g,LEFT);assert(g.page==7);
    press(&g,B);press(&g,DOWN);for(int n=0;n<3;n++)press(&g,LEFT);assert(g.mute);press(&g,B);
    assert(g.state==FLIGHT&&g.clock!=clock);
    g.x=region(0)->star[0]*256;g.y=region(0)->star[1]*256;
    game_step(&g,B);assert(g.lights==1&&g.sound==CHIME);
    press(&g,START);press(&g,DOWN);game_step(&g,START);assert(g.sound==CHIME);game_step(&g,0);press(&g,B);press(&g,DOWN);press(&g,DOWN);
    press(&g,A);assert(g.state==TITLE&&g.mute);
}
static void campaign(int quota){
    Game g;
    setup(&g,PILOT,0);
    for(int n=0;n<8;n++){
        assert(g.stage==n);
        land(&g,1,0,70,0);assert(g.state==BOARD&&g.aboard==1&&g.perfect);
        skip(&g,360);press(&g,START);assert(g.state==DOCK);
        if(n<quota){
            land(&g,2,0,135,0);assert(g.aboard==3&&!g.perfect);
            skip(&g,360);press(&g,START);
        }
        land(&g,0,0,80,0);
        if(n<quota&&n<7)assert(g.state==REPORT);
        else{assert(g.state==BASE);skip(&g,360);if(g.aboard!=3)press(&g,DOWN);press(&g,START);}
        if(n<7){assert(g.state==REPORT);skip(&g,360);press(&g,START);skip(&g,360);press(&g,START);}
    }
    assert(g.state==ESCAPE&&g.crew==8+quota&&g.best[PILOT]==g.score);
    assert(g.manifest==(0x5555|((1u<<(2*quota))-1)));
    press(&g,START);assert(g.state==ENDING);
    press(&g,START);assert(g.state==CREDITS);press(&g,START);assert(g.state==TITLE);
}
/* Independent feedback controller for regression flights, including the
   reverse Cinder Vein route. This is deliberately confined to host tests. */
static int mag(int n){return n<0?-n:n;}
static int clamp(int n,int a,int b){return n<a?a:n>b?b:n;}
static int reference_input(const Game *g){
    const Map *m=region(g->stage);
    int target=!(g->aboard&1)?1:!(g->aboard&2)?2:0;
    int x=g->x>>8,y=g->y>>8;
    int dist=m->pads[target].x-x;
    int dir=dist>0?RIGHT:LEFT;
    if(g->state==DOCK)return A;
    if(mag(dist)<12)return C;
    int machines=clocked_out(g)?0:m->count;
    int h=0;
    for(int v=-10;v<=10;v+=10){
        int j=clamp(x+v+(dist>0?9:-9),1,510);
        h+=(m->roof[j]+m->floor[j])>>1;
    }
    h=h/3;
    for(int i=0;i<machines;i++){
        int delta=g->hx[i]-x;
        if(mag(delta)>43)continue;
        int kind=m->hazard[i].type;
        if(kind==1)h=clamp(h,0,m->floor[g->hx[i]]-48);
        if(kind==2)h=clamp(h,m->roof[g->hx[i]]+59,190);
        if(kind==2&&mag(delta)>=23&&mag(delta)<34&&((dist>0)==(delta>0))&&y<m->roof[g->hx[i]]+53) return C;
        if(kind==4){
            h=clamp(h,m->roof[g->hx[i]]+39,190);
            if(g->pour>=26&&g->pour<156&&mag(delta)>25&&((dist>0)==(delta>0)))return B;
        }
        if(kind==3&&mag(delta)>20&&mag(delta)<43&&((dist>0)==(delta>0))){
            int phase=(g->clock+i*49+g->stage*17)%184;
            if(phase<101)return B;
        }
    }
    int sign=dist>0?1:-1;
    int high=28,low=198;
    for(int n=-4;n<=39;n+=7){
        int j=clamp(x+sign*n,0,511);
        if(low>m->floor[j]-23)low=m->floor[j]-23;
        if(high<m->roof[j]+22)high=m->roof[j]+22;
    }
    for(int i=0;i<machines;i++){
        int ahead=(g->hx[i]-x)*sign;
        if(ahead>=-14&&ahead<=38&&m->hazard[i].type==2){
            int clearance=m->roof[g->hx[i]]+54;
            if(high<clearance)high=clearance;
        }
    }
    if(!(g->lights&(1<<g->stage))&&sign>0){
        int ahead=m->star[0]-x;
        if(ahead>=-6&&ahead<54)h=m->star[1];
    }
    h=clamp(h,high,low);
    if(y>h+5&&g->vy>-210)return A;
    if(y<h-5&&g->vy<210)return 0;
    return B|dir;
}
static void demo_holds(int mode,int hz){
    Game g;
    game_init(&g);g.mode=mode;g.hz=hz;
    press(&g,B);
    int t,held=0,shortest=60000,changes=0,landings=0;
    Game replay={0};
    for(t=0;t<30000&&g.demo;t++){
        int pad=g.demo_pad,flying=g.state==FLIGHT||g.state==DOCK;
        if(g.state==DOCK&&!g.age){
            /* Feed the same buttons into a player-controlled copy for the
               entire leg. The demo must reproduce its bank and path there. */
            replay=g;replay.demo=PLAYING;
        }
        game_step(&g,0);
        if(flying){
            game_step(&replay,g.demo_pad);
            assert(replay.angle==g.angle&&replay.x==g.x&&replay.y==g.y);
            assert(replay.vx==g.vx&&replay.vy==g.vy&&replay.fuel==g.fuel);
            assert(replay.state==g.state);
            if(g.state!=FLIGHT&&g.state!=DOCK)landings++;
        }
        if(g.approach&&g.state==FLIGHT){
            if(g.approach<=16)assert(g.demo_pad==(B|(g.last==2?LEFT:RIGHT)));
            else if(g.approach<=46)assert(g.demo_pad==B);
            else assert(g.demo_pad==C);
        }
        if(g.demo_pad!=pad){
            if(changes){
                /* Count releases, changes to the D-pad and chords too. */
                assert(held>=24);
                if(held<shortest)shortest=held;
            }
            changes++;
            held=0;
        }
        held++;
    }
    assert(landings==24&&changes>0&&changes<=168);
    assert(!g.demo&&g.state==TITLE&&g.crew==16&&!g.crashes&&!g.best[mode]&&g.lights==255&&g.perfects==16);
    printf("Mode %d %d Hz demo %d frames, %d changes, minimum %d ticks, %d crew, %d stars, %d soft landings\n",
           mode,hz,t,changes,shortest,g.crew,stars(&g),g.perfects);
}
static void practice(int mode){
    Game g;
    demo_holds(mode,50);
    demo_holds(mode,60);
    setup(&g,mode,0);
    for(int i=0;i<30000&&g.state!=CREDITS;i++){
        int key=0;
        if((g.state==BOARD||g.state==REPORT||g.state==BRIEF||g.state==BASE)&&g.age>=420)key=START;
        if(g.state==ESCAPE||g.state==ENDING)key=g.age>700?START:0;
        if(g.state==DOCK||g.state==FLIGHT){
            Game future=g;
            future.clock++;
            key=reference_input(&future);
        }
        game_step(&g,key);
    }
    assert(g.state==CREDITS&&g.crew==16&&!g.crashes&&g.lights==255&&g.bonus);
    assert(g.score==g.best[mode]);
    game_step(&g,0);press(&g,START);press(&g,C);press(&g,LEFT);assert(g.track==12);
}
static void approaches(void){
    int count=0;
    /* Start over each pixel of every pad at cruise speed in either
       direction or from rest. Hold C without steering until contact. */
    for(int mode=0;mode<MODES;mode++)for(int level=0;level<STAGES;level++){
        Game initial;setup(&initial,mode,level);
        for(int i=0;i<3;i++){
            const Pad *p=region(level)->pads+i;
            for(int off=-p->r;off<=p->r;off++)for(int dx=-1;dx<=1;dx++){
                Game g=initial;
                g.state=FLIGHT;g.dock=3;g.x=(p->x+off)*256;
                g.y=(p->y-10-45)*256;g.vx=dx*305;
                for(int j=0;j<200&&g.state==FLIGHT;j++)game_step(&g,C);
                assert(g.dock==i&&g.fuel==max_fuel(&g)&&!g.lock);
                if(i)assert(g.state==BOARD&&g.perfect&&g.score==1500u+800u*stars(&g));
                else assert(g.state==DOCK);
                count++;
            }
        }
    }
    Game g;setup(&g,PILOT,0);
    g.state=FLIGHT;g.dock=3;g.x=240*256;g.y=(163-10-92)*256;
    int t=0;
    while(g.state==FLIGHT&&t<300){game_step(&g,C);t++;}
    assert(g.state==BOARD&&g.perfect&&t==142);
    printf("%d C approaches from ALT 45 passed, ALT 92 centered in %d frames\n",count,t);
}
static void furnace(void){
    for(int mode=0;mode<MODES;mode++){
        Game g;setup(&g,mode,5);
        land(&g,1,0,60,0);skip(&g,360);press(&g,START);
        assert(g.state==DOCK&&g.pour==0);
        game_step(&g,A);game_step(&g,B);
        assert(g.pour==1);
        int cap=0;
        for(int i=0;i<240;i++){
            assert(g.state==FLIGHT);
            assert((g.extent[2]>0)==(g.pour>=96&&g.pour<156));
            if(g.extent[3]>cap)cap=g.extent[3];
            if(g.pour==128){
                Game test=g;test.x=307*256;test.y=120*256;game_step(&test,B);
                assert(test.state==CRASH&&test.reason==POUR);
                press(&g,START);skip(&g,180);assert(g.pour==128);press(&g,START);
            }
            if(g.pour==190){
                Game test=g;test.x=307*256;test.y=120*256;game_step(&test,B);
                assert(test.state==FLIGHT);
                test.y=94*256;game_step(&test,B);assert(test.state==CRASH&&test.reason==POUR);
            }
            game_step(&g,B);
        }
        assert(cap==(mode==CADET?21:mode==PILOT?25:31));
    }
    puts("Cinder Vein warning, stream, solid bucket, pause and mode clearances passed");
}
/* Fly both Cinder Vein routes from the briefing with controller input.
   Only the navigation copy changes targets. The live pilot has to clear
   the stream, collect the note and make both soft landings. */
static void beat_the_pour(int reverse){
    Game g;
    game_init(&g);g.taught=1;press(&g,START);g.stage=5;press(&g,START);
    skip(&g,180);
    int t=0,clearance=0;
    while(g.state!=REPORT&&t<1800){
        int key=g.state==BRIEF?START:g.state==BOARD?((g.age==119||g.age==121)?START:0):reference_input(&g);
        int x=g.x>>8;
        if(reverse&&g.state==FLIGHT){
            Game nav=g;
            if(!g.aboard&&x>=180){
                nav.aboard=1;
                key=x<330?(B|RIGHT):reference_input(&nav);
            }else if(g.aboard==2){
                nav.aboard=0;
                if(!g.lights){
                    if(x<=295&&!clearance)clearance=g.pour;
                    key=g.pour<53?(A|LEFT):g.pour<65?(C|LEFT):g.pour<91?0:g.vx?B:A;
                }else key=x>225?(B|LEFT):reference_input(&nav);
            }
        }
        game_step(&g,key);t++;
        assert(g.state!=CRASH);
    }
    assert(g.state==REPORT&&g.lights==32&&g.perfects==2&&g.crew==2);
    if(reverse)assert(t==1269&&g.score==7684&&g.stamp==1384&&clearance==94);
    else assert(t==1483&&g.score==6951&&g.stamp==651);
    printf("Cinder Vein, %s first, %d frames, %u points\n",reverse?"Wren":"Sol",t,g.score);
}
static void preset(void){
    Game g;
    game_init(&g);press(&g,UP);press(&g,C);
    assert(g.state==JUKE&&!g.secret&&!g.bonus);
    press(&g,C);assert(g.mute);
    const u8 code[]={A,B,A,C,A,B};
    for(int i=0;i<5;i++){game_step(&g,UP|code[i]);game_step(&g,UP);}
    game_step(&g,UP|C);game_step(&g,UP);assert(!g.bonus&&!g.secret&&g.mute);
    for(int i=0;i<6;i++){
        assert(!g.bonus);
        game_step(&g,UP|code[i]);game_step(&g,UP);
    }
    assert(g.bonus&&g.track==12&&!g.mute&&!g.lights&&!g.score&&!g.crew);
    press(&g,START);assert(g.state==TITLE);
    press(&g,C);press(&g,RIGHT);assert(!g.track);
    game_init(&g);assert(!g.bonus&&!g.track);
    puts("Radio preset restores only the song and survives menu changes");
}
static void opening(void){
    const u8 buttons[]={A,START};
    for(int hz=50;hz<=60;hz+=10){
        Game g;
        game_init(&g);g.hz=hz;game_step(&g,START);
        for(int t=0;t<21*hz;t++){
            assert(g.state==INTRO&&g.age==t);
            if(t>0)for(int i=0;i<2;i++){
                Game skip=g;
                if(skip.previous&buttons[i])continue;
                game_step(&skip,buttons[i]);
                assert(skip.state==SCHOOL&&!skip.stage);
                game_step(&skip,buttons[i]);
                assert(skip.state==SCHOOL&&skip.lesson==TRY_LIFT&&!skip.dock);
            }
            game_step(&g,0);
        }
        assert(g.state==SCHOOL&&!g.stage);
    }
    puts("21-second opening and both skip buttons passed on PAL and NTSC");
}
static void hold(Game *g,u8 pad,int ticks){
    while(ticks-->0)game_step(g,pad);
}
static void training(void){
    for(int hz=50;hz<=60;hz+=10)for(int mode=0;mode<MODES;mode++){
        Game g;
        game_init(&g);g.mode=mode;g.hz=hz;
        g.best[mode]=12345;g.mix=2;
        press(&g,START);hold(&g,A,3*hz);
        assert(g.state==SCHOOL&&g.lesson==TRY_LIFT&&!g.dock&&!g.taught);
        skip(&g,1);
        hold(&g,mode==CADET?UP:A,hz);
        assert(g.lesson==TRY_HOVER);
        int y=g.y;
        skip(&g,45*hz);assert(g.y==y&&g.lesson==TRY_HOVER);
        hold(&g,B,hz);assert(g.lesson==TRY_BANK&&!g.vy);
        hold(&g,RIGHT,hz);assert(g.lesson==TRY_LEVEL&&g.angle==24);
        skip(&g,hz);assert(g.lesson==TRY_CRUISE&&!g.angle);
        int x=g.x;
        hold(&g,RIGHT,hz);hold(&g,B,hz);assert(g.x==x);
        hold(&g,B|RIGHT,hz);
        assert(g.lesson==TRY_CRUISE&&g.angle==10&&g.vx==305&&!g.vy);
        hold(&g,DOWN,hz);assert(!g.controls_open&&g.lesson==TRY_CRUISE);
        Game saved=g;
        hold(&g,START,hz);assert(g.controls_open&&!g.cursor);
        hold(&g,RIGHT,45*hz);
        assert(g.controls_open&&g.frame==saved.frame&&g.age==saved.age);
        game_step(&g,START);
        assert(!g.controls_open&&g.lesson==TRY_CRUISE&&g.state==SCHOOL);
        assert(g.x==saved.x&&g.y==saved.y&&g.angle==saved.angle&&g.vx==saved.vx&&g.vy==saved.vy);
        y=g.y;hold(&g,B|RIGHT,4*hz);assert(g.lesson==TRY_BRAKE&&g.y==y);
        hold(&g,B,hz);assert(g.lesson==TRY_LAND&&!g.vx&&!g.angle);
        hold(&g,C|RIGHT,hz);assert(g.y==y);
        hold(&g,C,5*hz);
        assert(g.lesson==CLEARED&&g.dock==1&&!g.score&&!g.crew&&!g.aboard);
        assert(g.taught&&g.state==SCHOOL&&!g.crashes&&!g.lights&&!g.clock);
        press(&g,A);assert(g.lesson==TRY_LIFT&&!g.dock);
        press(&g,START);press(&g,DOWN);press(&g,START);
        assert(g.state==BRIEF&&!g.dock&&!g.stage&&g.fuel==max_fuel(&g));
        assert(g.best[mode]==12345&&g.mode==mode&&g.mix==2);
        press(&g,START);press(&g,START);press(&g,START);
        assert(g.state==PAUSE);press(&g,UP);press(&g,START);
        assert(g.state==TITLE);press(&g,START);press(&g,START);
        assert(g.state==BRIEF);
        game_init(&g);g.hz=hz;press(&g,DOWN);press(&g,START);
        press(&g,C);assert(g.state==SCHOOL&&g.from_guide);
        press(&g,START);assert(g.controls_open);
        press(&g,DOWN);press(&g,B);assert(g.state==SCHOOL&&!g.controls_open&&g.from_guide);
        press(&g,START);assert(!g.cursor);press(&g,DOWN);press(&g,A);assert(g.state==HELP);press(&g,B);assert(g.state==TITLE);
    }
    puts("Flight school exercises, held skip, unlimited reading time, skip and replay passed");
}
static void reading_time(void){
    for(int hz=50;hz<=60;hz+=10){
        for(int level=0;level<8;level++){
            for(int stop=1;stop<=2;stop++){
                Game g;setup(&g,PILOT,level);g.hz=hz;
                land(&g,stop,0,70,0);
                int timer=g.alarm,fuel=g.fuel,clock=g.clock;
                int syllables=0;
                for(int i=1;i<=hz*45;i++){
                    game_step(&g,C);
                    assert(g.state==BOARD&&g.alarm==timer&&g.clock==clock&&g.fuel==fuel);
                    if(i<2*hz)assert(!g.letters&&!g.chirp);
                    if(g.chirp){
                        assert((g.chirp-1)/8==level*2+stop);
                        syllables++;
                    }
                    if(i==2*hz+1){
                        Game fast=g;game_step(&fast,START);
                        assert(fast.state==BOARD&&!speaking(&fast));
                        game_step(&fast,START);assert(fast.state==BOARD);
                        game_step(&fast,0);game_step(&fast,START);assert(fast.state==DOCK);
                    }
                }
                assert(syllables>=3&&!speaking(&g));game_step(&g,A);assert(g.state==FLIGHT);
            }
            for(int side=0;side<2;side++){
                Game g;setup(&g,PILOT,level);g.hz=hz;
                g.x=(side?473:39)*256;g.y=103*256;g.dock=3;g.state=FLIGHT;
                for(int t=0;t<45;t++)game_step(&g,B|(side?RIGHT:LEFT));
                assert(g.state==FLIGHT&&(g.x>>8)==(side?484:28)&&g.vx<100);
                for(int t=0;t<240&&g.state==FLIGHT;t++)game_step(&g,C);
                assert(g.dock==(side?2:0)&&(g.state==BOARD||g.state==DOCK));
            }
        }
        Game g;setup(&g,PILOT,0);g.hz=hz;
        g.aboard=3;land(&g,0,0,70,0);
        int mica=0;
        for(int i=0;i<45*hz;i++){
            game_step(&g,C);assert(g.state==REPORT&&g.stage==0);
            if(g.chirp){assert(g.chirp<=8);mica++;}
        }
        assert(mica>2&&!speaking(&g));press(&g,START);assert(g.state==BRIEF&&g.stage==1);
        skip(&g,45*hz);assert(g.state==BRIEF);
        press(&g,START);assert(g.state==DOCK);
    }
    puts("45-second reading holds, 17 voices, fast reveal, return to H, rail stops and landings passed");
}
static void secrets(void){
    static const u8 path[]={UP,RIGHT,DOWN,UP,LEFT,DOWN};
    for(int hz=50;hz<=60;hz+=10){
        Game g;
        game_init(&g);g.hz=hz;
        press(&g,UP);press(&g,RIGHT);press(&g,B);
        assert(!g.practice&&g.state==TITLE&&!g.cursor);
        for(int j=0;j<6;j++)press(&g,path[j]);
        assert(g.state==SELECTOR&&g.practice&&!g.stage&&g.mode==PILOT);
        press(&g,LEFT);assert(g.stage==7);
        press(&g,RIGHT);assert(!g.stage);
        g.best[PILOT]=231;
        for(int i=0;i<8;i++){
            assert(g.stage==i&&g.state==SELECTOR&&g.practice&&!g.score&&!g.crew);
            press(&g,START);assert(g.state==BRIEF);
            press(&g,START);press(&g,START);assert(g.state==DOCK);
            for(int pad=1;pad<=2;pad++){
                land(&g,pad,0,70,0);assert(g.state==BOARD);
                skip(&g,6*hz);press(&g,START);assert(g.state==DOCK);
            }
            land(&g,0,0,80,0);
            assert(g.state==REPORT&&g.crew==2&&g.score>231);
            skip(&g,6*hz);press(&g,START);
            assert(g.state==SELECTOR&&g.stage==i&&!g.bonus&&g.best[PILOT]==231);
            press(&g,RIGHT);
        }
        press(&g,B);assert(!g.practice&&g.state==TITLE);
        press(&g,C);assert(g.state==JUKE);
        press(&g,RIGHT);press(&g,A);press(&g,RIGHT);press(&g,A);
        assert(g.state==JUKE&&g.dial==0);
        press(&g,LEFT);press(&g,A);press(&g,LEFT);press(&g,A);
        for(int i=0;i<3;i++)press(&g,RIGHT);
        press(&g,A);assert(g.state==CALLS&&g.call==0);
        for(int i=0;i<16;i++){
            int syllables=0;
            for(int t=0;t<6*hz;t++){
                game_step(&g,0);
                if(g.chirp){assert((g.chirp-1)/8==i+1);syllables++;}
            }
            assert(syllables&&!speaking(&g)&&g.call==i);
            press(&g,A);assert(speaking(&g));
            press(&g,A);assert(!speaking(&g));
            press(&g,RIGHT);
        }
        assert(!g.call);press(&g,LEFT);assert(g.call==15);
        press(&g,B);assert(g.state==JUKE);
        game_step(&g,DOWN|C);game_step(&g,0);
        assert(!g.route&&!g.cab);
        for(int n=0;n<2;n++){
            const u8 code[]={C,A,B};
            for(int i=0;i<3;i++){game_step(&g,DOWN|code[i]);game_step(&g,DOWN);}
            game_step(&g,0);
            assert(g.cab==!n&&g.state==JUKE&&!g.mute&&!g.bonus);
        }
        press(&g,B);press(&g,START);assert(!g.practice&&g.state==INTRO);
    }
    puts("Practice isolation, all 16 lost calls and Night Cab on/off passed at 50 and 60 Hz");
}

int main(void){
    secrets();
    menu_test();
    reading_time();
    opening();training();
    preset();beat_the_pour(0);beat_the_pour(1);
    Game g;
    flight_test();approaches();furnace();
    for(int t=24;t<=111;t++){
        setup(&g,PILOT,0);land(&g,1,0,70,0);skip(&g,t-1);
        game_step(&g,t&1?A:UP);
        if(t<34)skip(&g,34-t);
        if(t<26)assert(g.state==BOARD);
        else assert(g.state==FLIGHT&&g.vy<0&&g.aboard==1);
    }
    setup(&g,PILOT,0);land(&g,1,0,70,0);
    for(int j=0;j<34;j++)game_step(&g,A);
    assert(g.state==FLIGHT&&g.vy<0);
    puts("Boarding accepts held thrust, quick taps and an eight-frame launch buffer");
    for(int first=1;first<=2;first++){
        setup(&g,PILOT,3);land(&g,first,0,70,0);skip(&g,360);press(&g,START);
        assert(!clocked_out(&g)&&g.extent[1]>0);
        land(&g,3-first,0,70,0);skip(&g,120);
        assert(clocked_out(&g)&&g.sound==BELL);
        skip(&g,350);press(&g,START);assert(g.state==DOCK);
        for(int j=0;j<240;j++){
            assert(!g.extent[0]&&!g.extent[1]&&!g.extent[2]);game_step(&g,0);
        }
    }
    for(int hz=50;hz<=60;hz+=10){
        game_init(&g);g.hz=hz;g.state=ENDING;g.lights=255;
        int at=0;
        while(g.state==ENDING&&g.age<900){
            game_step(&g,0);
            if(g.sound==CHIME){
                assert(g.tones==at+1&&g.age==chime_frame(&g,at));at++;
                assert(g.age*92>=(22+2*at)*hz*15&&(g.age-1)*92<(22+2*at)*hz*15);
            }
        }
        assert(at==8);
    }
    for(int mode=0;mode<3;mode++){
        game_init(&g);g.mode=mode;skip(&g,1200);
        assert(g.state==TITLE&&!g.demo);
        game_step(&g,0);assert(g.demo==ATTRACT&&g.state==INTRO);
        int n=0;
        const u8 first_leg[]={A,B,B|RIGHT,B,C};
        int step=0;
        while(g.demo&&n++<5000){
            int previous=g.demo_pad;
            game_step(&g,0);assert(!g.stage);
            if(!g.last&&g.demo_pad!=previous&&g.demo_pad){
                assert(step<5&&g.demo_pad==first_leg[step]);
                step++;
            }
        }
        assert(step==5);
        assert(!g.demo&&g.state==TITLE&&g.crew==2&&g.lights==1&&!g.bonus&&!g.best[mode]);
        printf("Mode %d idle reel ends after %d frames at First Light\n",mode,n);
        practice(mode);
    }
    for(int n=0;n<=8;n++)campaign(n);
    game_init(&g);press(&g,DOWN);press(&g,A);press(&g,A);assert(g.guide);press(&g,B);
    press(&g,UP);press(&g,START);assert(g.state==CHECK);press(&g,START);
    press(&g,C);press(&g,LEFT);assert(g.track==11);press(&g,START);
    press(&g,UP);press(&g,UP);press(&g,START);
    assert(g.state==MUSEUM);press(&g,LEFT);assert(g.art==2);
    press(&g,A);assert(g.state==TITLE);
    setup(&g,VETERAN,1);
    land(&g,1,0,300,0);assert(g.state==CRASH&&g.reason==FAST);
    skip(&g,111);press(&g,START);assert(g.state==DOCK&&g.lives==1);
    land(&g,1,0,90,18);assert(g.reason==TILT);
    skip(&g,111);press(&g,START);land(&g,2,region(1)->pads[2].r-2,100,0);
    assert(g.reason==ROCK);skip(&g,111);press(&g,START);assert(g.state==LOST);
    press(&g,START);assert(g.state==BRIEF&&g.used&&g.score==0);
    setup(&g,CADET,5);land(&g,2,0,110,0);skip(&g,360);press(&g,START);
    land(&g,0,0,30,0);press(&g,A);assert(g.state==FLIGHT&&g.aboard==2);
    land(&g,1,0,30,0);assert(g.aboard==3);
    setup(&g,PILOT,7);land(&g,1,0,90,0);skip(&g,360);press(&g,START);g.alarm=1;game_step(&g,0);
    assert(g.state==CRASH&&g.reason==TIMEOUT);
    skip(&g,111);press(&g,START);assert(g.state==DOCK&&!g.aboard&&!g.alarm&&!g.score&&!g.perfects);
    land(&g,1,0,90,0);assert(g.score==1500&&g.perfects==1);
    for(int n=0;n<8;n++){
        const Map *m=region(n);
        for(int x=0;x<512;x++)assert(m->floor[x]-m->roof[x]>=64);
        for(int i=0;i<3;i++){
            const Pad *p=m->pads+i;
            for(int x=p->x-p->r;x<=p->x+p->r;x++)assert(m->floor[x]==p->y);
        }
    }
    puts("Menus, rescue choices, all crew totals, gallery, unlock, checkpoints and impacts passed");
}
