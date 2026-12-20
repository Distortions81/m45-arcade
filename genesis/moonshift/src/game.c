#include "game.h"
#include "terrain.h"

/* Position and velocity use 1/256 pixel units. Positive Y points down.
   Tilt is signed, 4 units per 11.25-degree drawing. */
static int mag(int n){return n<0?-n:n;}
static int clamp(int n,int a,int b){return n<a?a:n>b?b:n;}
static int toward(int v,int target,int step){return v+clamp(target-v,-step,step);}
const Map *region(int n){return maps+n;}
int occupants(const Game *g){return (g->aboard&1)+(g->aboard>>1);}
int wave(int n){
    static const u8 q[]={0,3,6,9,12,15,18,20,23,25,27,28,30,31,31,32,32};
    n&=63;
    int y=q[(n&16)?16-(n&15):n&15];
    return n&32?-y:y;
}
static void cue(Game *g,int n){if(g->sound<n)g->sound=n;}
static void change(Game *g,int n){g->state=n;g->cursor=g->route=g->dial=g->secret=g->notice=0;g->age=0;g->letters=g->delay=g->spoken=g->chirp=0;}
static void points(Game *g,int n){
    g->score+=n;
    if(!g->demo&&!g->practice&&g->score>g->best[g->mode])g->best[g->mode]=g->score;
}
static void menu(Game *g){
    g->demo_pad=g->demo_wait=g->approach=0;
    change(g,TITLE);g->practice=g->demo=g->secret=g->burn=g->assist=0;
}
void game_init(Game *g){
    u8 *p=(u8*)g;
    for(unsigned i=0;i<sizeof *g;i++)p[i]=0;
    g->hz=60;g->mode=PILOT;g->mix=3;
}
int max_fuel(const Game *g){return g->mode==CADET?2400:g->mode==VETERAN?1700:2010;}
int stars(const Game *g){
    int n=0;
    for(int i=0;i<8;i++)if(g->lights&(1<<i))n++;
    return n;
}
static void park(Game *g,int pad){
    const Pad *p=&maps[g->stage].pads[pad];
    g->x=p->x*256;g->y=(p->y-10)*256;
    g->dock=pad;g->last=pad;g->queued=g->lock=0;
    g->vx=g->vy=g->angle=g->burn=g->assist=0;
    g->fuel=max_fuel(g);g->warning=0;
    change(g,DOCK);
}
static void hazards(Game *g);
static void sector(Game *g){
    g->clock=g->pour=g->refundable=g->aboard=g->perfect=g->reason=g->alarm=g->ring=g->book=g->cam=0;
    hazards(g);park(g,0);change(g,BRIEF);cue(g,INCOMING);
}
static void begin(Game *g,int demo){
    g->practice=0;g->demo=demo;g->stage=g->crew=g->score=g->perfects=g->crashes=g->used=0;
    g->cam=g->alarm=g->aboard=g->burn=g->assist=g->secret=0;
    g->lights=g->manifest=g->book=g->ring=g->guide=0;
    g->lives=g->mode==CADET?6:g->mode==PILOT?4:2;
    change(g,INTRO);cue(g,INCOMING);
}
/* A practice flight borrows one real valley and returns to its platform. */
static void station(Game *g,int stage){
    begin(g,PLAYING);
    g->practice=1;g->stage=stage;
    sector(g);change(g,SELECTOR);g->sound=SELECT;
}
static void leave_flight(Game *g){
    if(g->practice)station(g,g->stage);else menu(g);
}
int walk_frames(const Game *g){return 2*g->hz;}
int clocked_out(const Game *g){return g->stage==3&&g->aboard==3;}
static void hazards(Game *g){
    const Map *m=maps+g->stage;
    for(int i=0;i<m->count;i++){
        int x=m->hazard[i].x,t=g->clock+49*i+g->stage*17;
        int floor=m->floor[x],roof=m->roof[x];
        g->hx[i]=x;
        if(clocked_out(g)){g->extent[i]=0;continue;}
        switch(m->hazard[i].type){
        case 1:{
            /* Warm-up spark, sustained gas jet, cool-down. */
            /* Keep a level cruise corridor between the last vent
               and the underside of the foundry ladle. */
            static const u8 last_vent[MODES]={21,25,31};
            int cap=g->stage==5&&x==394?last_vent[g->mode]:31;
            int phase=t%198,h=clamp(53-mag(phase-145),0,cap);
            g->hy[i]=floor;g->extent[i]=phase>=65&&phase<93?-1:h;
            break;}
        case 2:
            g->hy[i]=roof+13+((wave(t>>1)+32)*23>>6);
            g->extent[i]=9;
            break;
        case 4:{
            /* The ladle tips after the first rescue. Its pouring lip is
               directly over the grate. The warning sparks are harmless. */
            int n=g->pour;
            g->hy[i]=roof+22;
            g->extent[i]=n<96||n>=156?0:clamp((n-95)*6,0,floor-g->hy[i]);
            break;}
        default:{
            int phase=t%184;
            g->hy[i]=roof+(phase<48?5:5+(phase-48)*2);
            g->extent[i]=g->hy[i]<floor-3?8:0;
            break;}
        }
    }
}
static void lost(Game *g,int reason){
    g->ring=0;g->reason=reason;g->crashes++;g->burn=g->assist=0;
    change(g,CRASH);cue(g,IMPACT);
}
static int margin(const Game *g){return g->mode==CADET?180:g->mode==PILOT?110:50;}
int landed_ok(const Game *g){
    int m=margin(g);
    return mag(g->angle)<=m/20+1&&mag(g->vx)<=m+48&&g->vy<=m+114;
}
int soft_landing(const Game *g){
    return g->vy>=0&&g->vy<120&&mag(g->vx)<65&&mag(g->angle)<3;
}
static void finish(Game *g);
static void touch(Game *g,int i){
    if(!landed_ok(g)){
        lost(g,mag(g->angle)>margin(g)/20+1?TILT:FAST);return;
    }
    int soft=soft_landing(g);
    int fresh=i&&!(g->aboard&(1<<(i-1)));
    int reserves=g->fuel;
    park(g,i);cue(g,RELEASE);
    if(fresh){
        g->aboard|=1<<(i-1);
        g->perfect=soft;
        if(soft)g->perfects++;
        if(g->stage==7&&!g->alarm)g->alarm=g->mode==CADET?3600:g->mode==PILOT?2400:1740;
        g->refundable+=1000+soft*500;
        points(g,1000+soft*500);change(g,BOARD);cue(g,PICKUP);
    }else if(!i&&g->aboard){
        g->stamp=reserves;
        if(g->aboard==3&&(g->practice||g->stage<STAGES-1))finish(g);
        else{change(g,BASE);cue(g,VICTORY);}
    }
}
static void contact(Game *g){
    const Map *m=maps+g->stage;
    int x=g->x>>8,y=g->y>>8;
    /* The rails stop sideways travel. A pilot can brake, turn around
       or hold approach to catch the terminal pad from the wall. */
    if(x<28||x>484){x=clamp(x,28,484);g->x=x*256;g->vx=0;}
    for(int i=0;i<3;i++){
        const Pad *p=m->pads+i;
        if(mag(x-p->x)<=p->r-7&&y+10>=p->y&&g->vy>=0){touch(g,i);return;}
    }
    for(int k=-7;k<=7;k+=7){
        if(y+9>=m->floor[x+k]||y-9<=m->roof[x+k]){lost(g,ROCK);return;}
    }
    for(int i=0;i<m->count;i++){
        int dx=mag(x-g->hx[i]),dy=mag(y-g->hy[i]),r=g->extent[i];
        int type=m->hazard[i].type;
        if(type==4){
            int side=x-g->hx[i];
            if((side>=-25&&side<=11&&y-6<=g->hy[i])||
               (r&&dx<=11&&y-6<=g->hy[i]+r)){lost(g,POUR);return;}
            continue;
        }
        if(dx>15||r<=0)continue;
        if(type==1){
            if(dx<=10&&y+6>=g->hy[i]-r){lost(g,HEAT);return;}
        }else if(type==2){
            if(dx<=12&&y-6<=g->hy[i]+6){lost(g,DRILL);return;}
        }else if(dx+dy<18){lost(g,FALL);return;}
    }
}
/* The trainer shares the flight controls, including the real hover angle,
   braking distance and pad capture. Collisions and scoring belong to play. */
