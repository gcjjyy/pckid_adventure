#include <string.h>
#include "stage.h"

const char *stage_code[STAGES]={"1735","2486","3752","4628","5193"};

int code_stage(const char *code)
{
    int i;
    for(i=0;i<STAGES;i++) if(!strcmp(code,stage_code[i])) return i;
    return -1;
}

int points(int gems,int friends)
{
    return 100*gems+300*friends;
}

int max_points(int stage)
{
    /* The final arena has no collectibles. */
    int n=ROOMS_PER_STAGE-(stage==STAGES-1);
    return points(3*n,n);
}

int stage_rank(int stage,int score)
{
    int max=max_points(stage);
    if(score*4>=max*3) return HIGH;
    if(score*5>=max*2) return MIDDLE;
    return LOW;
}
