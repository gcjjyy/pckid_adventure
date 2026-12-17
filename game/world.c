#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "music.h"

int boss_health(const Room *r)
{
    if(r==&rooms[LAST]) return KING_HP;
    if(r->guard==HACHYA) return HACHYA_HP;
    return r->guard?GUARD_HP:0;
}

/* Simulation runs at 35 Hz, with no file, clock, video or keyboard dependencies. */
void world_init(World *w,int index,int count,int hp)
{
    static const Motion run={18,0,-160,176,6,32,2,32,4,4,28};
    static const int health[]={0,1,2,3,2,2,4};
    int i;
    memset(w,0,sizeof(*w));
    w->number=index;
    w->room=&rooms[index];
    w->count=count;
    w->motion=run;
    w->motion.max_x=w->room->width-18;
    w->hp=hp;
    w->kid.x=32;
    w->kid.y=176;
    w->face=1;
    for(i=0;i<MOBS;i++){
        const Spawn *p=w->room->foe+i;
        w->enemy[i].hp=health[p->kind];
        w->enemy[i].x=p->x;
        w->enemy[i].y=p->y;
    }
    if(index==LAST || w->room->guard){
        w->boss.x=w->room->width-52;
        w->boss.y=w->room->guard==BAT?92:(w->room->guard==BEE?160:176);
        w->boss.hp=boss_health(w->room);
        w->engaged=index==LAST;
        w->boss_dir=-1;
    }
}

int star_ready(const World *w)
{
    return !w->boss.hp && (!w->room->bell.x || (w->rang&1)) &&
           (!w->room->bell2.x || (w->rang&2));
}

static void flash(World *w,int x,int y,int fx)
{
    w->burst=9; w->bx=x; w->by=y;
    music_fx(fx);
}

static void hurt(World *w)
{
    if(w->inv) return;
    --w->hp;
    w->inv=HURT_TICKS;
    flash(w,w->kid.x,w->kid.y-20,FX_HURT);
}

static int near_kid(const World *w,int x,int y,int rx,int ry)
{
    return abs(w->kid.x-x)<rx && abs(w->kid.y-20-y)<ry;
}

static void fire(World *w,int x,int y,int vx,int vy,int type)
{
    int i;
    for(i=0;i<SHOTS;i++) if(!w->shots[i].type){
        Shot *q=w->shots+i;
        q->type=type;
        q->x=x; q->y=y;
        q->vx=vx; q->vy=vy;
        return;
    }
}

static int ring(World *w,const Shot *s,const Point *p,int bit)
{
    if(!p->x || (w->rang&bit) || abs(s->x-p->x)>=13 || abs(s->y-p->y)>=14)
        return 0;
    w->rang|=bit;
    flash(w,p->x,p->y,FX_GEM);
    return 1;
}

static void bullets(World *w)
{
    int i,j;
    Enemy *b=&w->boss;
    const Room *r=w->room;
    int rx=r->guard?21:17,ry=r->guard==HACHYA?27:(r->guard?21:33);
    for(i=0;i<SHOTS;i++){
        Shot *s=w->shots+i;
        if(!s->type) continue;
        s->x+=s->vx;
        s->y+=s->vy;
        if(s->x<0 || s->x>r->width || s->y< -180 || s->y>200 ||
           (w->number!=LAST && abs(s->x-w->kid.x)>208)){
            s->type=0;
            continue;
        }
        if(s->type!=1){
            if(near_kid(w,s->x,s->y,13,19)){
                hurt(w); s->type=0;
            }
        }else if(ring(w,s,&r->bell,1) || ring(w,s,&r->bell2,2)){
            s->type=0;
        }else if(w->engaged && b->hp && abs(s->x-b->x)<rx && abs(s->y-b->y+ry)<ry){
            if(!b->flash){
                b->hp--;
                b->flash=5;
                flash(w,s->x,s->y,b->hp?FX_HIT:FX_BOOM);
            }
            s->type=0;
        }else for(j=0;j<MOBS;j++){
            Enemy *e=w->enemy+j;
            if(e->hp && abs(s->x-e->x)<16 && abs(s->y-e->y+15)<15){
                --e->hp;
                e->flash=4;
                flash(w,s->x,s->y,e->hp?FX_HIT:FX_BOOM);
                s->type=0;
                break;
            }
        }
    }
}

static int triangle(unsigned t,int r)
{
    int n=(t+r)%(r*4);
    return (n>2*r?4*r-n:n)-r;
}

