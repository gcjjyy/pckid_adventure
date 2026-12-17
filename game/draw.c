#include <stdio.h>
#include <stdlib.h>
#include "video.h"
#include "camera.h"
#include "text.h"
#include "art.h"
#include "draw.h"
#include "stage.h"

static const char *scenes[]={"SCENE0.VGA","SCENE1.VGA","SCENE2.VGA","SCENE3.VGA",
                             "SCENE4.VGA","SCENE5.VGA"};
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
static void window(Page page,int x,int y,int w,int h)
{
    box(page,x+2,y+3,w,h,1);
    box(page,x,y,w,h,1);
    box(page,x+1,y+1,w-2,h-2,35);
    box(page,x+2,y+2,w-4,h-4,38);
    box(page,x+3,y+3,w-6,2,37);
    box(page,x+3,y+3,3,3,33);
    box(page,x+w-6,y+3,3,3,33);
    box(page,x+3,y+h-6,3,3,35);
    box(page,x+w-6,y+h-6,3,3,35);
}
static void panel(int x,int y,int w,int h)
{
    window(base,x,y,w,h);
}

int draw_title(int saved,int save_error)
{
    if(!backdrop(scenes[0])) return 0;
    center(82,9,33,"PCKID'S ADVENTURE");
    panel(6,111,155,54);
    center(88,117,16,"ENTER  모험 시작");
    if(saved) center(84,132,33,"C  이어하기");
    else center(84,132,33,"F2  코드 입력");
    center(84,147,7,saved?"F1 도움  F2 코드":"F1  조작법");
    box(base,6,166,208,16,1);
    if(save_error) center(110,167,23,"저장 실패! 디스크 확인");
    else center(110,167,8,"D 시범 플레이  ESC 끝내기");
    box(base,0,182,320,18,1);
    box(base,0,182,320,1,35);
    center(160,185,33,"만든이 QuickBASIC, Ospaggi");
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
    center(160,54,33,"보석은 체력 +1   토끼는 무적 2초");
    center(160,76,7,"좌우 이동   Z 점프   X 별 쏘기");
    center(160,94,7,"아래 + Z 내려가기  빨강은 용수철");
    center(160,112,7,"공중에서 Z 한 번 더!  2단 점프");
    center(160,130,40,"분홍 종에 X를 쏘면 별이 풀려요");
    center(160,150,16,muted?"M 소리 켜기":"M 소리 끄기");
    center(160,170,33,paused?"P 계속하기    ESC 타이틀":"ENTER 돌아가기");
    refresh();
}

void draw_code(const char *code,int invalid)
{
    int i,x;
    char digit[2]={0,0};
    panel(20,30,280,140);
    center(160,41,16,"스테이지 코드");
    center(160,61,7,"숫자 키로 네 자리를 입력하세요");
    for(i=0;i<4;i++){
        x=82+i*40;
        box(base,x,83,36,26,1);
        digit[0]=code[i];
        if(digit[0]) center(x+18,89,33,digit);
        box(base,x,107,36,2,invalid?22:(digit[0]?35:16));
    }
    center(160,116,invalid?23:40,invalid?"코드를 다시 확인해 주세요":"코드로 시작하면 저장되지 않아요");
    center(160,143,7,"ENTER 출발   BS 지우기   ESC 취소");
    refresh();
}

/* The same landmarks anchor the road, its stops and the travelling star. */
static const Point stops[]={{-8,120},{37,100},{96,71},{157,110},{218,89},{282,68}};

static Point route_point(int leg,int step)
{
    const Point *a=stops+leg,*b=a+1;
    Point pos;
    pos.x=a->x+(b->x-a->x)*step/32;
    pos.y=a->y+(b->y-a->y)*step/32+step*(32-step)/38;
    return pos;
}

