#ifndef PK_MUSIC_H
#define PK_MUSIC_H

enum {
    FX_JUMP, FX_SHOOT, FX_HIT, FX_GEM, FX_HURT,
    FX_DOOR, FX_BOOM, FX_SELECT, FX_WIN, FX_AIR, FX_COUNT
};

/* Add the zero-based stage number to MUSIC_STAGE or MUSIC_BOSS. */
enum { MUSIC_TITLE, MUSIC_STAGE, MUSIC_BOSS=MUSIC_STAGE+5, MUSIC_ENDING=MUSIC_BOSS+5 };

void music_init(void);
void music_song(int index);
void music_tick(void);       /* call at 35 Hz */
void music_fx(int id);
void music_mute(int flag);   /* applies to all voices */
void music_stop(void);

#endif
