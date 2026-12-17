#include <stdio.h>
#include <stdlib.h>
#include "video.h"
#include "camera.h"
#include "text.h"
#include "art.h"
#include "draw.h"

static const char *scenes[]={"SCENE0.VGA","SCENE1.VGA","SCENE2.VGA","SCENE3.VGA"};
static const signed char bob[16]={0,1,1,2,2,2,1,1,0,-1,-1,-2,-2,-2,-1,-1};

static void label(int x,int y,int color,const char *s)
{
    text_draw(base,x+1,y+1,1,s);
    text_draw(base,x,y,color,s);
}
static void center(int x,int y,int color,const char *s)
{
    label(x-text_width(s)/2,y,color,s);
}
static void panel(int x,int y,int w,int h)
{
    box(base,x+2,y+3,w,h,1);
    box(base,x,y,w,h,1);
    box(base,x+1,y+1,w-2,h-2,35);
    box(base,x+2,y+2,w-4,h-4,38);
    box(base,x+3,y+3,w-6,2,37);
    box(base,x+3,y+3,3,3,33);
    box(base,x+w-6,y+3,3,3,33);
    box(base,x+3,y+h-6,3,3,35);
    box(base,x+w-6,y+h-6,3,3,35);
}
int draw_title(int saved,int save_error)
{
    if(!backdrop(scenes[0])) return 0;
    center(82,9,33,"PCKID'S ADVENTURE");
    panel(6,111,155,saved?54:39);
    center(88,117,16,"ENTER  모험 시작");
    if(saved) center(88,132,33,"C  이어하기");
    center(88,saved?147:132,7,"F1  조작법");
    box(base,6,166,208,16,1);
    if(save_error) center(110,167,23,"저장 실패! 디스크 확인");
    else center(110,167,8,"D 시범 플레이  ESC 끝내기");
    box(base,0,182,320,18,1);
    box(base,0,182,320,1,35);
    center(160,185,33,"만든이 QuickBASIC 4.5(gcjjyy@gmail.com)");
    refresh();
    return 1;
}
void draw_stars(unsigned t)
{
    int i;
    for(i=0;i<6;i++){
        int phase=(t/3+i*4)%23;
        if(phase<5)
            stamp(frame,S_SHINE0+(2-abs(phase-2))*2,(i*103+5)%300,6+(i*51)%103);
    }
    stamp(frame,S_SHINE1,10+bob[(t>>1)&15],118);
}

void draw_pause(int paused,int muted)
{
    if(!paused) box(base,0,0,320,200,1);
    panel(20,5,280,189);
    center(160,14,16,paused?"잠시 멈춤    PAUSE":"모험 안내    HOW TO PLAY");
    center(160,36,7,"별을 얻으면 출구가 열려요!");
    center(160,54,33,"보석은 체력 +1   토끼는 무적 3초");
    center(160,76,7,"좌우 이동   Z 점프   X 별 쏘기");
    center(160,94,7,"아래 + Z  발판 내려가기");
    center(160,112,7,"빨간 발판을 밟으면 높이 점프!");
    center(160,130,40,"분홍 종에 X를 쏘면 별이 풀려요");
    center(160,150,16,muted?"M 소리 켜기":"M 소리 끄기");
    center(160,170,33,paused?"P 계속하기    ESC 타이틀":"ENTER 돌아가기");
    refresh();
}