int draw_map(int n,int practice)
{
    static const char *title[]={"바람의 언덕","수정 동굴","별빛 시계탑","어두운 숲길","악마성"};
    static const char *story[]={
        "하늘소가 훔쳐 간 별을 되찾자!",
        "별빛이 동굴 안으로 이어져.",
        "째깍째깍, 자정이 다가와!",
        "숲 너머로 붉은 달이 떠올라.",
        "드디어 하늘소의 성에 도착했어!"
    };
    static const char *hint[]={
        "공중에서 한 번 더 뛰어 봐!",
        "분홍 종에 별탄을 쏘면 봉인이 풀려!",
        "두 종을 모두 울려야 해!",
        "박쥐가 낮게 날 때를 노려!",
        "바닥이 붉게 빛나면 돌진을 피해!"
    };
    int i,j;
    char name[48];
    if(!backdrop("WORLD.VGA")) return 0;
    box(base,0,0,320,21,1);
    box(base,0,20,320,1,35);
    sprintf(name,"STAGE %d",n+1);
    label(10,3,33,name);
    center(153,3,16,title[n]);
    label(237,3,7,"CODE");
    label(277,3,33,stage_code[n]);
    for(i=0;i<STAGES;i++){
        Point p=stops[i+1];
        for(j=4;j<32;j+=4){
            Point dot=route_point(i,j);
            box(base,dot.x-2,dot.y-2,5,5,1);
            box(base,dot.x-1,dot.y-1,3,3,i<=n?17:6);
            box(base,dot.x-1,dot.y-1,2,1,7);
        }
        box(base,p.x-6,p.y-5,13,11,1);
        box(base,p.x-5,p.y-6,11,13,1);
        box(base,p.x-4,p.y-4,9,9,i<=n?18:4);
        box(base,p.x-3,p.y-3,7,6,i<=n?16:6);
        box(base,p.x-2,p.y-2,4,2,7);
    }
    panel(8,132,302,64);
    center(160,139,7,story[n]);
    center(160,156,33,hint[n]);
    center(160,176,16,practice?"연습 모드    ENTER 출발!":"ENTER 출발!");
    refresh();
    draw_route(n,0);
    return 1;
}

void draw_route(int n,unsigned t)
{
    Point p=route_point(n,t<32?t:32);
    int b=bob[(t>>1)&15];
    if(t<32){
        Point tail=route_point(n,t>4?t-4:0);
        stamp(frame,S_SHINE1,tail.x-5,tail.y-6);
    }else{
        stamp(frame,S_SHINE1,p.x-18-b,p.y-6);
        stamp(frame,S_SHINE1,p.x+8+b,p.y-6);
    }
    stamp(frame,S_STAR,p.x-8,p.y-9+b);
}

static Camera cam;
static int stage,prev_hp,prev_count,prev_goal;
static const char *strips[]={"SCENE1.PAN","SCENE2.PAN","SCENE3.PAN","SCENE4.PAN","SCENE5.PAN"};

static int rise;

static void actor(int id,int x,int y)
{
    /* The panorama stays distant as platforms and actors move together. */
    stamp(frame,id,x,y+rise);
}

int draw_init(void)
{
    int i;
    if(!sprite_bank("ACTOR.PAK",S_KID0) || !sprite_bank("FOES.PAK",S_FOE0) ||
       !sprite_bank("NIGHT.PAK",S_HACHYA0)) return 0;
    for(i=S_TILE0;i<=S_TILE39;i++) if(!preload_tile(i)) return 0;
    return 1;
}

static void scenery(const World *w)
{
    static const int size[]={84,76,92,69,76,86,84,71};
    static const int pattern[3][5]={{0,1,2,0,1},{3,4,5,3,4},{6,7,6,7,6}};
    int n=w->number%ROOMS_PER_STAGE;
    int x=48-(cam.x>>1)-n*61;
    int i=0,prop;
    /* Far vista 1:6, middle props 1:2, terrain 1:1. No wrap at map edges. */
    scroll_frame(w->number==LAST?132:cam.x/6);
    if(stage>=3){
        if(w->number!=LAST) while(x<320){
            prop=S_NIGHT0+2*(stage-3)+((i+n)&1);
            if(x> -64) stamp(frame,prop,x,110);
            x+=i&1?216:188;
            ++i;
        }
        /* Fireflies drift between tree trunks. Embers rise above the gorge. */
        for(i=0;i<12;i++){
            unsigned t=w->time/2+31*i;
            int y=stage==3?62+(i*53)%111+bob[(t>>1)&15]*2:183-t%151;
            x=(i*113+512-cam.x/2+2*bob[t&15])%352-16;
            if((t&31)<24) box(frame,x,y,2,1,stage==3?25:18);
            if((t&31)<10) box(frame,x,y-1,1,3,stage==3?16:23);
        }
        return;
    }
    while(x<320){
        prop=pattern[stage][(i+n)%5];
        if(x+size[prop]>0) stamp(frame,S_PROP0+prop,x,182-size[prop]+(i&1)*7);
        x+=i&1?211:178;
        ++i;
    }
}

