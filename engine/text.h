#ifndef TEXT_H
#define TEXT_H

/* UTF-8, NFC/NFD 한글 + 호환 자모 16x14 + ASCII 8x14. LF starts the next line.
 * Index 0 is drawable. The rest of the screen is left untouched. */
#define TEXT_HEIGHT 14
int text_width(const char *s);
void text_draw(unsigned char __far *screen, int x, int y, int color, const char *s);

#endif