void draw_info(int n)
{
    static const char *title[]={
        "STAGE 1   바람의 언덕","STAGE 2   수정 동굴","STAGE 3   별빛 시계탑",
        "FINAL   대왕 하늘소"
    };
    static const char *first[]={
        "하늘소가 별을 몽땅 훔쳐 갔어!",
        "별빛이 동굴 안으로 이어져.",
        "째깍째깍, 자정이 다가와!",
        "이 별은 내 시계탑의 태엽이다!"
    };
    static const char *second[]={
        "별을 찾아 멈춘 풍차를 돌리자.",
        "용수철로 높은 곳까지 뛰어 보자!",
        "두 종을 울려야 별이 풀려나!",
        "돌진을 피하고 X로 반격하자!"
    };
    int i=n==LAST?3:n/4;
    panel(20,38,280,122);
    center(160,47,16,title[i]);
    center(160,70,7,first[i]);
    center(160,89,7,second[i]);
    if(!i) center(160,110,33,"좌우 이동   Z 점프   X 공격");
    if(i==1 || i==2) center(160,110,40,"X로 분홍 종을 맞혀 별을 구하자!");
    center(160,135,16,"ENTER   출발!");
    refresh();
}


static Camera cam;
static int stage,prev_hp,prev_count,prev_goal;
static const char *strips[]={"SCENE1.PAN","SCENE2.PAN","SCENE3.PAN"};

int draw_init(void)
{
    int i;
    if(!sprite_bank("ACTOR.PAK",S_KID0) || !sprite_bank("FOES.PAK",S_FOE0)) return 0;
    for(i=S_TILE0;i<=S_TILE23;i++) if(!preload_tile(i)) return 0;
    return 1;
}

static void scenery(const World *w)
{
    static const int size[]={84,76,92,69,76,86,84,71};
    static const int pattern[3][5]={{0,1,2,0,1},{3,4,5,3,4},{6,7,6,7,6}};
    int n=w->number%4;
    int x=48-(cam.x>>1)-n*61;
    int i=0,prop;
    /* Far vista 1:6, middle props 1:2, terrain 1:1. No wrap at map edges. */
    scroll_frame(w->number==LAST?132:cam.x/6);
    if(w->number==LAST) return;
    while(x<320){
        prop=pattern[stage][(i+n)%5];
        if(x+size[prop]>0) stamp(frame,S_PROP0+prop,x,182-size[prop]+(i&1)*7);
        x+=i&1?211:178;
        ++i;
    }
}

static void terrain(const Room *r)
{
    const Ledge *p=r->ledge;
    int i,j,start,end,id,top=S_TILE0+stage*8;
    for(i=0;i<MAX_LEDGES && p->w;i++,p++){
        start=p->x-cam.x;
        end=start+p->w;
        if(end<=0 || start>=320) continue;
        if(start<0) start=-(cam.x&15);
        if(end>320) end=320;
        for(j=start;j<end;j+=16){
            id=top+(((j+cam.x)>>4)&3);
            tile16(id,j,p->y);
            if(p->y==176) tile16(id+4,j,192);
        }
        if(p->y!=176) box(frame,start,p->y+15,end-start,1,1);
        if(p->y!=176 && p->w>=64 && i%3==1){
            int x=p->x+5;
            if(abs(x-r->gate.x)>36 && abs(x-r->npc.x)>33 && abs(x-r->star.x)>27 &&
               abs(x-r->bell.x)>28 && abs(x-r->bell2.x)>28)
                stamp(frame,S_FLOWER+stage,x-cam.x,p->y-15-4*stage);
        }
    }
    if(r->spring.x) stamp(frame,S_SPRING,r->spring.x-12-cam.x,r->spring.y-13);
    for(i=0;i<r->spikes.w;i+=16)
        stamp(frame,S_SPIKES,r->spikes.x+i-cam.x,r->spikes.y-12);
}

static void hearts(int hp)
{
    int i;
    for(i=0;i<HEARTS;i++) stamp(frame,S_HEART0+(i>=hp),2+i*14,3);
}

