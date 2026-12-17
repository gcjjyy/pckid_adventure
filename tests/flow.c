/* Drive the DOS state machine with single key presses in a temporary directory.
 * Keep the real room, physics, scoring and checkpoint code. */
#include <assert.h>
#include <strings.h>
#define stricmp strcasecmp
#define main dos_main
#include "../game/main.c"
#undef main

static int key,invalid;
int tapped(int k) { if(k!=key) return 0; key=0; return 1; }
int held(int k) { return k==key; }
void clear_input(void) { key=0; }
static void press(int k) { key=k; update(); assert(!error && !save_error); }

static void finish(int count,int rescued,int hp)
{
    assert(state==GAME);
    world.kid.x=world.room->gate.x;
    world.kid.y=world.room->gate.y;
    world.star=1;
    world.boss.hp=0;
    world.count+=count;
    world.rescued=rescued;
    world.hp=hp;
    press(0);
}

static void codes(void)
{
    int i,j;
    for(i=0;i<STAGES;i++){
        press(F2KEY);
        assert(state==CODE);
        press(ZERO);
        press(BACKSPACE);
        assert(!digits);
        for(j=0;j<4;j++) press(ZERO);
        press(ENTER);
        assert(invalid && state==CODE);
        for(j=0;j<4;j++) press(ONE+(stage_code[i][j]-'0'+9)%10);
        press(ENTER);
        assert(!invalid && state==INTRO && practice);
        press(ENTER);
        assert(world.number==i*ROOMS_PER_STAGE && score==0 && !gems && !friends);
        assert(world.hp==HEARTS);
        finish(2,1,2);
        assert(checkpoint==i*ROOMS_PER_STAGE+1 && world.hp==2 && score==500);
        press(ESC);
        assert(state==TITLE && saved==1);
    }
    assert(!fopen("PCKID.BAK","rb"));
}

int main(void)
{
    FILE *f;
    /* Never overwrite a player's saves when invoked outside check.sh. */
    if(fopen("PCKID.SAV","rb") || fopen("PCKID.BAK","rb") || fopen("PCKID.NEW","rb"))
        return 1;
    assert(points(1,0)==100 && points(0,1)==300);
    assert(max_points(0)==2400 && max_points(4)==1800);
    assert(stage_rank(0,900)==LOW && stage_rank(0,1000)==MIDDLE);
    assert(stage_rank(0,1700)==MIDDLE && stage_rank(0,1800)==HIGH);
    assert(stage_rank(4,700)==LOW && stage_rank(4,800)==MIDDLE);
    assert(stage_rank(4,1300)==MIDDLE && stage_rank(4,1400)==HIGH);

    title();
    press(ENTER);
    assert(state==INTRO);
    press(ENTER);
    finish(1,1,3);
    assert(world.hp==3 && score==400 && saved==1);
    press(ESC);
    codes();
    saved=saved_hp=saved_score=saved_gems=saved_friends=0;
    load_progress();
    press(46); /* C */
    assert(state==GAME && checkpoint==1 && world.hp==3 && score==400);
    assert(gems==1 && friends==1);
    world.count+=2;
    world.kid.y=212;
    press(0);
    assert(state==RETRY);
    press(ENTER);
    assert(world.hp==HEARTS && world.count==1 && score==400);
    finish(1,0,2);
    finish(2,0,2);
    assert(world.hp==2 && checkpoint==3);
    world.kid.x=world.boss.x-105;
    press(0);
    assert(state==TALK);
    {
        World frozen;
        unsigned i;
        memcpy(&frozen,&world,sizeof world);
        for(i=0;i<40;i++) press(0);
        assert(!memcmp(&world,&frozen,sizeof world));
    }
    press(ENTER);
    press(ENTER);
    assert(state==GAME && world.time==1 && world.hp==2);
    finish(1,1,1);
    assert(state==CLEAR && score==1100 && saved==4 && !saved_score);
    press(ENTER);
    press(ENTER);
    assert(state==INTRO && !score);
    press(ENTER);
    assert(world.number==4 && world.hp==1);
    press(ESC);
    load_progress();
    press(46);
    press(ENTER);
    assert(world.number==4 && world.hp==1 && score==0);

    /* Four-byte legacy save, one room into stage 2. */
    f=fopen("PCKID.SAV","wb");
    assert(f);
    fputc(5,f); fputc(14,f); fputc(5^14^0xad,f); fputc(5,f);
    assert(!fclose(f));
    saved_hp=HEARTS;
    load_progress();
    assert(saved==5 && saved_hp==HEARTS && saved_score==500);
    puts("Stage codes, ranks, retry, dialogue freeze, HP and save compatibility OK.");
    return 0;
}

/* No hardware or renderer dependencies in this test. */
void draw_code(const char *s,int bad) { assert(strlen(s)<=4); invalid=bad; }
int draw_title(int n,int e) { (void)n; return !e; }
int draw_map(int n,int practice_mode) { (void)practice_mode; return n>=0 && n<STAGES; }
int draw_room(const World *w) { return w->room!=NULL; }
void draw_actors(const World *w) { (void)w; }
void draw_hud(const World *w) { (void)w; }
void draw_conversation(const World *w,int c) { (void)w; (void)c; }
void draw_dialogue(const World *w,int c,int s,int r,unsigned t)
{ (void)w; (void)c; (void)s; (void)r; (void)t; }
void draw_route(int n,unsigned t) { (void)n; (void)t; }
void draw_pause(int p,int m) { (void)p; (void)m; }
void draw_complete(int g,int f) { (void)g; (void)f; }
void draw_stars(unsigned t) { (void)t; }
void draw_fireworks(unsigned t) { (void)t; }
void draw_again(void) {}
void snapshot(void) {}
int backdrop(const char *file) { (void)file; return 1; }
void music_fx(int n) { (void)n; }
void music_song(int n) { (void)n; }
void music_mute(int n) { (void)n; }