static void move_ship(Game *g,int pad){
    const Map *m=maps+g->stage;
    int dx=!!(pad&RIGHT)-!!(pad&LEFT);
    g->angle=toward(g->angle,dx*24,dx?1:2);
    g->vy+=m->gravity;
    g->burn=g->assist=0;
    if(!(pad&C)||dx||g->fuel<=0)g->lock=0;
    if(g->fuel>0){
        if(pad&(B|C)){
            int down=!!(pad&C),vx=dx*305,vy=down?103:0;
            g->angle=toward(g->angle,dx*10,4);
            if(down&&!dx){
                int tracking=g->lock;g->lock=0;
                for(int i=0;i<3;i++){
                    int dist=m->pads[i].x-(g->x>>8);
                    /* Keep tracking through the short sideways glide when
                       braking from cruise at the far edge of the pad. */
                    int end_pad=(i==0&&dist>=0)||(i==2&&dist<=0);
                    if(mag(dist)<=m->pads[i].r+(tracking==i+1?14:end_pad?12:0)){
                        g->lock=i+1;
                        if(!tracking)cue(g,CAPTURE);
                        vx=clamp(dist*20,-165,165);
                        /* Drop quickly only once lined up. Leave the last
                           18 pixels for the original soft flare. */
                        if(mag(dist)<=m->pads[i].r-7&&m->pads[i].y-(g->y>>8)>28)vy=196;
                        break;
                    }
                }
            }
            g->vx=toward(g->vx,vx,g->lock&&vx*g->vx<0?26:16);
            g->vy=toward(g->vy,vy,23);
            g->fuel-=3;g->assist=down?2:dx?3:1;g->burn=1;
        }else if(pad&(A|UP)){
            int tilt=(mag(g->angle)+1)>>1;
            int lateral=wave(tilt)*19>>5;
            g->vx+=g->angle<0?-lateral:lateral;
            g->vy-=wave(16-tilt)*19>>5;
            g->fuel-=2;g->burn=2;
        }
        if(g->burn)cue(g,THRUST);
        if(g->fuel<0)g->fuel=0;
        if(!g->warning&&g->fuel<max_fuel(g)/5){g->warning=1+2*g->hz;cue(g,WARNING);}
    }
    g->vx=clamp(g->vx,-740,740);g->vy=clamp(g->vy,-610,720);
    g->x+=g->vx;g->y+=g->vy;
}
static void flight(Game *g,int pad){
    const Map *m=maps+g->stage;
    move_ship(g,pad);
    if(!g->fuel&&g->vy>=700){lost(g,EMPTY);return;}
    contact(g);
    if(g->state==FLIGHT && !(g->lights&(1<<g->stage)) &&
       mag((g->x>>8)-m->star[0])<=14&&mag((g->y>>8)-m->star[1])<=14){
        g->lights|=1<<g->stage;g->ring=78;
        points(g,800);cue(g,CHIME);
    }
}
static void launch(Game *g){
    g->vy=-222;g->y-=256;g->dock=3;
    change(g,FLIGHT);cue(g,LIFT);
}
static void school(Game *g,int from_guide){
    g->from_guide=from_guide;g->controls_open=0;
    g->stage=0;g->lesson=TRY_LIFT;
    park(g,0);
    change(g,SCHOOL);cue(g,INCOMING);
}
static void next_lesson(Game *g){
    g->lesson++;g->age=0;g->burn=0;
    cue(g,g->lesson==CLEARED?VICTORY:CHIME);
}
static void leave_school(Game *g){
    g->controls_open=0;
    g->taught=1;
    if(g->from_guide){change(g,HELP);cue(g,SELECT);}
    else sector(g);
}
static void train(Game *g,u8 pad,int edge){
    if(edge&START){leave_school(g);return;}
    /* Freeze between actions. Holding the key used to skip the intro
       cannot launch the ship. Only the requested move uses flight time. */
    const Pad *goal=&maps[0].pads[1];
    g->fuel=max_fuel(g);g->burn=0;
    switch(g->lesson){
    case TRY_LIFT:
        if(g->dock==0){
            if(!(edge&(A|UP)))break;
            launch(g);change(g,SCHOOL);
        }else if(pad==A||pad==UP)move_ship(g,pad);
        if((g->y>>8)<=130)next_lesson(g);
        break;
    case TRY_HOVER:
        if(pad!=B)break;
        move_ship(g,pad);
        if(!g->vy)next_lesson(g);
        break;
    case TRY_BANK:
    case TRY_LEVEL:
        /* Ground school holds altitude here so the player can watch the
           nose turn and spring upright with no engine or crash risk. */
        if(pad!=RIGHT&&pad!=0)break;
        g->angle=toward(g->angle,pad?24:0,pad?1:2);
        if((g->lesson==TRY_BANK&&g->angle>=10)||
           (g->lesson==TRY_LEVEL&&!g->angle))next_lesson(g);
        break;
    case TRY_CRUISE:
        if(pad!=(B|RIGHT))break;
        move_ship(g,pad);
        if((g->x>>8)>=goal->x-11)next_lesson(g);
        break;
    case TRY_BRAKE:
        if(pad!=B)break;
        move_ship(g,pad);
        if(!g->vx)next_lesson(g);
        break;
    case TRY_LAND:
        if(pad!=C)break;
        move_ship(g,pad);
        if((g->y>>8)+10>=goal->y){
            park(g,1);change(g,SCHOOL);next_lesson(g);
            g->taught=1;
        }
        break;
    case CLEARED:
        if(edge&A)school(g,g->from_guide);
        break;
    }
}
static void finish(Game *g){
    int n=occupants(g);
    g->crew+=n;g->alarm=0;
    g->manifest|=(u16)g->aboard<<(2*g->stage);
    if(!g->demo&&!g->practice&&g->lights==255)g->bonus=1;
    g->tones=0;
    points(g,g->stamp+(n==2?2500:500));
    if(g->stage==7&&!g->practice){change(g,ESCAPE);cue(g,COLLAPSE);}
    else{change(g,REPORT);cue(g,VICTORY);}
}
/* These are pad holds for a rehearsed route. Columns are home to one,
   one to two and two to home. No recorded angles or ship coordinates. */
