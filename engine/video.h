#ifndef ENGINE_VIDEO_H
#define ENGINE_VIDEO_H
typedef unsigned char Byte;
typedef Byte __far *Page;
extern Page base, frame;
#define WIDTH 320
#define HEIGHT 200
#define HUD_ROWS 18
#define PAN_WIDTH 480
#define TILE_LIMIT 40
#define BANK_LIMIT 4
#define SPRITE_LIMIT 512
int video_open(const char *sprite_file); /* first bank starts at ID 0 */
int sprite_bank(const char *name,int first_id);
void video_close(void);
int backdrop(const char *filename); /* 768 DAC bytes and 320x200 indices */
int panorama(const char *filename); /* 480x182 indices in the same palette */
void scroll_frame(int offset); /* redraw rows 18..199, clamp source x to 0..160 */
int preload_tile(int id); /* 16x16 opaque sprite; call once per ID */
void tile16(int id,int x,int y); /* cached tile to frame, or fallback to stamp */
void box(Page page,int x,int y,int w,int h,int color);
void stamp(Page page,int id,int x,int y);
void dirty(int x,int y,int w,int h); /* mark direct writes to frame */
void snapshot(void); /* capture frame to base, e.g. for a pause overlay */
void refresh(void); /* commit base to frame, return to dirty rectangles */
void retrace(void);
void present(void); /* scrolling: commit view; static: restore sprite regions */
#endif
