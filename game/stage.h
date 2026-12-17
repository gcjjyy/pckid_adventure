#ifndef GAME_STAGE_H
#define GAME_STAGE_H
#include "world.h"

enum { LOW, MIDDLE, HIGH };
extern const char *stage_code[STAGES];
int code_stage(const char *code);
int points(int gems,int friends);
int max_points(int stage);
int stage_rank(int stage,int score);
#endif
