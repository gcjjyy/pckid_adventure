#include <assert.h>
#include <stdio.h>
#include "camera.h"
#include "world.h"

/* Replay every recorded direction, including backtracking, through the same
 * camera used by DOS. Require both camera limits and all three depth planes. */
void music_fx(int id) { (void)id; }

int main(void)
{
    FILE *f=fopen("dist/DEMO.KEY","rb");
    int i,count=0,stars=0,pets=0,bells=0,total=0;
    assert(f);
    for(i=0;i<ROOMS;i++){
        Camera c;
        World w;
        int max_x=0,status;
        world_init(&w,i,count);
        camera_init(&c,w.room->width,320,142);
        do{
            int key=fgetc(f);
            int old=c.x;
            assert(key>=0 && key<32);
            status=world_step(&w,key);
            camera_follow(&c,w.kid.x);
            assert(c.x>=0 && c.x<=w.room->width-320);
            assert(c.x-old>=-3 && c.x-old<=3);
            assert(w.kid.x>=c.x && w.kid.x<c.x+320);
            assert(c.x/6<=160);
            if(c.x>max_x) max_x=c.x;
            ++total;
        }while(status==PLAYING);
        assert(status==CLEARED);
        assert(max_x==w.room->width-320);
        if(i!=LAST) assert(max_x/6>0 && max_x/6<max_x/2 && max_x/2<max_x);
        count=w.count;
        stars+=w.star;
        pets+=w.rescued;
        bells+=(w.rang&1)+(w.rang>>1);
    }
    assert(fgetc(f)==EOF);
    assert(count==33 && stars==11 && pets==11 && bells==10);
    fclose(f);
    printf("Camera bounds, depth, all goals and %d replay frames OK.\n",total);
    return 0;
}