static void mobs(World *w)
{
    int j;
    for(j=0;j<MOBS;j++){
        const Spawn *p=w->room->foe+j;
        Enemy *e=w->enemy+j;
        unsigned t=w->time+17*j;
        int step;
        if(!e->hp || abs(p->x-w->kid.x)>210+p->range) continue;
        if(e->flash) --e->flash;
        switch(p->kind){
        case TURRET:
            if(w->time%68==51)
                fire(w,e->x,e->y-15,e->x>w->kid.x?-3:3,0,3);
            break;
        case BEE:
            e->x=p->x+triangle(t*2,p->range);
            e->y=p->y+triangle(t,18);
            if(t%54==36) fire(w,e->x,e->y,0,3,2);
            break;
        case MUSHROOM:
            e->x=p->x+triangle(t,p->range);
            step=t&63;
            e->y=p->y-(step<32?step*(32-step)/5:0);
            break;
        case KNIGHT:
            /* Rest at the two ends of the patrol before dashing back. */
            step=triangle(t,24)*3;
            if(step>p->range) step=p->range;
            if(step< -p->range) step= -p->range;
            e->x=p->x+step;
            break;
        default:
            e->x=p->x+triangle(t,p->range);
            if(p->kind==BAT) e->y=p->y+triangle(t,14);
        }
        if(near_kid(w,e->x,e->y-14,21,27)){
            if(w->kid.vy>0 && w->kid.y<=e->y-15 && p->kind!=TURRET){
                e->hp=0; w->kid.vy=-23; w->kid.grace=0;
                flash(w,e->x,e->y-12,FX_BOOM);
            }else hurt(w);
        }
    }
}

/* The collar chimes twice, then Hachya pounces and sprints back. */
static void hachya(World *w)
{
    Enemy *b=&w->boss;
    int t=w->age;
    switch(w->phase){
    case 0:
        if(t==12 || t==28){
            fire(w,b->x-18,b->y-23,-4,t==12?0:-1,4);
            music_fx(FX_GEM);
        }
        if(t==44){w->phase=1;w->age=0;}
        break;
    case 1:
        b->x-=4;
        b->y=176-t*(44-t)/6;
        if(t==44){
            w->phase=2;w->age=0;w->boss_dir=1;
            flash(w,b->x,163,FX_BOOM);
        }
        break;
    case 2:
        if(t==14){w->phase=3;w->age=0;}
        break;
    case 3:
        b->x+=4;
        if(t==44){w->phase=0;w->age=0;w->boss_dir=-1;}
    }
    if(near_kid(w,b->x,b->y-27,26,39)) hurt(w);
}

static void guardian(World *w)
{
    Enemy *b=&w->boss;
    int end=w->room->width-52;
    if(!b->hp) return;
    if(!w->engaged){
        /* Wait until the player and guard can see each other. */
        if(w->kid.x>=end-122 && w->kid.y>=64) w->engaged=1;
        return;
    }
    if(b->flash) b->flash--;
    if(w->kid.x<end-300) return;
    ++w->age;
    if(w->room->guard==HACHYA){
        hachya(w);
        return;
    }else if(w->room->guard==BAT){
        /* Swoop through the centre, then fire a pair of echo shots. */
        int t=w->age;
        b->x+=4*w->boss_dir;
        b->y=92+t*(44-t)/6;
        if(t==44){
            w->age=0;
            fire(w,b->x,b->y-14,-3*w->boss_dir,0,3);
            fire(w,b->x,b->y-14,-3*w->boss_dir,2,3);
        }
    }else if(w->room->guard==BEE){
        b->x+=2*w->boss_dir;
        b->y=160-abs(triangle(w->age,30))*2;
        if(w->age%48==30){
            fire(w,b->x,b->y-18,-3,1,2);
            fire(w,b->x,b->y-18,0,3,2);
            fire(w,b->x,b->y-18,3,1,2);
        }
    }else if(w->age>20){
        b->x+=w->boss_dir*4;
    }
    if((b->x<=end-176 && w->boss_dir<0) || (b->x>=end && w->boss_dir>0)){
        w->boss_dir=-w->boss_dir;
        if(w->room->guard==KNIGHT){
            w->age=0;
            fire(w,b->x,166,b->x<w->kid.x?4:-4,0,3);
            flash(w,b->x,166,FX_BOOM);
        }
    }
    if(near_kid(w,b->x,b->y-21,27,34)) hurt(w);
}

