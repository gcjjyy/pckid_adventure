/* 피시키드의 모험. 화면 전환과 입력만 이 파일에서 담당한다. */
#include <stdio.h>
#include <string.h>
#include "system.h"
#include "video.h"
#include "music.h"
#include "world.h"
#include "draw.h"
#include "stage.h"

enum { TITLE, HELP, CODE, INTRO, TALK, GAME, PAUSE, RETRY, CLEAR, ENDING };
static int state,quit,error,muted,demo,test;
static int reply,encounters,maps,clears;
static int practice,score,saved_score;
static int health,saved_hp=HEARTS;
static char code[5];
static int digits;
static int checkpoint,gems,saved,saved_gems,save_error;
static int friends,saved_friends;
static unsigned elapsed;
static World world;
static unsigned char tape[8192];
static unsigned position,length;
static unsigned begin,frames[ROOMS],duration[ROOMS],late[ROOMS];

static int accept(void)
{
    return tapped(ENTER) | tapped(SPACE) | tapped(ZKEY);
}
static void change(int next)
{
    state=next;
    clear_input();
    elapsed=0;
}
static void title(void)
{
    demo=0;
    if(!draw_title(saved,save_error)) error=1;
    music_song(MUSIC_TITLE);
    change(TITLE);
}
static void load_progress(void)
{
    FILE *f=fopen("PCKID.SAV","rb");
    if(!f) f=fopen("PCKID.BAK","rb");
    if(f){
        int n=fgetc(f),c=fgetc(f);
        if(n>0 && n<ROOMS && c>=0 && c<=n*3 && fgetc(f)==(n^c^0xad)){
            int pets=fgetc(f);
            int units=fgetc(f),hp=fgetc(f),rooms_done=n%ROOMS_PER_STAGE;
            int previous=n-rooms_done;
            saved=n; saved_gems=c;
            if(pets>=0 && pets<=n) saved_friends=pets;
            if(units>=0 && units<=rooms_done*6 && hp>=1 && hp<=HEARTS &&
               fgetc(f)==(units^n^c^pets^hp^0x72)){
                saved_score=units*100;
                saved_hp=hp;
            }else{
                /* Legacy saves have totals only. Credit provable local finds. */
                saved_score=points(c>previous*3?c-previous*3:0,
                                   saved_friends>previous?saved_friends-previous:0);
            }
        }
        fclose(f);
    }
}
static void save_progress(int next)
{
    FILE *f;
    int previous,ok;
    int units=next%ROOMS_PER_STAGE ? score/100 : 0;
    if(demo || practice) return;
    saved=next;
    saved_hp=health;
    saved_score=units*100;
    saved_gems=gems;
    saved_friends=friends;
    save_error=1;
    f=fopen("PCKID.NEW","wb");
    if(!f) return;
    ok=fputc(saved,f)!=EOF && fputc(gems,f)!=EOF &&
       fputc(saved^gems^0xad,f)!=EOF && fputc(friends,f)!=EOF &&
       fputc(units,f)!=EOF && fputc(health,f)!=EOF &&
       fputc(units^saved^gems^friends^health^0x72,f)!=EOF;
    if(fclose(f) || !ok) return;
    /* DOS rename cannot replace a file. Keep a valid copy on either side. */
    f=fopen("PCKID.SAV","rb");
    previous=f!=NULL;
    if(previous){
        fclose(f);
        remove("PCKID.BAK");
        if(rename("PCKID.SAV","PCKID.BAK")) return;
    }
    if(rename("PCKID.NEW","PCKID.SAV")){
        if(previous) rename("PCKID.BAK","PCKID.SAV");
        return;
    }
    save_error=0;
}
static void dialogue(int next)
{
    if(next==TALK){
        ++encounters;
        music_song(MUSIC_BOSS+checkpoint/ROOMS_PER_STAGE);
    }else{
        ++clears;
        music_song(MUSIC_ENDING);
        music_fx(FX_WIN);
    }
    reply=0;
    draw_conversation(&world,next==CLEAR);
    change(next);
}
static void enter_room(int retry)
{
    world_init(&world,checkpoint,gems,retry?HEARTS:health);
    if(!draw_room(&world)){ error=1; return; }
    if(checkpoint==LAST && !retry) dialogue(TALK);
    else{
        change(GAME);
        draw_actors(&world);
    }
}
static void travel(void)
{
    int stage=checkpoint/ROOMS_PER_STAGE;
    if(checkpoint!=LAST) music_song(MUSIC_STAGE+stage);
    if(checkpoint%ROOMS_PER_STAGE) enter_room(0);
    else{
        ++maps;
        score=0;
        if(!draw_map(stage,practice)) error=1;
        change(INTRO);
    }
}
static void start(int n,int continuing,int by_code)
{
    encounters=maps=clears=0;
    checkpoint=n;
    practice=by_code;
    health=continuing?saved_hp:HEARTS;
    gems=continuing?saved_gems:0;
    friends=continuing?saved_friends:0;
    score=continuing?saved_score:0;
    travel();
}
static void input_code(void)
{
    int i;
    if(tapped(ESC)){ title(); return; }
    if(tapped(BACKSPACE) && digits){
        code[--digits]=0;
        draw_code(code,0);
    }
    for(i=ONE;i<=ZERO;i++) if(tapped(i)){
        if(digits==4){digits=0;memset(code,0,sizeof code);}
        code[digits++]='0'+(i-ONE+1)%10;
        code[digits]=0;
        music_fx(FX_SELECT);
        draw_code(code,0);
    }
    if(tapped(ENTER)){
        i=code_stage(code);
        if(i<0){
            music_fx(FX_HURT);
            draw_code(code,1);
        }else start(i*ROOMS_PER_STAGE,0,1);
    }
}
static void playback(void)
{
    FILE *f=fopen("DEMO.KEY","rb");
    if(!f){error=1;return;}
    length=fread(tape,1,sizeof tape,f);
    fclose(f);
    position=0;
    demo=1;
    start(0,0,0);
}

