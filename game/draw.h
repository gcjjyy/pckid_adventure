#ifndef GAME_DRAW_H
#define GAME_DRAW_H
#include "world.h"
int draw_init(void);
int draw_title(int saved,int save_error);
int draw_room(const World *w);
void draw_actors(const World *w);
void draw_hud(const World *w);
void draw_code(const char *code,int invalid);
int draw_map(int stage,int practice);
void draw_route(int stage,unsigned t);
void draw_conversation(const World *w,int cleared);
void draw_dialogue(const World *w,int cleared,int score,int reply,unsigned t);
void draw_pause(int paused,int muted);
void draw_stars(unsigned t);
void draw_fireworks(unsigned t);
void draw_complete(int gems,int friends);
void draw_again(void);
#endif
