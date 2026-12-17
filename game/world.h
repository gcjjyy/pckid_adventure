#ifndef WORLD_H
#define WORLD_H
#include "body.h"
#define STAGES 5
#define ROOMS_PER_STAGE 4
#define ROOMS (STAGES*ROOMS_PER_STAGE)
#define LAST (ROOMS-1)
#define TOTAL_GEMS (3*LAST)
#define SHOTS 12
#define MOBS 8
#define HEARTS 5
#define HURT_TICKS 40
#define RESCUE_TICKS 70
#define KING_HP 28
#define GUARD_HP 10
#define HACHYA_HP 15
typedef struct { int x,y; } Point;
enum { BERRY=1, BAT, TURRET, BEE, MUSHROOM, KNIGHT, HACHYA };
typedef struct { int kind,x,y,range; } Spawn;
typedef struct {
    const char *name;
    int width;
    Ledge ledge[MAX_LEDGES];  /* width==0 ends the list */
    Point star, gate, gem[3], spring;
    Ledge spikes;
    Spawn foe[MOBS];
    Point bell, bell2, npc;
    int guard;
} Room;
extern const Room rooms[ROOMS];
typedef struct { int x,y,hp,flash; } Enemy;
typedef struct { int x,y,vx,vy,type; } Shot;
typedef struct {
    const Room *room;
    Body kid;
    Motion motion;
    int number,hp,inv,face,delay,walk,star,gems,count;
    int rang,rescued; /* 종은 비트 0, 1로 각각 기록한다. */
    unsigned time;
    Enemy enemy[MOBS],boss;
    Shot shots[SHOTS];
    int lift,lift_x,lift_y;
    int engaged,boss_dir,phase,age,throw_ticks,burst,bx,by;
} World;
enum { GO_LEFT=1, GO_RIGHT=2, JUMP=4, FIRE=8, DROP=16 };
enum { PLAYING, CLEARED, DEAD };
void world_init(World *w,int index,int count,int hp);
int boss_health(const Room *r);
int world_step(World *w,int keys);
int star_ready(const World *w);
#endif