static void terrain(const Room *r)
{
    static const int decor[]={S_FLOWER,S_QUARTZ,S_LAMP,S_MOSS,S_TORCH};
    static const int height[]={16,20,24,20,24};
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
            tile16(id,j,p->y+rise);
            if(p->y==176) tile16(id+4,j,192+rise);
        }
        if(p->y!=176) box(frame,start,p->y+15+rise,end-start,1,1);
        if(p->y!=176 && p->w>=64 && i%3==1){
            int x=p->x+5;
            if(abs(x-r->gate.x)>36 && abs(x-r->npc.x)>33 && abs(x-r->star.x)>27 &&
               abs(x-r->bell.x)>28 && abs(x-r->bell2.x)>28)
                actor(decor[stage],x-cam.x,p->y+1-height[stage]);
        }
    }
    if(r->spring.x) actor(S_SPRING,r->spring.x-12-cam.x,r->spring.y-13);
    for(i=0;i<r->spikes.w;i+=16)
        actor(S_SPIKES,r->spikes.x+i-cam.x,r->spikes.y-12);
}

static void hearts(int hp)
{
    int i;
    for(i=0;i<HEARTS;i++) stamp(frame,S_HEART0+(i>=hp),2+i*14,3);
}

static void status(const World *w,int talking)
{
    static const char *words[]={"BELL","STAR","BOSS","EXIT","1/2","0/2"};
    static const int shades[]={40,16,23,25,40,40};
    int goal=1,target=w->room->star.x,sign,key;
    const Room *r=w->room;
    if(w->hp!=prev_hp){hearts(w->hp);prev_hp=w->hp;}
    if(w->count!=prev_count){
        char num[8];
        sprintf(num,"%02d/%d",w->count,TOTAL_GEMS);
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
    if(!talking && w->boss.hp && w->boss.x-cam.x<350){
        int length=w->boss.hp*114/boss_health(r);
        box(frame,101,21,118,6,1);
        box(frame,103,23,114,2,3);
        box(frame,103,23,length,2,22);
    }
}

int draw_room(const World *w)
{
    stage=w->number/ROOMS_PER_STAGE;
    if(!backdrop(scenes[stage+1]) || !panorama(strips[stage])) return 0;
    camera_init(&cam,w->room->width,320,142);
    draw_hud(w);
    return 1;
}

void draw_hud(const World *w)
{
    char name[64];
    box(base,0,0,320,17,1);
    box(base,0,17,320,1,35);
    sprintf(name,"%d-%d %s",stage+1,w->number%ROOMS_PER_STAGE+1,w->room->name);
    center(141,2,16,name);
    stamp(base,S_GEM0,262,2);
    prev_hp=prev_count=prev_goal=-2;
    refresh();
}

static void bell(Point p,int b,int alt)
{
    int x=p.x-cam.x;
    if(!p.x || x< -15 || x>335) return;
    actor(S_BELL,x-10,p.y-10+b);
    actor(S_SHINE0+alt*2,x+3,p.y-12);
}
static void items(const World *w,int b,int alt)
{
    const Room *r=w->room;
    int x=r->gate.x-cam.x,i;
    if(x<338){
        actor(S_GATE0+w->star,x-16,r->gate.y-40);
        if(w->star) actor(S_SHINE1,x-5+b,r->gate.y-25-b);
    }
    x=r->star.x-cam.x;
    if(!w->star && x>=-14 && x<334){
        actor(S_STAR,x-8,r->star.y-8+b);
        if(!star_ready(w)) actor(S_SEAL,x-12,r->star.y-12);
        else actor(S_SHINE0+alt*2,x+b+1,r->star.y-13);
    }
    if(!(w->rang&1)) bell(r->bell,b,alt);
    if(!(w->rang&2)) bell(r->bell2,b,alt);
    if(!w->rescued && r->npc.x){
        int nx=r->npc.x-14-cam.x;
        actor(S_RABBIT,nx,r->npc.y-28);
        if(nx>=-28 && nx<320)
            actor(S_HEART0,nx+8,r->npc.y-43+b);
    }
    for(i=0;i<3;i++) if(!(w->gems&(1<<i)))
        actor(S_GEM0+((w->time/6+i)%3),r->gem[i].x-6-cam.x,r->gem[i].y-6+b);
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
            pose=w->time%68>=40 && w->time%68<54;
            if(pose) actor(S_SHINE1,x-5,e->y-35);
        }
        if(a==MUSHROOM) pose=e->y!=r->foe[i].y;
        actor(S_FOE0+(a-1)*4+pose*2+(e->x<w->kid.x),x-16,e->y-30);
    }
    x=king->x-cam.x;
    if(!king->hp || (king->flash&2) || x>364) return;
    if(r->guard==HACHYA){
        pose=0;
        if(w->phase==0 && w->age>=10) pose=w->age<34?3:1;
        if(w->phase==1) pose=2;
        if(w->phase==2) pose=1;
        if(w->phase==3) pose=4+((w->age>>2)&1);
        actor(S_HACHYA0+pose*2+(w->boss_dir>0),x-28,king->y-60);
        if(pose==3) actor(S_SHINE1,x-6,king->y-26);
    }else if(r->guard){
        int k=r->guard==BAT?S_BAT0:(r->guard==BEE?S_GUARD0:S_GUARD2);
        actor(k+((w->time>>2)&1)*2+(w->boss_dir>0),x-24,king->y-44);
    }else{
        pose=0;
        if(w->phase==0) pose=w->throw_ticks?2:(king->y<176);
        if(w->phase==1){
            pose=3;
            for(i=1;i<=4;i++) actor(S_SHOT1,x+i*w->boss_dir*46-5,160);
        }
        if(w->phase==2) pose=4+((w->age>>2)&1);
        actor(S_KING0+pose*2+(w->boss_dir>0),x-32,king->y-74);
    }
}

