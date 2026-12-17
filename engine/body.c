#include "body.h"

/* One-way ledges. Sweep from the old feet to the new feet to catch fast falls. */
int move_body(Body *p,const Motion *m,const Ledge *map,int dx,int jump,int drop)
{
    int old=p->y,i,launched=0;
    if(p->floor>=0) p->grace=m->grace_ticks;
    else if(p->grace) p->grace--;
    if(jump) p->buffer=m->buffer_ticks;
    else if(p->buffer) p->buffer--;
    if(p->buffer && p->grace){
        if(drop && p->floor>=0 && map[p->floor].y<m->solid_y){
            old=++p->y;
            p->vy=6;
        }else{
            p->vy=-m->jump_speed;
            launched=GROUND_JUMP;
        }
        p->buffer=p->grace=0;
    }else if(jump && !drop && m->air_speed && !p->air_used && p->floor<0){
        p->vy=-m->air_speed;
        p->buffer=0;
        p->air_used=1;
        launched=AIR_JUMP;
    }
    p->x+=dx;
    if(p->x<m->min_x) p->x=m->min_x;
    if(p->x>m->max_x) p->x=m->max_x;
    p->vy+=m->gravity;
    if(p->vy>m->max_fall) p->vy=m->max_fall;
    p->frac+=p->vy;
    p->y+=p->frac>>2;
    p->frac&=3;
    if(p->y<m->min_y){p->y=m->min_y;p->frac=p->vy=0;}
    p->floor=-1;
    if(p->vy<0) return launched;
    for(i=0;i<MAX_LEDGES && map[i].w;i++){
        const Ledge *r=map+i;
        if(p->x>=r->x-m->foot_radius && p->x<=r->x+r->w+m->foot_radius && old<=r->y && p->y>=r->y){
            p->y=r->y;
            p->frac=p->vy=0;
            p->floor=i;
            p->air_used=0;
        }
    }
    return launched;
}
