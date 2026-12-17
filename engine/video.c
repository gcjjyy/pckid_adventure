#include <dos.h>
#include <i86.h>
#include <conio.h>
#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "video.h"

#define VRAM ((Page)MK_FP(0xa000,0))
#define SIZE 64000u
#define BANDS 50
#define VIEW_START (WIDTH*HUD_ROWS)
#define PAN_HALF (PAN_WIDTH*((HEIGHT-HUD_ROWS)/2u))

Page base,frame;
static Page banks[BANK_LIMIT],sprite[SPRITE_LIMIT];
static Page halves[2],tile_cache;
static unsigned tile_seg[SPRITE_LIMIT];
static int bank_count,tile_count,pan_ready,scrolling,hud_dirty;
static Byte pal[768];
static int in_mode, new_palette;

/* 4개 주사선 단위로 갱신 구역을 합친다. 이전 프레임의 자취도 지운다. */
typedef struct { unsigned left,right; } Range;
static Range areas[2][BANDS];
static int cur;

static void block(unsigned src,unsigned dst,unsigned offset,unsigned words,unsigned rows);
#pragma aux block = \
    "push bp" "mov bp,cx" "push ds" "push es" "mov ds,ax" "mov es,dx" "mov di,si" \
    "mov ax,320" "sub ax,bx" "sub ax,bx" "sub ax,bx" "sub ax,bx" \
    "L: mov cx,bx" "rep movsd" "add si,ax" "add di,ax" "dec bp" "jnz L" \
    "pop es" "pop ds" "pop bp" \
    parm [ax] [dx] [si] [bx] [cx] modify exact [ax cx si di];

/* Contiguous frame and viewport transfers. No 64 KiB boundary crossing. */
static void linear(unsigned src,unsigned dst,unsigned offset,unsigned dwords);
#pragma aux linear = \
    "push ds" "push es" "mov ds,ax" "mov es,dx" "mov di,si" "rep movsd" \
    "pop es" "pop ds" \
    parm [ax] [dx] [si] [cx] modify exact [cx si di];

/* Two 480x91 windows from separate DOS segments to one 320x182 viewport. */
static void window91(unsigned src,unsigned dst,unsigned x,unsigned offset);
#pragma aux window91 = \
    "push ds" "push es" "mov ds,ax" "mov es,dx" "mov bx,91" \
    "row: mov cx,80" "rep movsd" "add si,160" "dec bx" "jnz row" \
    "pop es" "pop ds" \
    parm [ax] [dx] [si] [di] modify exact [bx cx si di];

static void opaque16(unsigned src,unsigned dst,unsigned offset,unsigned rows);
#pragma aux opaque16 = \
    "push ds" "push es" "mov ds,ax" "mov es,dx" "xor si,si" \
    "row: movsd" "movsd" "movsd" "movsd" "add di,304" "loop row" \
    "pop es" "pop ds" \
    parm [ax] [dx] [di] [cx] modify exact [cx si di];

/* Run format: [x, length, pixels ...] ... 0xff. MOVSW preserves the
 * carry from SHR, so an odd-length run costs just one extra MOVSB. */
static void spans(unsigned src,unsigned dst,unsigned start,unsigned offset,unsigned rows);
#pragma aux spans = \
    "push bp" "push ds" "push es" "mov ds,ax" "mov es,dx" "mov bp,cx" "xor ax,ax" \
    "run: lodsb" "cmp al,255" "je nextrow" "mov di,bx" "add di,ax" \
    "lodsb" "mov cx,ax" "shr cx,1" "rep movsw" "jnc run" "movsb" "jmp run" \
    "nextrow: add bx,320" "dec bp" "jnz run" \
    "pop es" "pop ds" "pop bp" \
    parm [ax] [dx] [si] [bx] [cx] modify exact [ax bx cx si di];

/* A run cannot cross both edges (the 8-bit length is at most 255).
 * For the left edge, advance SI past the invisible prefix. For the
 * right edge, skip the suffix after copying the visible part. */