static void status(const World *w)
{
    static const char *words[]={"BELL","STAR","BOSS","EXIT","1/2","0/2"};
    static const int shades[]={40,16,23,25,40,40};
    int goal=1,target=w->room->star.x,sign,key;
    const Room *r=w->room;
    if(w->hp!=prev_hp){hearts(w->hp);prev_hp=w->hp;}
    if(w->count!=prev_count){
        char num[8];
        sprintf(num,"%02d/33",w->count);
        box(frame,277,1,41,16,1);
        text_draw(frame,277,2,7,num);
        prev_count=w->count;
    }
    if(w->star){goal=3;target=r->gate.x;}
    else if(r->bell.x && !(w->rang&1)){
        goal=r->bell2.x?(w->rang?4:5):0;target=r->bell.x;
    }else if(r->bell2.x && !(w->rang&2)){goal=4;target=r->bell2.x;}
    else if(w->boss.hp){goal=2;target=w->boss.x;}
    sign=target<cam.x?-1:(target>=cam.x+320?1:0);
    key=goal*3+sign;
    if(prev_goal!=key){
        box(frame,211,1,48,16,1);
        text_draw(frame,219,2,shades[goal],words[goal]);
        if(sign) text_draw(frame,sign>0?251:211,2,shades[goal],sign>0?">":"<");
        prev_goal=key;
    }
    if(w->boss.hp && w->boss.x-cam.x<350){
        int length=w->boss.hp*114/(r->guard?GUARD_HP:KING_HP);
        box(frame,101,21,118,6,1);
        box(frame,103,23,114,2,3);
        box(frame,103,23,length,2,22);
    }
}

int draw_room(const World *w)
{
    char name[64];
    stage=w->number/4;
    if(!backdrop(scenes[stage+1]) || !panorama(strips[stage])) return 0;
    camera_init(&cam,w->room->width,320,142);
    box(base,0,0,320,17,1);
    box(base,0,17,320,1,35);
    sprintf(name,"%d-%d %s",stage+1,w->number%4+1,w->room->name);
    center(141,2,16,name);
    stamp(base,S_GEM0,262,2);
    prev_hp=prev_count=prev_goal=-2;
    refresh();
    return 1;
}

static void bell(Point p,int b,int alt)
{
    int x=p.x-cam.x;
    if(!p.x || x< -15 || x>335) return;
    stamp(frame,S_BELL,x-10,p.y-10+b);
    stamp(frame,S_SHINE0+alt*2,x+3,p.y-12);
}
static void items(const World *w,int b,int alt)
{
    const Room *r=w->room;
    int x=r->gate.x-cam.x,i;
    if(x<338){
        stamp(frame,S_GATE0+w->star,x-16,r->gate.y-40);
        if(w->star) stamp(frame,S_SHINE1,x-5+b,r->gate.y-25-b);
    }
    x=r->star.x-cam.x;
    if(!w->star && x>=-14 && x<334){
        stamp(frame,S_STAR,x-8,r->star.y-8+b);
        if(!star_ready(w)) stamp(frame,S_SEAL,x-12,r->star.y-12);
        else stamp(frame,S_SHINE0+alt*2,x+b+1,r->star.y-13);
    }
    if(!(w->rang&1)) bell(r->bell,b,alt);
    if(!(w->rang&2)) bell(r->bell2,b,alt);
    if(!w->rescued && r->npc.x){
        int nx=r->npc.x-14-cam.x;
        stamp(frame,S_RABBIT,nx,r->npc.y-28);
        if(nx>=-28 && nx<320)
            stamp(frame,S_HEART0,nx+8,r->npc.y-43+b);
    }
    for(i=0;i<3;i++) if(!(w->gems&(1<<i)))
        stamp(frame,S_GEM0+((w->time/6+i)%3),r->gem[i].x-6-cam.x,r->gem[i].y-6+b);
}

