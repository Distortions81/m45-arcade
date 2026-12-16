#ifndef IONWAKE_H
#define IONWAKE_H
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
enum { UP=1, DOWN=2, LEFT=4, RIGHT=8, B=16, C=32, A=64, START=128 };
enum { TITLE, GUIDE, JUKE, PLAY, PAUSE, DOWNED, CLEAR, ENDING, OVER, CHECK };
enum { QUIET, SHOT, PING, SCRAP, TAKE, ALERT, PULSE, HURT, BREAK, VICTORY, LIFT };
enum { CRUISE, ARCADE, ACE, RUSH, MODES };
enum { FP=16, STAGES=4, FOES=8, RAYS=16, ORBS=18, ITEMS=3, EFFECTS=10, TRACKS=10 };
enum { WAVE=138, INTRO=165, RESCUE=387, ENCOUNTER=555, ARRIVAL=112, MAX_ENERGY=64 };
typedef struct { s16 x,y,dx,dy; u8 active,grazed; } Shot;
typedef struct { s16 x,y,base; u8 hp,type,age,flash; } Enemy;
typedef struct { s16 x,y; u8 age; } Effect;
typedef struct { s16 x,y; u8 type; } Pickup;
typedef struct {
    u8 state,stage,mode,demo,previous,mute,track,sound,hz;
    u16 frame,age,clock,distance;
    u32 score,best[MODES];
    u8 hp,energy,drones,invuln,pulse,cool,bank,focus,credits,used;
    u8 kills,streak,combo,peak;
    u8 rescued,saved,signal;
    s16 pod_x,pod_y;
    s16 x,y;
    u16 boss,hull,armor;
    s16 bx,by;
    u8 flash,charge,dive;
    Enemy enemy[FOES];
    Shot ray[RAYS],orb[ORBS];
    Pickup item[ITEMS];
    Effect fx[EFFECTS];
    u8 nextfx;
} Game;
void game_init(Game *);
void game_step(Game *,u8);
int max_hp(const Game *);
int wave(int);
void music_tick(int track,int muted,int event,int pitch);
void audio_init(int hz);
void silence(void);
#endif