static void render(const World *w,int talking)
{
    const Body *p=&w->kid;
    int i,pose,b=bob[(w->time>>1)&15],alt=(w->time>>3)&1;
    int x;
    camera_follow(&cam,p->x);
    rise=camera_rise(p->y);
    scenery(w);
    terrain(w->room);
    status(w,talking);
    if(w->number!=LAST) items(w,b,alt);
    enemies(w);
    for(i=0;i<SHOTS;i++){
        const Shot *s=w->shots+i;
        if(s->type==4 && s->y+rise>18) actor(S_WAVE,s->x-6-cam.x,s->y-6);
        else if(s->type && s->y+rise>18)
            actor(S_SHOT0+(s->type-1)*2,s->x-5-cam.x,s->y-5);
    }
    x=p->x-cam.x;
    pose=(w->time&127)>117;
    if(w->walk) pose=2+(w->time/3)%6;
    if(p->floor<0) pose=p->vy<0?8:9;
    else if(w->delay>5 && !w->walk) pose=10;
    if(w->inv>HURT_TICKS-8 && w->inv<=HURT_TICKS && w->hp<HEARTS) pose=11;
    if(talking || w->hp==HEARTS || w->inv<1 || !(w->inv&2))
        actor(S_KID0+pose*2+(w->face<0),x-20,p->y-44);
    if(w->inv && w->hp==HEARTS){
        actor(S_SHINE0+alt*2,x-23+b,p->y-27+b*3);
        actor(S_SHINE0+(1-alt)*2,x+14-b,p->y-28-b*3);
    }
    if(w->lift){
        int t=10-w->lift,cx=w->lift_x-cam.x,cy=w->lift_y;
        for(i=-1;i<=1;i+=2){
            actor(S_SHINE1,cx+i*(5+2*t)-5,cy-5+t);
            actor(S_SHINE0,cx+i*(3+t)-5,cy-2+2*t);
        }
        if(t<6) actor(S_SHOT0,cx-5,cy-6+t);
    }
    if(w->burst){
        int d=20-w->burst*2;
        for(i=0;i<4;i++){
            int y=w->by-5+(i&2?d:-d);
            if(y+rise>=18) actor(S_SHINE0+alt*2,w->bx-5+(i&1?d:-d)-cam.x,y);
        }
    }
}
void draw_actors(const World *w)
{
    render(w,0);
}

/* Keep the room, camera and live actors in place throughout both exchanges. */
void draw_conversation(const World *w,int cleared)
{
    render(w,1);
    snapshot();
    if(cleared) box(base,0,0,320,17,1);
    refresh();
}