static void clipped(unsigned src,unsigned dst,unsigned start,unsigned row,
                    int x,unsigned rows);
#pragma aux clipped = \
    "push bp" "push ds" "push es" "mov ds,ax" "mov es,dx" "mov bp,cx" "mov dx,di" \
    "run: xor ax,ax" "lodsb" "cmp al,255" "je nextrow" "add ax,dx" "mov di,ax" \
    "xor ax,ax" "lodsb" "mov cx,ax" "cmp di,0" "jl leftedge" \
    "cmp di,320" "jge skip" "add ax,di" "cmp ax,320" "jle drawrun" \
    "mov cx,320" "sub cx,di" "add di,bx" "rep movsb" "sub ax,320" \
    "skip: add si,ax" "jmp run" \
    "leftedge: add cx,di" "jle skip" "sub si,di" "xor di,di" \
    "drawrun: add di,bx" "rep movsb" "jmp run" \
    "nextrow: add bx,320" "dec bp" "jnz run" \
    "pop es" "pop ds" "pop bp" \
    parm [ax] [dx] [si] [bx] [di] [cx] modify exact [ax bx cx dx si di];

static void edge16(unsigned src,unsigned dst,unsigned left,unsigned offset,
                   unsigned width,unsigned rows);
#pragma aux edge16 = \
    "push bp" "push ds" "push es" "mov ds,ax" "mov es,dx" "mov bp,cx" \
    "mov ax,16" "sub ax,bx" "mov dx,320" "sub dx,bx" \
    "row: mov cx,bx" "rep movsb" "add si,ax" "add di,dx" "dec bp" "jnz row" \
    "pop es" "pop ds" "pop bp" \
    parm [ax] [dx] [si] [di] [bx] [cx] modify exact [ax cx dx si di];

static void mode(int n)
{
    union REGS r;
    r.w.ax=n;
    int86(0x10,&r,&r);
}

static Page allocate(unsigned bytes)
{
    unsigned seg;
    if (_dos_allocmem((bytes+15)/16,&seg)) return 0;
    return (Page)MK_FP(seg,0);
}

static int read_all(int fd,Page p,unsigned n)
{
    unsigned got;
    return !_dos_read(fd,p,n,&got) && got==n;
}

/* Validate all span boundaries once, before publishing any sprite IDs.
 * The first offset doubles as the index table size in bytes. */
static int register_bank(Page bank,unsigned bytes,unsigned first)
{
    unsigned __far *index=(unsigned __far *)bank;
    unsigned pos=index[0],i,count;
    if(pos<2 || pos>=bytes || (pos&1)) return 0;
    count=pos/2;
    if(count>SPRITE_LIMIT-first) return 0;
    for(i=0;i<count;i++){
        unsigned w,h;
        if(sprite[first+i] || index[i]!=pos || pos+2>bytes) return 0;
        w=bank[pos++]; h=bank[pos++];
        if(!w || !h) return 0;
        while(h--){
            for(;;){
                unsigned a,len;
                if(pos>=bytes) return 0;
                a=bank[pos++];
                if(a==255) break;
                if(pos>=bytes) return 0;
                len=bank[pos++];
                if(!len || a+len>w || pos+len>bytes) return 0;
                pos+=len;
            }
        }
    }
    if(pos!=bytes) return 0;
    for(i=0;i<count;i++) sprite[first+i]=bank+index[i];
    return 1;
}

int sprite_bank(const char *name,int first_id)
{
    int fd,ok;
    long bytes;
    Page bank=0;
    if(bank_count>=BANK_LIMIT || (unsigned)first_id>=SPRITE_LIMIT) return 0;
    if(_dos_open(name,O_RDONLY,&fd)) return 0;
    bytes=filelength(fd);
    if(bytes>=2 && bytes<=SIZE) bank=allocate((unsigned)bytes);
    ok=bank && read_all(fd,bank,(unsigned)bytes) &&
       register_bank(bank,(unsigned)bytes,first_id);
    _dos_close(fd);
    if(!ok){
        if(bank) _dos_freemem(FP_SEG(bank));
        return 0;
    }
    banks[bank_count++]=bank;
    return 1;
}

