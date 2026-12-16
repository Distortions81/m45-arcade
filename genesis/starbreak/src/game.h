#ifndef STARBREAK_H
#define STARBREAK_H
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
enum { UP=1, DOWN=2, LEFT=4, RIGHT=8, B=16, C=32, A=64, START=128 };
enum { TITLE, SERVE, PLAY, PAUSE, LOST, CLEAR, OVER, WIN, GUIDE, BENCH };
enum { NONE, BOUNCE, PADDLE, LAUNCH, CATCH, HIT, POWER, STAR, DEATH, SUCCESS, NEWGAME };
enum { EMPTY, ICE, PINK, ORANGE, BLUE, PURPLE, GREEN, STEEL, GOLD };
enum { WIDE=1, MULTI, FIRE };
enum { COLS=12, ROWS=10, COUNT=COLS*ROWS, TOP=32, BAT_Y=199, FP=64, STAGES=5 };
typedef struct {
    s16 x,y,vx,vy;  /* 10.6 fixed point, centers */
    u8 active, held;
} Ball;
typedef struct { s16 x,y; u8 type; } Drop;
typedef struct { s16 x,y; u8 age,kind; } Burst;
typedef struct {
    u8 state,stage,previous,paused_from,mute,lives,stars,chain,best_chain;
    s8 aim;
    s16 bat,speed;
    u16 wide,fire,frame,age,round_hits,catch_time;
    u32 score,best[2];
    u16 seconds,subsec;
    u8 rush,demo,hz,timeout,wait_release,track;
    u8 boss,flash;
    s16 crown_x,crown_v;
    u8 bricks[COUNT],dirty[12],dirty_count;
    Ball balls[3];
    Drop drops[3];
    Burst bursts[5];
    u8 sound,burst_index;
} Game;
int crown_y(const Game *g);
void game_step(Game *g,u8 pad);
void game_init(Game *g);
void aim_velocity(int angle,int stage,s16 *dx,s16 *dy);
void music_tick(int track,int muted,int event,int pitch);
void audio_init(int hz);
void silence(void);
#endif
