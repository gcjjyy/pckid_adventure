#include <assert.h>
#include <stdio.h>
#include "world.h"
#include "music.h"
#include "camera.h"

static int sound;
void music_fx(int id) { sound=id; }

static void high_jump(void)
{
    World w;
    Body *p=&w.kid;
    int i,vy,peak;
    world_init(&w,0,0,HEARTS);
    p->floor=3;
    p->x=270;
    p->y=w.room->ledge[p->floor].y;
    assert(p->y==84);
    peak=p->y;
    for(i=0;i<34;i++){
        vy=p->vy;
        assert(world_step(&w,i==0 || i==16 ? JUMP : 0)==PLAYING);
        if(i!=0 && i!=16) assert(p->vy==vy+w.motion.gravity);
        assert(p->y+camera_rise(p->y)>=72);
        if(p->y<peak) peak=p->y;
    }
    assert(peak<0 && p->vy>0);
    for(i=0;i<40 && p->floor<0;i++) world_step(&w,0);
    assert(p->floor==3 && p->y==84 && !p->air_used);
    world_step(&w,JUMP|DROP);
    assert(p->floor<0 && p->vy>0 && !p->air_used);
}

static void spring(void)
{
    World w;
    int i;
    world_init(&w,ROOMS_PER_STAGE,0,HEARTS);
    w.kid.x=w.room->spring.x;
    w.kid.air_used=1;
    world_step(&w,0);
    assert(w.kid.vy==-44 && !w.kid.air_used);
    for(i=0;i<22;i++) world_step(&w,0);
    assert(w.kid.vy==0 && w.kid.y<64);
    world_step(&w,JUMP);
    assert(w.kid.vy<0 && w.kid.air_used && w.lift);
}

int main(void)
{
    World w;
    Body *p=&w.kid;
    int i,y;
    world_init(&w,0,0,HEARTS);
    world_step(&w,JUMP);
    assert(p->vy==-30 && sound==FX_JUMP);
    for(i=0;i<16;i++) world_step(&w,0);
    assert(p->vy>=0 && p->y==116);
    y=p->y;
    world_step(&w,JUMP);
    assert(p->vy<0 && p->y<y && sound==FX_AIR);
    world_step(&w,0);
    y=p->vy;
    world_step(&w,JUMP);
    assert(p->vy==y+w.motion.gravity);
    for(i=0;i<50 && p->floor<0;i++) world_step(&w,0);
    assert(p->floor>=0 && p->y==176);
    world_step(&w,JUMP);
    assert(p->vy==-30 && sound==FX_JUMP);
    for(i=0;i<20;i++) world_step(&w,0);
    world_step(&w,JUMP);
    assert(p->vy<0);
    high_jump();
    spring();
    puts("Double jump, no third jump, high arc, drop, spring and landing OK.");
    return 0;
}