int video_open(const char *name)
{
    base=allocate(SIZE);
    frame=allocate(SIZE);
    if(!base || !frame || !sprite_bank(name,0)) return 0;
    mode(0x13);
    in_mode=1;
    return 1;
}

void video_close(void)
{
    if(in_mode) mode(3);
    in_mode=new_palette=scrolling=pan_ready=0;
    while(bank_count) _dos_freemem(FP_SEG(banks[--bank_count]));
    if(tile_cache) _dos_freemem(FP_SEG(tile_cache));
    if(halves[0]) _dos_freemem(FP_SEG(halves[0]));
    if(halves[1]) _dos_freemem(FP_SEG(halves[1]));
    if(frame) _dos_freemem(FP_SEG(frame));
    if(base) _dos_freemem(FP_SEG(base));
    tile_cache=halves[0]=halves[1]=base=frame=0;
    tile_count=0;
    memset(sprite,0,sizeof sprite);
    memset(tile_seg,0,sizeof tile_seg);
}

int backdrop(const char *name)
{
    int fd,ok;
    if(_dos_open(name,O_RDONLY,&fd)) return 0;
    ok=read_all(fd,pal,768) && read_all(fd,base,SIZE);
    _dos_close(fd);
    new_palette=ok;
    return ok;
}

int panorama(const char *name)
{
    int fd;
    pan_ready=0;
    if(_dos_open(name,O_RDONLY,&fd)) return 0;
    if(!halves[0]) halves[0]=allocate(PAN_HALF);
    if(!halves[1]) halves[1]=allocate(PAN_HALF);
    pan_ready=halves[0] && halves[1] && filelength(fd)==2L*PAN_HALF &&
              read_all(fd,halves[0],PAN_HALF) && read_all(fd,halves[1],PAN_HALF);
    _dos_close(fd);
    return pan_ready;
}

void scroll_frame(int offset)
{
    if(!scrolling) hud_dirty=1;
    scrolling=1;
    if(offset<0) offset=0;
    if(offset>PAN_WIDTH-WIDTH) offset=PAN_WIDTH-WIDTH;
    if(pan_ready){
        window91(FP_SEG(halves[0]),FP_SEG(frame),offset,VIEW_START);
        window91(FP_SEG(halves[1]),FP_SEG(frame),offset,VIEW_START+91*WIDTH);
    }else{
        linear(FP_SEG(base),FP_SEG(frame),VIEW_START,(SIZE-VIEW_START)/4);
    }
}

void dirty(int x,int y,int w,int h)
{
    int end=y+h,right=x+w;
    Range *r;
    if(scrolling){
        if(y<HUD_ROWS) hud_dirty=1;
        return;
    }
    if(x<0) x=0;
    if(y<0) y=0;
    if(right>320) right=320;
    if(end>200) end=200;
    if(right<=x || end<=y) return;
    x &= ~3;
    right=(right+3)&~3;
    r=&areas[cur][y>>2];
    for(y&=~3;y<end;y+=4,r++){
        if(r->left>x) r->left=x;
        if(r->right<right) r->right=right;
    }
}

void box(Page p,int x,int y,int w,int h,int c)
{
    if(x<0) {w+=x;x=0;}
    if(y<0) {h+=y;y=0;}
    if(w>320-x) w=320-x;
    if(h>200-y) h=200-y;
    if(w<=0 || h<=0) return;
    if(p==frame) dirty(x,y,w,h);
    p+=y*320u+x;
    while(h--){ _fmemset(p,c,w); p+=320; }
}

