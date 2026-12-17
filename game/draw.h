#ifndef GAME_DRAW_H
#define GAME_DRAW_H
#include "world.h"
int draw_init(void);
int draw_title(int saved,int save_error);
int draw_room(const World *w);
void draw_actors(const World *w);
void draw_info(int index);
void draw_dialogue(int reply);
void draw_cue(unsigned t,int reply);
void draw_pause(int paused,int muted);
void draw_stars(unsigned t);
void draw_fireworks(unsigned t);
void draw_complete(int gems,int friends);
void draw_again(void);
#endif