typedef struct {
    u8 launch,lift,settle,wait,cruise,correction,ticks;
} Leg;
#define DIRECT(lift,wait) {A,lift,B,wait,0,0,0}
static const Leg routes[STAGES][3]={
    { DIRECT(30,36), {A|RIGHT,30,B,36,0,0,0}, DIRECT(24,36) },
    { DIRECT(24,36), DIRECT(38,36), DIRECT(24,36) },
    { DIRECT(34,36), {A,24,B,36,32,0,32}, DIRECT(26,36) },
    { DIRECT(24,36), {A|RIGHT,24,B,36,32,A,28}, DIRECT(24,36) },
    { DIRECT(28,60), {A|RIGHT,24,B,30,36,C,148}, {A,24,B,74,68,A,26} },
    { DIRECT(24,36), {A,27,B,36,40,C,39}, {A|LEFT,30,B,42,0,0,0} },
    { {A,24,B,36,32,C,104}, DIRECT(31,36), {A,27,C,48,30,0,38} },
    { DIRECT(26,36), {A,24,B,36,32,0,40}, DIRECT(26,36) }
};
#undef DIRECT
/* The whole controller is latched, including direction changes and letting
   go. At 60 Hz the fastest possible change is once per 400 ms. PAL uses
   the same physics ticks and therefore gives the pilot a little longer. */
