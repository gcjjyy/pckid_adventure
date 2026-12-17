#ifndef BODY_H
#define BODY_H
#define MAX_LEDGES 24
typedef struct { int x,y,w; } Ledge;
typedef struct {
    int x,y;        /* 발 중심 픽셀 */
    int vy,frac;    /* 수직 속도와 나머지. 단위는 1/4픽셀 */
    int floor;      /* 착지한 발판 번호, 공중일 때 -1 */
    int grace,buffer,air_used;
} Body;
typedef struct {
    int min_x,max_x,min_y; /* movement bounds for the body anchor */
    int solid_y;           /* no dropping through ledges at/below this row */
    int foot_radius;
    int jump_speed,gravity,max_fall; /* positive, in quarter pixels per tick */
    int grace_ticks,buffer_ticks;
    int air_speed; /* 0 disables the extra jump */
} Motion;

enum { NO_JUMP, GROUND_JUMP, AIR_JUMP };
/* jump is a press edge, not a held key. */
int move_body(Body *p,const Motion *m,const Ledge *map,int dx,int jump,int drop);
#endif
