#include <assert.h>
#include <stdio.h>
#include "camera.h"
#include "world.h"

/* Replay every recorded direction, including backtracking, through the same
 * camera used by DOS. Require both camera limits and all three depth planes. */
void music_fx(int id) { (void)id; }

/* Stay still through two complete cycles, including the return sprint. */
static void check_hachya(void)
{
    World w;
    int i,j,start;
    world_init(&w,3*ROOMS_PER_STAGE-1,0,HEARTS);
    assert(w.room->guard==HACHYA && w.boss.hp==HACHYA_HP);
    start=w.boss.x;
    w.kid.x=start-150;
    for(i=0;i<50;i++) assert(world_step(&w,FIRE)==PLAYING);
    assert(!w.engaged && w.boss.hp==HACHYA_HP);

    world_init(&w,w.number,0,HEARTS);
    w.kid.x=start-100;
    w.inv=400;
    assert(world_step(&w,0)==PLAYING && w.engaged);
    for(i=0;i<2;i++){
        int waves=0,phases=0,peak=176;
        for(j=0;j<146;j++){
            int s;
            assert(world_step(&w,0)==PLAYING);
            phases|=1<<w.phase;
            if(w.boss.y<peak) peak=w.boss.y;
            for(s=0;s<SHOTS;s++)
                if(w.shots[s].type==4 && w.shots[s].x==start-22) ++waves;
        }
        assert(waves==2 && phases==15 && peak<110);
        assert(w.boss.x==start && w.boss.y==176 && w.boss_dir==-1);
    }
}

int main(void)
{
    static const int guards[STAGES]={BEE,KNIGHT,HACHYA,BAT,0};
    static const int boss_hp[STAGES]={20,20,45,20,28};
    FILE *f=fopen("dist/DEMO.KEY","rb");
    int hp=HEARTS,jumps=0;
    int i,count=0,stars=0,pets=0,bells=0,total=0;
    assert(f);
    assert(ROOMS==20);
    check_hachya();
    for(i=0;i<ROOMS;i++){
        Camera c;
        World w;
        int max_x=0,status,arena=(i+1)%ROOMS_PER_STAGE==0,encounters;
        world_init(&w,i,count,hp);
        assert(w.hp==hp);
        assert(w.room->guard==(arena ? guards[i/ROOMS_PER_STAGE] : 0));
        assert(w.boss.hp==(arena ? boss_hp[i/ROOMS_PER_STAGE] : 0));
        assert(w.engaged==(i==LAST));
        encounters=w.engaged;
        camera_init(&c,w.room->width,320,142);
        do{
            int key=fgetc(f);
            int old=c.x,engaged=w.engaged;
            assert(key>=0 && key<32);
            status=world_step(&w,key);
            if(w.lift==10) ++jumps;
            assert(w.kid.y>w.motion.min_y);
            assert(w.kid.y+camera_rise(w.kid.y)>=72);
            if(!engaged && w.engaged) ++encounters;
            if(!w.engaged) assert(w.boss.hp==boss_health(w.room));
            camera_follow(&c,w.kid.x);
            assert(c.x>=0 && c.x<=w.room->width-320);
            assert(c.x-old>=-3 && c.x-old<=3);
            assert(w.kid.x>=c.x && w.kid.x<c.x+320);
            assert(c.x/6<=160);
            if(c.x>max_x) max_x=c.x;
            ++total;
        }while(status==PLAYING);
        assert(status==CLEARED);
        assert(encounters==arena);
        assert(!w.boss.hp && star_ready(&w));
        assert(max_x==w.room->width-320);
        if(i!=LAST) assert(max_x/6>0 && max_x/6<max_x/2 && max_x/2<max_x);
        hp=w.hp;
        count=w.count;
        stars+=w.star;
        pets+=w.rescued;
        bells+=(w.rang&1)+(w.rang>>1);
    }
    assert(jumps>0);
    printf("%d double jumps, carried HP through 20 rooms.\n",jumps);
    assert(fgetc(f)==EOF);
    assert(count==57 && stars==19 && pets==19 && bells==26);
    fclose(f);
    printf("Camera bounds, depth, all goals and %d replay frames OK.\n",total);
    return 0;
}