enum { PAD_HOLD=24, REACTION=16, BRAKE_HOLD=30, APPROACH_PX=30 };
int pilot_input(const Game *g){
    const Leg *leg=&routes[g->stage][g->last];
    if(g->state==DOCK)return g->age<=45?0:leg->launch;
    if(g->state!=FLIGHT)return g->demo_pad==C&&g->age<=REACTION?C:0;
    if(g->approach>REACTION+BRAKE_HOLD)return C;
    if(g->approach>REACTION)return B;
    int fly=B|(g->last==2?LEFT:RIGHT);
    int t=g->age; /* The launch press supplies tick zero of lift. */
    if((t-=leg->lift)<0)return leg->launch;
    if((t-=leg->wait)<0)return leg->settle;
    if((t-=leg->cruise)<0)return fly;
    return t<leg->ticks?leg->correction:fly;
}
static u8 demo_controller(Game *g){
    if(g->state==FLIGHT){
        /* Begin reacting when the nose is about one pad radius from the
           marker. Keep cruising while the pilot reacts, then brake. */
        int target=g->last==2?0:g->last+1;
        int dx=maps[g->stage].pads[target].x-(g->x>>8);
        if((g->approach||mag(dx)<=APPROACH_PX)&&g->approach<=REACTION+BRAKE_HOLD)
            g->approach++;
    }else g->approach=0;
    if(g->demo_wait)g->demo_wait--;
    if(!g->demo_wait){
        u8 next=pilot_input(g);
        if(next!=g->demo_pad){
            g->demo_pad=next;
            g->demo_wait=PAD_HOLD;
        }
    }
    return g->demo_pad;
}
/* Porch Light is at 92 BPM. Start at bar 2 beat 3 and follow the
   same sixteenth-note accumulator as the FM driver, including PAL. */
