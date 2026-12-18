/* 실제 게임 로직으로 입력 경로를 탐색해 DOS에서 재생할 수 있게 저장한다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "music.h"

void music_fx(int id) { (void)id; }

enum { HOLD=4, HASH_BITS=18, TABLE=1<<HASH_BITS, LIMIT=TABLE/2 };
typedef struct { World w; int parent,keys; } Node;
static Node queue[LIMIT];
static struct { unsigned key; int hp; } best[TABLE];

/* 위치와 속도를 8단위로 묶는다. 같은 조건에서는 체력이 높을 때만 재탐색한다. */
static int visit(const World *w)
{
    const Body *p=&w->kid;
    const Room *r=w->room;
    unsigned goal=w->gems | (w->star<<3) | (w->rang<<4) | (w->rescued<<6);
    unsigned velocity=p->floor>=0 ? 0 : 1+(p->vy+64)/8;
    unsigned height=(p->y+160)/8;
    unsigned progress=goal*(boss_health(r)+1)+w->boss.hp;
    unsigned key=(((progress*160+p->x/8)*48+height)*16+velocity)*2+p->air_used;
    unsigned slot=(key*2654435761u)>>(32-HASH_BITS);
    /* 목표물을 화면 반 너비 이상 지나쳤다면 해당 경로는 생략한다. */
    int behind=p->x-160;
    if(w->number!=LAST){
        /* 긴 중간보스전에서는 방 끝의 한 화면 안에서만 회피 경로를 찾는다. */
        if(w->engaged && w->boss.hp && p->x<r->width-320) return 0;
        for(int i=0;i<3;i++)
            if(!(w->gems & (1<<i)) && r->gem[i].x<behind) return 0;
        if(!w->star && r->star.x<behind) return 0;
        if(!w->rescued && r->npc.x && r->npc.x<behind) return 0;
        if(!(w->rang&1) && r->bell.x && r->bell.x<behind) return 0;
        if(!(w->rang&2) && r->bell2.x && r->bell2.x<behind) return 0;
    }
    while(best[slot].hp && best[slot].key!=key) slot=(slot+1)%TABLE;
    if(best[slot].hp>=w->hp) return 0;
    best[slot].key=key;
    best[slot].hp=w->hp;
    return 1;
}

/* 방향과 발사는 네 프레임 동안 유지하고 점프는 첫 프레임에만 누른다. */
static int input(int keys,int tick)
{
    return tick ? keys & ~(JUMP|DROP) : keys;
}

static void emit(FILE *out,int at,int keys,int ticks)
{
    if(at) emit(out,queue[at].parent,queue[at].keys,HOLD);
    for(int i=0;i<ticks;i++) fputc(input(keys,i),out);
}

static int solve(FILE *out,int room,int *count,int *hp)
{
    static const int dirs[]={GO_RIGHT,GO_LEFT,0};
    static const int jumps[]={0,JUMP,JUMP|DROP};
    int end=1;
    memset(best,0,sizeof best);
    world_init(&queue[0].w,room,*count,*hp);
    for(int at=0;at<end;at++){
        const World *w=&queue[at].w;
        for(int a=0;a<9;a++){
            World next=*w;
            int keys=FIRE|dirs[a%3]|jumps[a/3];
            int status=PLAYING,t=0;
            /* Limit the extra search branch to the apex outside boss fights. */
            if((keys&JUMP) && w->kid.floor<0 && !w->kid.grace &&
               ((keys&DROP) || w->boss.hp || w->kid.air_used || w->kid.vy<0 || w->kid.vy>=8)) continue;
            if((keys&DROP) && w->kid.y>=176) continue;
            while(t<HOLD && status==PLAYING)
                status=world_step(&next,input(keys,t++));
            if(status==CLEARED){
                if(room!=LAST && (!next.star || next.gems!=7)) continue;
                if(next.boss.hp || !star_ready(&next)) continue;
                if(next.room->npc.x && !next.rescued) continue;
                if(next.count!=*count+(room==LAST ? 0 : 3)) return 0;
                *count=next.count;
                *hp=next.hp;
                emit(out,at,keys,t);
                printf("%2d  %3u ticks  HP %d  gems %2d  NPC %d  bells %d  %s\n",
                       room+1,next.time,next.hp,next.count,next.rescued,
                       (next.rang&1)+(next.rang>>1),next.room->name);
                return 1;
            }
            if(status==PLAYING && visit(&next)){
                if(end==LIMIT){ fprintf(stderr,"Queue limit\n"); return 0; }
                queue[end++]=(Node){next,at,keys};
            }
        }
    }
    return 0;
}

int main(void)
{
    const char *path="build/route.bin";
    int count=0,hp=HEARTS;
    FILE *out=fopen(path,"wb");
    if(!out){ perror(path); return EXIT_FAILURE; }
    for(int room=0;room<ROOMS;room++){
        if(!solve(out,room,&count,&hp)){
            fprintf(stderr,"No complete route for %s\n",rooms[room].name);
            fclose(out);
            remove(path);
            return EXIT_FAILURE;
        }
    }
    if(fclose(out)){ perror(path); return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}
