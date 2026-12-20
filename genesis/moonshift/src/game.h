#ifndef MOONSHIFT_H
#define MOONSHIFT_H
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
enum { PLAYING, FULL_DEMO, ATTRACT };
enum { INTRO_PAGE_SECONDS=7, INTRO_PAGES=3, INTRO_HINT_SECONDS=4 };
enum { UP=1, DOWN=2, LEFT=4, RIGHT=8, B=16, C=32, A=64, START=128 };
enum { TITLE, HELP, JUKE, MUSEUM, CHECK, INTRO, BRIEF, DOCK, FLIGHT, BOARD, PAUSE, CRASH, BASE, REPORT, LOST, ESCAPE, ENDING, SELECTOR, CALLS, CREDITS, SCHOOL };
enum { TRY_LIFT, TRY_HOVER, TRY_BANK, TRY_LEVEL, TRY_CRUISE, TRY_BRAKE, TRY_LAND, CLEARED };
enum { QUIET, THRUST, SELECT, RELEASE, PICKUP, WARNING, RETRO, IMPACT, COLLAPSE, VICTORY, LIFT, CHIME, TAP, ANSWER, BELL, INCOMING, CAPTURE, BOOTSTEP, READY };
enum { CADET,PILOT,VETERAN,MODES,STAGES=8,TRACKS=13,MAX_FUEL=2400,MAX_HAZ=5 };
enum { ROCK=1, FAST, TILT, HEAT, DRILL, FALL, TIMEOUT, EMPTY, POUR };
typedef struct {s16 x,y,r;} Pad;
typedef struct {s16 type,x;} Hazard;
typedef struct {
    u8 gravity,count;
    s16 star[2];
    Pad pads[3];Hazard hazard[MAX_HAZ];
    u8 floor[512],roof[512];
} Map;
typedef struct {
    u8 state,previous,resume,mode,stage,track,hz,demo,mute,sound;
    u8 lives,crew,aboard,dock,last,reason,burn,assist,perfect,lock;
    s16 angle,vx,vy,fuel,cam;
    int x,y;
    u16 frame,age,clock,alarm,perfects,crashes,used,stamp;
    u32 score,best[MODES];
    s16 hx[MAX_HAZ],hy[MAX_HAZ],extent[MAX_HAZ];
    u8 secret,art,warning,lights,ring,book,page,bonus,guide,tones;
    u16 manifest,pour,refundable;
    u8 cursor,queued,letters,delay,spoken,chirp,mix;
    u8 practice,route,dial,cab,call,notice,demo_pad;
    u8 demo_wait,approach;
    u8 lesson,taught,from_guide,controls_open;

} Game;
const Map *region(int);
void game_init(Game *);
void game_step(Game *,u8);
int pilot_input(const Game *);
int wave(int);
int landed_ok(const Game *);
int soft_landing(const Game *);
int clocked_out(const Game *);
int walk_frames(const Game *);
int chime_frame(const Game *,int);
int occupants(const Game *);
int stars(const Game *);
int max_fuel(const Game *);
const char *dialogue(const Game *);
int speaking(const Game *);
void syllable(int tag);
void music_tick(int track,int level,int event,int pitch);
void audio_init(int hz);
void silence(void);
#endif
