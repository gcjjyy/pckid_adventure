#ifndef PK_MUSIC_H
#define PK_MUSIC_H

enum {
    FX_JUMP, FX_SHOOT, FX_HIT, FX_GEM, FX_HURT,
    FX_DOOR, FX_BOOM, FX_SELECT, FX_WIN, FX_COUNT
};

void music_init(void);
void music_song(int index);  /* 0 title, 1..3 stages, 4 boss, 5 ending */
void music_tick(void);       /* call at 35 Hz */
void music_fx(int id);
void music_mute(int flag);   /* applies to all voices */
void music_stop(void);

#endif