static void speech(int y,int cleared,int score,int reply)
{
    static const struct {
        const char *name,*line[4],*story[2],*verdict[3];
    } talk[]={
        {"여왕벌",{"풍차가 돌면 우리 벌집이","또 빙글빙글 돌잖아!",
                   "벌집은 옮겨 줄게.","일단 그 침부터 내려놔!"},
         {"벌집은 사과나무로 옮겼어.","이제 풍차를 돌려도 돼!"},
         {"풀숲에 보석이 반짝여!","꿀 한 숟갈은 네 몫이야.","여왕벌이 꿀단지를 보냈어!"}},
        {"갑옷 기사",{"이 동굴의 종을 울린 게","바로 너냐?",
                     "응! 시계탑으로 가려면","한 번 더 울려야 할까?"},
         {"기사님이 투구를 벗으니까","안에서 종소리가 나!"},
         {"위쪽 샛길도 살펴봐!","수정이 네 발밑을 밝혀 줘.","온 동굴이 네 빛으로 가득해!"}},
        {"hachya",{"저 숲을 지나려면 이 정도는","피할 줄 알아야지. 딸랑!",
                   "잠깐, 그건 목에 단 방울...","앗! 소리가 날아오잖아!"},
         {"시곗바늘이 다시 움직여!","어? 딸랑 소리도 들리네."},
         {"다음엔 지붕도 살펴봐.","금방울이 박자를 맞춰 주네!","hachya가 앙코르를 외쳐!"}},
        {"왕박쥐",{"쉿! 숲이 잠든 시간이야.","발소리도 다 들린다고.",
                   "그럼 살금살금...","네가 내려올 때 뛰어넘을게!"},
         {"왕박쥐가 날개를 펼쳤어.","성으로 가는 길을 가리켜!"},
         {"나뭇가지 위도 살펴봐.","반딧불이 길을 밝혀 주네!","온 숲이 널 배웅하러 왔어!"}},
        {"대왕 하늘소",{"별로 태엽을 감으면","밤이 영원히 끝나지 않아!",
                       "아침을 기다리는 친구들이","있어. 별을 돌려줘!"},
         {"드디어 태엽이 풀렸어.","저기 봐, 해가 떠올라!"},
         {"다음엔 성벽 위도 살펴봐.","별들이 아침 인사를 보내!","밤하늘에 네 별자리가 떴어!"}}
    };
    static const char *grade[]={"하","중","상"};
    int rank=stage_rank(stage,score);
    const char *who,*a,*b;
    char result[48],next[24];
    if(cleared){
        who=reply?"길잡이 별":"피시키드";
        sprintf(result,"STAGE %d CLEAR   %d/%d점   등급 %s",
                stage+1,score,max_points(stage),grade[rank]);
        center(160,2,16,result);
        a=reply?talk[stage].verdict[rank]:talk[stage].story[0];
        b=talk[stage].story[1];
        if(reply){
            if(rank==LOW) b="보석 하나에 100점이야.";
            else if(rank==MIDDLE) b="토끼를 구하면 300점이야!";
            else if(score==max_points(stage)) b="하나도 안 놓쳤네. 만점이야!";
            else b="상 등급이야! 멋진 솜씨네!";
        }
    }else{
        who=reply?"피시키드":talk[stage].name;
        a=talk[stage].line[2*reply];
        b=talk[stage].line[2*reply+1];
    }
    panel(5,y,264,61);
    label(15,y+6,reply==cleared?33:16,who);
    if(cleared && stage<STAGES-1){
        sprintf(next,"NEXT %s",stage_code[stage+1]);
        label(119,y+6,40,next);
    }
    label(204,y+6,6,"ENTER >");
    label(15,y+24,7,a);
    label(15,y+40,7,b);
    refresh();
}

void draw_dialogue(const World *w,int cleared,int score,int reply,unsigned t)
{
    int kx=w->kid.x-cam.x,ky=w->kid.y+rise;
    int y=ky>=130?22:134;
    int sx=kx+(kx>160?-32:32),x,cy,i;
    int b=bob[(t>>2)&15];
    if(!reply && t<7){
        int h=4+8*t;
        window(frame,5,y+(60-h)/2,264,h);
    }else if(t==(reply?0:7)) speech(y,cleared,score,reply);
    if(cleared) stamp(frame,S_STAR,sx-8,ky-36+b);
    if(reply!=cleared){
        x=kx;
        cy=ky-54;
        if(cy<21 || (y==22 && cy<90)){
            x+=kx>160?23:-23;
            cy=ky-38;
        }
    }else if(cleared){
        x=sx;
        cy=ky-47;
    }else{
        int h=stage==4?74:(stage==2?60:44);
        x=w->boss.x-cam.x;
        cy=w->boss.y+rise-h-10;
    }
    for(i=0;i<5;i++) box(frame,x-5+i,cy+b+i,11-2*i,2,1);
    for(i=0;i<4;i++) box(frame,x-3+i,cy+b+i+1,7-2*i,1,i?17:8);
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
    sprintf(result,"구출한 토끼  %02d / %d",friends,LAST);
    center(160,89,40,result);
    sprintf(result,"GEMS  %02d / %d    %s",gems,TOTAL_GEMS,gems==TOTAL_GEMS?"PERFECT!":"CLEAR!");
    center(160,106,16,result);
    center(160,125,7,"ENTER   타이틀로");
    refresh();
}