static int controls(void)
{
    int mask=0;
    if(held(LEFT)) mask|=GO_LEFT;
    if(held(RIGHT)) mask|=GO_RIGHT;
    if(tapped(ZKEY)|tapped(SPACE)|tapped(UP)) mask|=JUMP;
    if(tapped(XKEY)||held(XKEY)||held(CTRL)) mask|=FIRE;
    if(held(DOWN)) mask|=DROP;
    return mask;
}
static void play(void)
{
    int result,engaged=world.engaged;
    if(tapped(ESC)){
        if(test) quit=1;
        else title();
        return;
    }
    if(!demo && (tapped(PKEY)||tapped(F1KEY))){
        snapshot();
        draw_pause(1,muted);
        change(PAUSE);
        return;
    }
    if(demo && position>=length){error=2;return;}
    result=world_step(&world,demo?tape[position++]:controls());
    if(result==DEAD){
        if(demo){error=2;return;}
        snapshot();
        draw_again();
        change(RETRY);
    }else if(result==CLEARED){
        if(test) frames[checkpoint]=world.time;
        score+=points(world.count-gems,world.rescued);
        health=world.hp;
        gems=world.count;
        friends+=world.rescued;
        if(checkpoint!=LAST) save_progress(checkpoint+1);
        if((checkpoint+1)%ROOMS_PER_STAGE==0){
            if(test && score!=max_points(checkpoint/ROOMS_PER_STAGE)) error=2;
            dialogue(CLEAR);
        }else{
            ++checkpoint;
            music_fx(FX_SELECT);
            enter_room(0);
        }
    }else if(!engaged && world.engaged) dialogue(TALK);
    else draw_actors(&world);
}