static void emperor(World *w)
{
    Enemy *b=&w->boss;
    int rage=b->hp<=KING_HP/2,d=w->boss_dir,speed=rage?6:5;
    if(b->flash) b->flash--;
    ++w->age;
    switch(w->phase){
    case 0: { /* Two jumps with a ground volley between them. */
        int hop=(w->age+44)%54;
        b->y=hop<42?176-hop*(42-hop)/8:176;
        if(w->throw_ticks) --w->throw_ticks;
        if(w->age==24 || w->age==52 || (rage && w->age==81)){
            int x=b->x+d*20,y=b->y-36;
            w->throw_ticks=8;
            fire(w,x,y,d*3,0,2);
            fire(w,x,y,d*3,1,2);
            if(rage) fire(w,x,y,d*3,-1,2);
            music_fx(FX_SHOOT);
        }
        if(w->age==108){w->phase=1;w->age=0;}
        break;
    }
    case 1:
        if(w->age>=(rage?19:28)){w->phase=2;w->age=0;music_fx(FX_BOOM);}
        break;
    case 2:
        b->x+=speed*d;
        if(b->x<=52 || b->x>=268){
            b->x=d<0?52:268;
            w->boss_dir=-d;
            w->phase=3; w->age=0;
            flash(w,b->x,157,FX_BOOM);
        }
        break;
    case 3:
        if(w->age==30){w->phase=0;w->age=0;}
    }
    if(near_kid(w,b->x,b->y-33,24,45)) hurt(w);
}

static void collect(World *w)
{
    int j;
    const Room *r=w->room;
    if(!w->star && star_ready(w) && near_kid(w,r->star.x,r->star.y,18,25)){
        w->star=1;
        flash(w,r->star.x,r->star.y,FX_DOOR);
    }
    if(!w->rescued && r->npc.x && near_kid(w,r->npc.x,r->npc.y-14,20,26)){
        w->rescued=1;
        w->hp=HEARTS;
        w->inv=RESCUE_TICKS;
        flash(w,r->npc.x,r->npc.y-14,FX_SELECT);
    }
    for(j=0;j<3;j++){
        Point a=r->gem[j];
        if(!(w->gems&(1<<j)) && near_kid(w,a.x,a.y,16,23)){
            w->gems|=1<<j;
            ++w->count;
            if(w->hp<HEARTS) ++w->hp;
            flash(w,a.x,a.y,FX_GEM);
        }
    }
}

int world_step(World *w,int keys)
{
    Body *p=&w->kid;
    const Room *r=w->room;
    int launch;
    int dir=!!(keys&GO_RIGHT)-!!(keys&GO_LEFT);
    ++w->time;
    if(w->burst) w->burst--;
    if(w->inv) w->inv--;
    if(w->delay) w->delay--;
    if(dir) w->face=dir;
    w->walk=dir?(w->walk+1)&15:0;
    if(w->lift) --w->lift;
    launch=move_body(p,&w->motion,r->ledge,dir*3,keys&JUMP,keys&DROP);
    if(launch==AIR_JUMP){
        w->lift=10;
        w->lift_x=p->x;
        w->lift_y=p->y+6;
        music_fx(FX_AIR);
    }else if(launch==GROUND_JUMP) music_fx(FX_JUMP);
    if(p->y>211){ w->hp=0; music_fx(FX_HURT); return DEAD; }
    if(r->spring.x && p->floor>=0 && p->y==r->spring.y && abs(p->x-r->spring.x)<16){
        p->vy=-44; p->floor=-1; p->grace=0; p->buffer=0;
        music_fx(FX_JUMP);
    }
    if((keys&FIRE) && !w->delay){
        fire(w,p->x+w->face*15,p->y-19,w->face*7,0,1);
        w->delay=8;
        music_fx(FX_SHOOT);
    }
    if(w->number==LAST) emperor(w);
    else{
        if(r->spikes.w && p->y>r->spikes.y-9 && p->x>r->spikes.x-5 &&
           p->x<r->spikes.x+r->spikes.w+5) hurt(w);
        mobs(w);
        if(r->guard) guardian(w);
        collect(w);
    }
    bullets(w);
    if(!w->hp) return DEAD;
    if(w->number==LAST) return w->boss.hp?PLAYING:CLEARED;
    if(w->star && near_kid(w,r->gate.x,r->gate.y-21,18,27)) return CLEARED;
    return PLAYING;
}