void stamp(Page p,int id,int x,int y)
{
    Page s;
    int w,h,top=0;
    if((unsigned)id>=SPRITE_LIMIT || !(s=sprite[id])) return;
    w=*s++; h=*s++;
    if(x>=320 || x+w<=0 || y>=200 || y+h<=0) return;
    if(p==frame){
        if(!scrolling) dirty(x,y,w,h);
        else if(y<HUD_ROWS){
            if(y+h<=HUD_ROWS) hud_dirty=1;
            else top=HUD_ROWS;
        }
    }
    if(y+h>200) h=200-y;
    while(y<top){
        while(*s++!=255) s+=1+*s;
        ++y;
        --h;
    }
    if(x>=0 && x+w<=320)
        spans(FP_SEG(s),FP_SEG(p),FP_OFF(s),FP_OFF(p)+y*320u+x,h);
    else
        clipped(FP_SEG(s),FP_SEG(p),FP_OFF(s),FP_OFF(p)+y*320u,x,h);
}

/* Store selected solid tiles on paragraph boundaries for one segment
 * lookup and sixteen unrolled four-dword rows per draw. */
int preload_tile(int id)
{
    Page src,dst;
    int y,x,n;
    if((unsigned)id>=SPRITE_LIMIT || !(src=sprite[id])) return 0;
    if(tile_seg[id]) return 1;
    if(tile_count==TILE_LIMIT || src[0]!=16 || src[1]!=16) return 0;
    if(!tile_cache) tile_cache=allocate(TILE_LIMIT*256);
    if(!tile_cache) return 0;
    dst=tile_cache+tile_count*256;
    src+=2;
    for(y=0;y<16;y++){
        x=0;
        while(*src!=255){
            if(*src++!=x) return 0;
            n=*src++;
            _fmemcpy(dst,src,n);
            src+=n;
            dst+=n;
            x+=n;
        }
        if(x!=16) return 0;
        ++src;
    }
    tile_seg[id]=FP_SEG(tile_cache)+tile_count*16;
    ++tile_count;
    return 1;
}

void tile16(int id,int x,int y)
{
    unsigned seg,rows;
    if(x>=320 || x<=-16 || y>=200 || y<=-16 || (unsigned)id>=SPRITE_LIMIT) return;
    seg=tile_seg[id];
    if(!seg || y<(scrolling?HUD_ROWS:0)){
        stamp(frame,id,x,y);
        return;
    }
    if(!scrolling) dirty(x,y,16,16);
    rows=y<=184?16:200-y;
    if((unsigned)x<=304)
        opaque16(seg,FP_SEG(frame),y*320u+x,rows);
    else if(x<0)
        edge16(seg,FP_SEG(frame),-x,y*320u,16+x,rows);
    else
        edge16(seg,FP_SEG(frame),0,y*320u+x,320-x,rows);
}

void snapshot(void)
{
    linear(FP_SEG(frame),FP_SEG(base),0,SIZE/4);
}

void refresh(void)
{
    int i;
    scrolling=0;
    linear(FP_SEG(base),FP_SEG(frame),0,SIZE/4);
    for(i=0;i<BANDS;i++){
        areas[cur][i].left=320;
        areas[cur][i].right=0;
        areas[!cur][i].left=0;
        areas[!cur][i].right=320;
    }
}

void retrace(void)
{
    while(inp(0x3da)&8) {}
    while(!(inp(0x3da)&8)) {}
}

void present(void)
{
    int i;
    Range *a=areas[cur], *b=areas[!cur];
    unsigned row=0,l,r;
    if(new_palette) outp(0x3c6,0);
    if(scrolling){
        row=hud_dirty?0:VIEW_START;
        linear(FP_SEG(frame),0xa000,row,(SIZE-row)/4);
        hud_dirty=0;
    }else{
        for(i=0;i<BANDS;i++,row+=1280,a++,b++){
            l=a->left<b->left?a->left:b->left;
            r=a->right>b->right?a->right:b->right;
            if(l<r) block(FP_SEG(frame),0xa000,row+l,(r-l)>>2,4);
            if(a->right) block(FP_SEG(base),FP_SEG(frame),row+a->left,
                               (a->right-a->left)>>2,4);
            b->left=320;
            b->right=0;
        }
        cur=!cur;
    }
    if(new_palette){
        outp(0x3c8,0);
        for(i=0;i<768;i++) outp(0x3c9,pal[i]);
        retrace();
        outp(0x3c6,255);
        new_palette=0;
    }
}