static void resume_game(void)
{
    draw_hud(&world);
    draw_actors(&world);
    change(GAME);
}
static void after_clear(void)
{
    if(checkpoint!=LAST){
        ++checkpoint;
        travel();
    }else if(test){
        if(position!=length || gems!=TOTAL_GEMS || friends!=LAST ||
           encounters!=STAGES || clears!=STAGES || maps!=STAGES) error=2;
        quit=1;
    }else{
        if(!backdrop("SCENE1.VGA")) error=1;
        draw_complete(gems,friends);
        change(ENDING);
    }
}
static void update(void)
{
    ++elapsed;
    if(tapped(MKEY)){
        muted=!muted;
        music_mute(muted);
        if(state==PAUSE || state==HELP) draw_pause(state==PAUSE,muted);
    }
    switch(state){
    case TITLE:
        draw_stars(elapsed);
        if(tapped(ESC)) quit=1;
        else if(tapped(F1KEY)){draw_pause(0,muted);change(HELP);}
        else if(tapped(F2KEY)){
            digits=0;
            memset(code,0,sizeof code);
            draw_code(code,0);
            change(CODE);
        }
        else if(tapped(32)) playback();  /* D */
        else if(saved && tapped(46)) start(saved,1,0); /* C */
        else if(accept()) start(0,0,0);
        break;
    case HELP:
        if(accept()||tapped(ESC)||tapped(F1KEY)) title();
        break;
    case CODE: input_code(); break;
    case INTRO:
        if(tapped(ESC)) title();
        else if(accept()||elapsed>=(demo?70:175)) enter_room(0);
        else draw_route(checkpoint/ROOMS_PER_STAGE,elapsed);
        break;
    case TALK:
    case CLEAR:
        /* World time, invulnerability and the demo tape all stay frozen. */
        if(tapped(ESC)) title();
        else if(accept()||elapsed>=(state==CLEAR?140:105)){
            if(!reply){
                reply=1;
                change(state);
                draw_dialogue(&world,state==CLEAR,score,reply,0);
            }else if(state==CLEAR) after_clear();
            else resume_game();
        }else draw_dialogue(&world,state==CLEAR,score,reply,elapsed);
        break;
    case GAME: play(); break;
    case PAUSE:
        if(tapped(ESC)) title();
        else if(accept()||tapped(PKEY)||tapped(F1KEY)) resume_game();
        break;
    case RETRY:
        if(tapped(ESC)) title();
        else if(accept()||elapsed>=32){
            if(world.engaged && checkpoint!=LAST)
                music_song(MUSIC_STAGE+checkpoint/ROOMS_PER_STAGE);
            enter_room(1);
        }
        break;
    case ENDING:
        draw_fireworks(elapsed);
        if(accept()||tapped(ESC)) title();
        break;
    }
}
static void report(void)
{
    int i;
    FILE *f=fopen("RESULT.TXT","w");
    if(!f) return;
    fprintf(f,"room frames ticks280 late\n");
    for(i=0;i<ROOMS;i++)
        fprintf(f,"%d %u %u %u\n",i+1,frames[i],duration[i],late[i]);
    fprintf(f,"%s gems=%d friends=%d encounters=%d maps=%d clears=%d inputs=%u/%u\n",
        !error && frames[LAST]?"PASS":"FAIL",gems,friends,encounters,maps,clears,position,length);
    fclose(f);
}

int main(int argc,char **argv)
{
    unsigned last,now;
    int room;
    test=argc>1 && stricmp(argv[1],"/test")==0;
    if(!video_open("ART.PAK") || !draw_init()){
        video_close();
        puts("PCKID needs its PAK files and free conventional memory.");
        return 1;
    }
    sys_open();
    music_init();
    if(test) playback();
    else {load_progress();title();}
    if(!error) present();
    last=begin=ticks();
    while(!quit && !error){
        room=checkpoint;
        update();
        music_tick();
        if(error) break;
        /* 4 PIT ticks per VGA scan. Aim for the second vertical blank,
         * leaving one tick of headroom for the relative clock phases. */
        while((unsigned)(ticks()-last)<7) {}
        timer_defer(1);
        retrace();
        timer_defer(0);
        now=ticks();
        if(test){
            if(frames[room]) duration[room]=now-begin;
            else if((unsigned)(now-last)>9) ++late[room];
        }
        last=now;
        if(!quit) present();
        if(room!=checkpoint) last=begin=ticks();
    }
    music_stop();
    sys_close();
    video_close();
    if(test) report();
    if(save_error) puts("Checkpoint could not be saved to disk.");
    if(error==1) puts("Cannot load game data. Check the VGA, PAN and KEY files.");
    if(error==2) puts("Demo out of sync.");
    return error;
}
