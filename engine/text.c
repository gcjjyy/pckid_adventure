/* UTF-8 한글과 영문. SAMHERO 완성형 글꼴에 없는 음절은 DMTD 방식으로 조합한다. */
#include "text.h"
#include <limits.h>
typedef unsigned char Byte;
#include "font_data.h"

static void hangul(unsigned *rows,unsigned code)
{
    unsigned a,b,t,i,has_tail;
    int lo=0,hi=2350;
    const unsigned short *lead,*vowel,*tail;
    if(code<0xac00u){
        for(i=0;i<TEXT_HEIGHT;i++) rows[i]=jamo[code-0x3131u][i];
        return;
    }
    while(lo<hi){
        int m=(lo+hi)/2;
        if(ks_code[m]<code) lo=m+1;
        else hi=m;
    }
    if(lo<2350 && ks_code[lo]==code){
        for(i=0;i<13;i++) rows[i]=ks_rows[lo][i];
        rows[13]=0;
        return;
    }
    /* Unicode syllable order is 19 initials x 21 vowels x 28 codas.
     * In the SED sets the first slot of each shape is blank. */
    code-=0xac00u;
    t=code%28u;
    code/=28u;
    b=code%21u+1;
    a=code/21u+1;
    has_tail=t!=0;
    lead=initial[initial_form[has_tail][b]*20+a];
    vowel=medial[medial_form[has_tail][a]*22+b];
    tail=finals[final_form[0][b]*28+t];
    for(i=0;i<TEXT_HEIGHT;i++) rows[i]=lead[i]|vowel[i]|tail[i];
}

/* Only printable ASCII and modern Hangul have glyphs. Consume one
 * complete scalar at a time, never reading past a truncated sequence. */
static unsigned decode(const Byte **cursor)
{
    const Byte *p = *cursor;
    unsigned c = *p++;
    *cursor = p;
    if (c < 128) return c;
    if (c < 0xc2 || c > 0xf4 || (p[0] & 0xc0) != 0x80)
        return '?';
    if (c < 0xe0) {
        *cursor = p + 1;
        return '?';
    }
    if ((p[1] & 0xc0) != 0x80 || (c == 0xe0 && p[0] < 0xa0)
        || (c == 0xed && p[0] > 0x9f))
        return '?';
    if (c >= 0xf0) {
        if ((p[2] & 0xc0) == 0x80 && !(c == 0xf0 && p[0] < 0x90)
            && !(c == 0xf4 && p[0] > 0x8f))
            *cursor = p + 3;
        return '?';
    }
    *cursor = p + 2;
    c = ((c & 15u) << 12) | ((p[0] & 63u) << 6) | (p[1] & 63u);
    return c;
}

/* Modern NFD sequences must consume exactly the same space as NFC. */
static unsigned next_char(const Byte **cursor)
{
    unsigned c = decode(cursor);
    unsigned mid, tail;
    const Byte *p;
    if (c < 128 || (c >= 0xac00u && c <= 0xd7a3u)
        || (c >= 0x3131u && c <= 0x3163u))
        return c;
    if (c >= 0x1100u && c <= 0x1112u && **cursor) {
        p = *cursor;
        mid = decode(&p);
        if (mid >= 0x1161u && mid <= 0x1175u) {
            *cursor = p;
            c = 0xac00u + ((c-0x1100u)*21u + (mid-0x1161u))*28u;
            if (*p) {
                tail = decode(&p);
                if (tail >= 0x11a8u && tail <= 0x11c2u) {
                    *cursor = p;
                    c += tail-0x11a7u;
                }
            }
            return c;
        }
    }
    return '?';
}

int text_width(const char *s)
{
    const Byte *p = (const Byte *)s;
    int w = 0, max = 0;
    unsigned c;
    while (*p) {
        c = next_char(&p);
        if (c == '\n')
            w = 0;
        else if (c != '\r') {
            if (w > INT_MAX - 16) return INT_MAX;
            w += c >= 128 ? 16 : 8;
            if (w > max) max = w;
        }
    }
    return max;
}

void text_draw(Byte __far *screen, int x, int y, int color, const char *s)
{
    const Byte *p=(const Byte *)s;
    int left=x;
    unsigned rows[TEXT_HEIGHT],c,bits,offset;
    int w,i,j,trim,end;
    if(left>=320) return;
    while(*p && y<200){
        c=next_char(&p);
        if(c=='\n'){
            x=left;
            y+=TEXT_HEIGHT;
            continue;
        }
        if(c=='\r' || x>=320) continue;
        w=c>=128?16:8;
        if(x > -w && y > -TEXT_HEIGHT && c!=' '){
            if(w==16) hangul(rows,c);
            else{
                if(c<32 || c>126) c='?';
                for(i=0;i<TEXT_HEIGHT;i++) rows[i]=(unsigned)latin[c-32][i]<<8;
            }
            trim=x<0?-x:0;
            end=x+w>320?320-x:w;
            i=y<0?-y:0;
            offset=(unsigned)(y+i)*320u+(x+trim);
            for(; i<TEXT_HEIGHT && y+i<200; ++i){
                bits=rows[i]<<trim;
                if(bits){
                    Byte __far *dst=screen+offset;
                    for(j=0;j<end-trim;++j){
                        if(bits&0x8000u) dst[j]=(Byte)color;
                        bits<<=1;
                    }
                }
                offset+=320;
            }
        }
        x+=w;
    }
}