int chime_frame(const Game *g,int i){
    return ((24+2*i)*(g->hz==50?750:900)+91)/92;
}
/* Portrait and controls appear immediately. Only spoken text scrolls. */
const char *dialogue(const Game *g){
    switch(g->state){
    case INTRO:{
        static const char *const lines[]={
            "MICA HERE. I RUN DISPATCH.|THE RAIL BRIDGE JUST FELL.",
            "YOU FLY LARK, OUR FERRY.|SIXTEEN MINERS NEED A RIDE.",
            "TWO PER STOP. HOME IS H.|I WILL KEEP A LIGHT ON."};
        int page=INTRO_PAGE_SECONDS*g->hz;
        return lines[(g->age>=page)+(g->age>=2*page)];}
    case CALLS:{
        /* The last messages left on the station answering machine. */
        static const char *const calls[]={
            "KIT, THERE IS A CUP ON THE SILL.|LEAVE IT FOR THE DRIVER.",
            "THE DRIVER TAKES TWO SUGARS.|THAT CUP IS YOURS, NELL.",
            "UMA, I FOUND A WHISTLE|FROZEN INTO THE ICE.",
            "GIVE IT BACK. I NEED THAT|FOR THE HIGH PART.",
            "I TAPPED THE CRYSTAL TWICE.|SOMETHING TAPPED THREE TIMES.",
            "SORRY, TEO. I WAS ONE TAP|AHEAD ON THE OTHER SIDE.",
            "THE CLOCK SAYS I HAVE WORKED|NINE HUNDRED HOURS TODAY.",
            "I FIXED THE CLOCK. DO NOT|TELL PAYROLL.",
            "JAN, THERE IS A SECOND MOON|UNDER THE ICE.",
            "THAT IS YOUR HELMET, LIO.|WAVE AT IT.",
            "WREN, ONE COFFEE SAYS THE|FERRY STOPS HERE FIRST.",
            "YOU ARE ON. NO SUGAR.|I LIKE THE BITTER BIT.",
            "ELI, THE BRIDGE IS HUMMING|IN THE KEY OF THE OLD SONG.",
            "I HEAR IT TOO. ASH, GET OFF|THE BRIDGE.",
            "MICA, THE RAIL IS GONE.|CAN YOU SEND THE OLD CAB?",
            "RADIO TRICK. HOLD DOWN.|THEN SPELL C A B."};
        return calls[g->call];}
    case BOARD:{
        static const char *const crew[]={
            "MY TEA IS STILL HOT.","TWO SUGARS FOR NELL.",
            "THE ICE IS SINGING.","THAT WAS ME.",
            "TAP TAP. HEAR IT ANSWER?","I TAUGHT THE TREES THAT.",
            "CLOCK ME OUT PLEASE.","I PUNCHED BOTH CARDS.",
            "LOOK DOWN. MORE SKY.","I DROPPED A WISH IN IT.",
            "MY BOOTS ARE SMOKING.","MINE ARE WELL DONE.",
            "IS THE OLD BRIDGE GONE?","WE CAN BUILD ANOTHER.",
            "HAVE YOU COUNTED MICA?","SHE COUNTS AS NINE."};
        const char *line=crew[g->stage*2+g->dock-1];
        if(g->stage==5){
            if(g->aboard==2)line="BET SOL YOU WOULD COME.";
            if(g->aboard==3&&g->dock==1)line="I OWE WREN A COFFEE.";
        }
        return line;}
    case BRIEF:{
        static const char *const voice[]={
          "NELL AND KIT RUN OUR CAFE.","PAX AND UMA MAP THE ICE.","TEO AND BO TEST THE CRYSTALS.","REED AND FERN BUILT THAT RIG.",
          "LIO AND JAN DIVE FOR ORE.","SOL AND WREN POUR THE STEEL.","ASH AND ELI FIX THE BRIDGE.","JO AND BEA ARE THE LAST TWO."};
        return voice[g->stage];}
    case REPORT:{
        static const char *const reply[]={
            "YOU BROUGHT ME TEA TOO?","UMA. TEACH ME THAT SONG.",
            "DID A TREE JUST THANK US?","I AM STILL ON THE CLOCK.",
            "MY WISH JUST WALKED IN.","LEAVE THOSE BOOTS OUTSIDE.",
            "I WILL HOLD THE LADDER.","YOU MADE THE LAST WINDOW."};
        return occupants(g)==2?reply[g->stage]:"I LEFT THEIR BEACON ON.";}
    case BASE:if(g->aboard==3)return "TRANSFER TO THE LANTERN.";
    }
    return "";
}
int speaking(const Game *g){
    if(g->state==CALLS)return dialogue(g)[g->letters]!=0;
    if(g->state!=BRIEF&&g->state!=REPORT&&g->state!=BOARD&&g->state!=BASE)return 0;
    if(g->state!=BRIEF&&g->age<walk_frames(g))return 0;
    return dialogue(g)[g->letters]!=0;
}
static void talk(Game *g,int *edge){
    if(g->state!=INTRO&&!speaking(g))return;
    const char *line=dialogue(g);
    int intro=g->state==INTRO;
    if(intro){
        int page=INTRO_PAGE_SECONDS*g->hz;
        if(g->age==page||g->age==2*page){
            g->letters=g->delay=g->spoken=0;cue(g,INCOMING);
        }
    }else if(g->state==CALLS?(*edge&A):(*edge&(A|START|UP))){
        while(line[g->letters])g->letters++;
        *edge=0;
        return;
    }
    if(!intro&&g->state!=BRIEF&&g->state!=CALLS&&g->age==walk_frames(g)&&
       !(g->state==BOARD&&(g->stage==2||clocked_out(g))))cue(g,INCOMING);
    if(!line[g->letters])return;
    if(g->delay){g->delay--;return;}
    int who=g->state==CALLS?g->call+1:g->state==BOARD?g->stage*2+g->dock:0;
    static const u8 pace[]={3,4,3,5,3,3,4,5,4,4,3,4,3,5,4,4,3};
    char c=line[g->letters++];
    if(!intro&&!line[g->letters])cue(g,READY);
    int wait=pace[who];
    if(c=='|')wait=19;
    else if(c=='.'||c=='?'||c=='!')wait=17;
    else if(c==',')wait=10;
    else if(c==' ')wait=6;
    else if(g->letters==1||line[g->letters-2]==' '||line[g->letters-2]=='|'||
            ((c=='A'||c=='E'||c=='I'||c=='O'||c=='U')&&g->letters>2&&line[g->letters-3]!=' ')){
        int rise=line[g->letters]=='?'?7:g->spoken++%7;
        g->chirp=1+8*who+rise;
    }
    g->delay=wait-1;
    if(g->hz==50&&wait>2)g->delay-=(wait+2)/6;
}
void game_step(Game *g,u8 pad){
    int edge=pad&~g->previous;
    g->previous=pad;g->sound=0;g->chirp=0;
    /* Keep the lesson and all motion frozen while reading the controls. */
    if(g->state==SCHOOL&&g->lesson!=CLEARED&&(g->controls_open||(edge&START))){
        if(!g->controls_open){
            g->controls_open=1;g->cursor=0;cue(g,SELECT);
        }else if(edge&B){
            g->controls_open=0;cue(g,SELECT);
        }else if(edge&(UP|DOWN)){
            g->cursor^=1;cue(g,SELECT);
        }else if(edge&(START|A)){
            if(g->cursor)leave_school(g);
            else {g->controls_open=0;cue(g,SELECT);}
        }
        return;
    }
    if(g->state!=PAUSE)g->frame++;
    if(g->notice)g->notice--;
    if(g->age<60000)g->age++;
    if(g->demo&&edge){menu(g);return;}
    if(g->demo)pad=demo_controller(g);
    if(g->state==FLIGHT||g->state==DOCK){
        if(edge&START){g->page=g->stage;g->book=0;g->resume=g->state;change(g,PAUSE);cue(g,SELECT);return;}
        if(++g->clock>=57000)g->clock=0;
        if(g->stage==5&&g->aboard&&(g->state==FLIGHT||g->pour)){
            if(++g->pour>240)g->pour=1;
        }
        hazards(g);
        if(g->ring)g->ring--;
        /* Keep the fuel gauge red after the two-second notice expires. */
        if(g->warning>1)g->warning--;
        if(g->alarm){
            if(!--g->alarm){lost(g,TIMEOUT);return;}
            if(g->alarm<600&&g->alarm%60==0)cue(g,WARNING);
        }
        if(g->state==DOCK){
            if(pad&(A|UP))launch(g);
        }else flight(g,pad);
        g->cam=clamp((g->x>>8)-160,0,192);
        return;
    }
    if(g->state==BOARD||g->state==REPORT||(g->state==BASE&&g->aboard==3)){
        int beat=g->hz/3;
        if(g->age>=beat&&g->age<walk_frames(g)-beat/2&&g->age%beat==0)
            cue(g,BOOTSTEP);
    }
    if((g->state==PAUSE||g->state==JUKE||g->state==MUSEUM||g->state==HELP)&&
       (edge&(LEFT|RIGHT|UP|DOWN|C|START|B|A)))cue(g,SELECT);
    talk(g,&edge);
    switch(g->state){
    case TITLE:
        if(edge){
            /* Fly out and back. All intermediate taps navigate normally. */
            static const u8 route[]={UP,RIGHT,DOWN,UP,LEFT,DOWN};
            g->age=0;
            if(edge==route[g->route])g->route++;
            else g->route=(edge==UP&&!g->cursor);
            if(g->route==1&&g->cursor)g->route=0;
            if(g->route==sizeof route){
                station(g,0);cue(g,VICTORY);break;
            }
        }
        if(edge&(UP|DOWN)){
            g->cursor=(g->cursor+(edge&DOWN?1:5))%6;cue(g,SELECT);
        }else if(edge&(LEFT|RIGHT)){
            if(!g->cursor)g->mode=(g->mode+(edge&RIGHT?1:2))%3;
            else g->cursor=1+(g->cursor+(edge&RIGHT?0:3))%5;
            cue(g,SELECT);
        }else if(edge&(START|A)){
            cue(g,SELECT);
            switch(g->cursor){
            case 0:begin(g,0);break;
            case 1:g->guide=0;change(g,HELP);break;
            case 2:begin(g,FULL_DEMO);break;
            case 3:change(g,JUKE);break;
            case 4:g->art=0;change(g,MUSEUM);break;
            case 5:change(g,CHECK);break;
            }
        }else if(edge&C)change(g,JUKE);
        else if(edge&B){
            if(g->cursor)g->cursor=0;
            else begin(g,FULL_DEMO);
        }else if(!g->cursor&&g->age>1200)begin(g,ATTRACT);
        break;
    case SELECTOR:
        if(edge&B)menu(g);
        else if(edge&(LEFT|RIGHT))station(g,(g->stage+(edge&RIGHT?1:7))%8);
        else if(edge&(START|A))sector(g);
        break;
    case CALLS:
        if(edge&(B|START)){change(g,JUKE);cue(g,SELECT);}
        else if(edge&(LEFT|RIGHT|A)){
            if(edge&(LEFT|RIGHT))g->call=(g->call+(edge&RIGHT?1:15))%16;
            change(g,CALLS);cue(g,INCOMING);
        }
        break;
    case MUSEUM:
        if(edge&(LEFT|RIGHT)){g->art=(g->art+(edge&RIGHT?1:2))%3;cue(g,SELECT);}
        if(edge&(A|B|START))menu(g);
        break;
    case CHECK:if(edge&(B|START))menu(g);break;
    case SCHOOL:train(g,pad,edge);break;
    case HELP:
        if(edge&START)begin(g,0);
        else if(edge&C)school(g,1);
        else if(edge&(LEFT|RIGHT|UP|DOWN|A)){g->guide^=1;cue(g,SELECT);}
        else if(edge)menu(g);
        break;
    case JUKE:
        /* A handwritten radio preset, independent of the flight record. */
        if(edge&START){menu(g);break;}
        if(pad&DOWN){
            static const u8 taxi[]={C,A,B};
            int key=edge&(A|B|C);
            g->secret=g->dial=0;
            if(key){
                g->route=key==taxi[g->route]?g->route+1:key==C;
                if(g->route==sizeof taxi){
                    g->cab^=1;g->notice=3*g->hz;g->route=0;cue(g,BELL);
                }
            }
            break;
        }
        g->route=0;
        if(pad&UP){
            g->dial=0;
            static const u8 preset[]={A,B,A,C,A,B};
            int key=edge&(A|B|C);
            if(key){
                g->secret=key==preset[g->secret]?g->secret+1:0;
                if(g->secret==sizeof preset){
                    g->secret=0;g->bonus=1;g->track=TRACKS-1;g->mute=0;
                }else if(g->secret)cue(g,SELECT);
            }
            break;
        }
        g->secret=0;
        if(edge&(LEFT|RIGHT)){
            int n=g->bonus?TRACKS:TRACKS-1;
            g->track=(g->track+(edge&RIGHT?1:n-1))%n;
        }
        if(edge&A){
            /* The clock on the opening transmission reads 02.14. */
            static const u8 time[]={2,1,4};
            int track=g->track+1;
            g->dial=track==time[g->dial]?g->dial+1:track==2;
            if(g->dial==sizeof time){
                g->call=0;change(g,CALLS);cue(g,INCOMING);break;
            }
            cue(g,PICKUP);
        }
        if(edge&B)menu(g);
        if(edge&C)g->mute^=1;
        break;
    case INTRO:
        if(g->age>=INTRO_PAGE_SECONDS*INTRO_PAGES*g->hz||(edge&(A|START))){
            if(!g->demo&&!g->taught)school(g,0);
            else sector(g);
        }
        break;
    case BRIEF:
        hazards(g);
        if((edge&(START|A))||(g->demo&&g->age>=6*g->hz)){change(g,DOCK);if(edge&A)launch(g);}
        break;
    case BOARD:{
        int walked=walk_frames(g);
        int since=g->age-walked;
        if(g->stage==2){
            if(since==0||since==12)cue(g,TAP);
            if(since==32||since==44)cue(g,ANSWER);
        }else if(g->stage==3&&g->aboard==3){
            if(since==0)cue(g,BELL);
            /* Let the player see the drill wind back into the roof. */
            if(since>=0){
                const Map *m=region(g->stage);
                for(int i=0;i<m->count;i++){
                    if(m->hazard[i].type==2){
                        int top=m->roof[g->hx[i]];
                        if(g->hy[i]>top+8)g->hy[i]-=2;
                        else g->extent[i]=0;
                    }else g->extent[i]=toward(g->extent[i],0,2);
                }
            }
        }else if(!since)cue(g,RELEASE);
        /* A new thrust press can hurry boarding. A held landing input
           cannot dismiss a passenger. Keep the flight clock stopped. */
        if(edge&(A|UP))g->queued=1;
        if(g->age<=26&&!(pad&(A|UP)))g->queued=0;
        if(g->queued&&g->age>=34){
            if(clocked_out(g))hazards(g);
            g->queued=0;launch(g);
        }else if((since>=0&&(edge&START))||(g->demo&&since>=5*g->hz)){
            if(clocked_out(g))hazards(g);
            change(g,DOCK);
        }
        break;}
    case PAUSE:
        if(g->controls_open){
            if(edge&(C|B|START))g->controls_open=0;
        }else if(g->book){
            if(edge&(B|START)){g->book=0;break;}
            if(edge&LEFT)g->page=(g->page+7)&7;
            if(edge&RIGHT)g->page=(g->page+1)&7;
            if((edge&(LEFT|RIGHT|A|C))&&(g->lights&(1<<g->page)))cue(g,CHIME);
        }else if(edge&C)g->controls_open=1;
        else if(edge&B)change(g,g->resume);
        else if(edge&(UP|DOWN)){
            g->cursor=(g->cursor+(edge&DOWN?1:3))%4;
        }else if(g->cursor==2&&(edge&(LEFT|RIGHT))){
            int next=clamp((g->mute?0:g->mix)+(edge&RIGHT?1:-1),0,4);
            g->mute=next==0;
            if(next)g->mix=next;
        }else if(edge&(START|A)){
            if(!g->cursor||g->cursor==2)change(g,g->resume);
            else if(g->cursor==1){
                g->book=1;
                if(g->lights&(1<<g->page))cue(g,CHIME);
            }else leave_flight(g);
        }
        break;
    case CRASH:
        if((g->demo&&g->age>=110)||((edge&(A|START))&&g->age>=35)){
            if(!g->lives)change(g,LOST);
            else{
                g->lives--;
                if(g->reason==TIMEOUT){
                    /* Passengers go back to their stations. Keep collected
                       notes and their score but don't farm the same pickup. */
                    g->score-=g->refundable;
                    g->perfects-=(g->refundable-1000*occupants(g))/500;
                    g->refundable=g->aboard=g->alarm=g->last=0;
                }
                park(g,g->last);g->cam=clamp((g->x>>8)-160,0,192);
            }
        }
        break;
    case BASE:
        if(occupants(g)==2||g->demo){if((g->demo&&g->age>=6*g->hz)||(edge&START))finish(g);}
        else if(edge&(UP|DOWN|LEFT|RIGHT)){g->cursor^=1;cue(g,SELECT);}
        else if(edge&(A|START)){if(g->cursor)finish(g);else launch(g);}
        break;
    case REPORT:
        if((g->demo&&g->age>=7*g->hz)||(edge&(A|START))){
            /* Let Mica finish her tea. Only an explicit B press shows
               the later routes, evacuation and constellation. */
            if(g->practice)station(g,g->stage);
            else if(g->demo==ATTRACT)menu(g);
            else{g->stage++;sector(g);}
        }
        break;
    case LOST:
        if(edge&(UP|DOWN|LEFT|RIGHT)){g->cursor^=1;cue(g,SELECT);}
        else if(edge&(START|A)){
            if(g->cursor)leave_flight(g);
            else{g->used++;g->lives=3;g->score=0;sector(g);}
        }else if((edge&B)||(g->demo&&g->age>750))menu(g);
        break;
    case ESCAPE:
        if(g->age==70)cue(g,LIFT);
        if(g->age>=260||(edge&START)){change(g,ENDING);cue(g,VICTORY);}
        break;
    case ENDING:
        if(g->lights==255&&g->tones<8&&g->age==chime_frame(g,g->tones)){
            g->tones++;cue(g,CHIME);
        }
        if((g->demo&&g->age>=(g->lights==255?630:495))||(edge&START))change(g,CREDITS);
        break;
    case CREDITS:
        if((edge&START)||(g->demo&&g->age>=530))menu(g);
        break;
    }
}