static void enemies(const World *w)
{
    const Room *r=w->room;
    const Enemy *king=&w->boss;
    int i,a,x,pose;
    for(i=0;i<MOBS;i++){
        const Enemy *e=w->enemy+i;
        x=e->x-cam.x;
        if(!e->hp || (e->flash&2) || x< -16 || x>336) continue;
        a=r->foe[i].kind;
        pose=(w->time>>(a==BEE||a==BAT?2:3))&1;
        if(a==TURRET){
            pose=w->time%78>=40 && w->time%78<54;
            if(pose) stamp(frame,S_SHINE1,x-5,e->y-35);
        }
        if(a==MUSHROOM) pose=e->y!=r->foe[i].y;
        stamp(frame,S_FOE0+(a-1)*4+pose*2+(e->x<w->kid.x),x-16,e->y-30);
    }
    x=king->x-cam.x;
    if(!king->hp || (king->flash&2) || x>364) return;
    if(r->guard){
        int k=r->guard==BEE?0:4;
        stamp(frame,S_GUARD0+k+((w->time>>2)&1)*2+(w->boss_dir>0),x-24,king->y-44);
    }else{
        pose=0;
        if(w->phase==0) pose=w->throw_ticks?2:(king->y<176);
        if(w->phase==1){
            pose=3;
            for(i=1;i<=4;i++) stamp(frame,S_SHOT1,x+i*w->boss_dir*46-5,160);
        }
        if(w->phase==2) pose=4+((w->age>>2)&1);
        stamp(frame,S_KING0+pose*2+(w->boss_dir>0),x-32,king->y-74);
    }
}

void draw_actors(const World *w)
{
    const Body *p=&w->kid;
    int i,pose,b=bob[(w->time>>1)&15],alt=(w->time>>3)&1;
    int x;
    camera_follow(&cam,p->x);
    scenery(w);
    terrain(w->room);
    status(w);
    if(w->number!=LAST) items(w,b,alt);
    enemies(w);
    for(i=0;i<SHOTS;i++){
        const Shot *s=w->shots+i;
        if(s->type && s->y>18)
            stamp(frame,S_SHOT0+(s->type-1)*2,s->x-5-cam.x,s->y-5);
    }
    x=p->x-cam.x;
    pose=(w->time&127)>117;
    if(w->walk) pose=2+(w->time/3)%6;
    if(p->floor<0) pose=p->vy<0?8:9;
    else if(w->delay>5 && !w->walk) pose=10;
    if(w->inv>45 && w->inv<=53 && w->hp<HEARTS) pose=11;
    if(w->hp==HEARTS || w->inv<1 || !(w->inv&2))
        stamp(frame,S_KID0+pose*2+(w->face<0),x-20,p->y-44);
    if(w->inv && w->hp==HEARTS){
        stamp(frame,S_SHINE0+alt*2,x-23+b,p->y-27+b*3);
        stamp(frame,S_SHINE0+(1-alt)*2,x+14-b,p->y-28-b*3);
    }
    if(w->burst){
        int d=20-w->burst*2;
        for(i=0;i<4;i++){
            int y=w->by-5+(i&2?d:-d);
            if(y>=18) stamp(frame,S_SHINE0+alt*2,w->bx-5+(i&1?d:-d)-cam.x,y);
        }
    }
}
void draw_again(void)
{
    panel(86,76,148,40);
    center(160,88,16,"한 번 더!  RETRY");
    refresh();
}
void draw_fireworks(unsigned t)
{
    int i;
    for(i=0;i<8;i++){
        unsigned a=t+i*17;
        stamp(frame,S_SHINE0+((a/5)%3)*2, (a*3)%304,172+(i*47+t/2)%18);
    }
    stamp(frame,S_KID8,140,153+bob[t/2%16]);
}

void draw_complete(int gems,int friends)
{
    char result[48];
    box(base,0,0,320,18,1);
    center(160,1,16,"PCKID'S ADVENTURE");
    panel(17,24,286,125);
    center(160,32,16,"모험 성공!   THE END");
    center(160,52,7,"별이 돌아오자 풍차가 다시 돈다.");
    center(160,70,33,"하늘소도 이제 제시간에 잠들겠지?");
    sprintf(result,"구출한 토끼  %02d / 11",friends);
    center(160,89,40,result);
    sprintf(result,"GEMS  %02d / 33    %s",gems,gems==33?"PERFECT!":"CLEAR!");
    center(160,106,16,result);
    center(160,125,7,"ENTER   타이틀로");
    refresh();
}
