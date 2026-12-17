#ifndef ENGINE_STREAM_H
#define ENGINE_STREAM_H

/* OPL1 files from tools/vgm.js. Start or stop from the main thread. */
int stream_open(const char *path,int cue,int paused);
void stream_close(void);
void stream_pause(int paused);
/* Borrow the track's secondary voice until the end of a sound effect. */
unsigned stream_borrow(void);
void stream_release(void);

#endif
