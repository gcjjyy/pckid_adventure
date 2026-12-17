/* 60 Hz YM3812 재생기. IRQ0에서는 메모리와 애드립 포트만 사용한다. */
#include <dos.h>
#include <i86.h>
#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "system.h"
#include "stream.h"
#include "opl.h"

typedef unsigned char Byte;
static Byte __far *data;
static unsigned length,position,loop,phase,pending,voice;
static Byte owned[256],voice_regs[13];
static volatile Byte shadow[256],known[256],borrowed,silent;

/* The PIT runs at 1193182/4256 Hz. 10640/49716 is 60 Hz within 2 ppm.
 * Cap a single interrupt's bus traffic even on instrument changes. */
static void pump(unsigned budget)
{
    while(pending && budget--){
        unsigned r=data[position++],v=data[position++];
        --pending;
        if(r==1 || r==8 || r>=0x20){
            known[r]=1;
            shadow[r]=(Byte)v;
            if(!silent && (!borrowed || !owned[r])) opl_raw(r,v);
        }
    }
}

static void next_frame(void)
{
    if(position==length) position=loop;
    pending=data[position++];
    if(2*pending>length-position){
        position=loop;
        pending=0;
    }
}

static void interrupt_tick(void)
{
    phase+=10640u;
    if(phase>=49716u && !pending){
        phase-=49716u;
        next_frame();
    }else if(phase>=49716u) phase=49716u-10640u;
    if(pending) pump(12);
}

static void assign_voice(void)
{
    unsigned i,n=0,slot=voice<3?voice:voice+5;
    for(i=0x20;i<=0xe0;i+=0x20){
        if(i==0xa0 || i==0xc0) continue;
        voice_regs[n++]=(Byte)(i+slot);
        voice_regs[n++]=(Byte)(i+slot+3);
    }
    voice_regs[n++]=(Byte)(0xc0+voice);
    voice_regs[n++]=(Byte)(0xa0+voice);
    voice_regs[n]=(Byte)(0xb0+voice);
    memset(owned,0,sizeof owned);
    for(i=0;i<13;i++) owned[voice_regs[i]]=1;
}

unsigned stream_borrow(void)
{
    if(!borrowed){
        _disable();
        borrowed=1;
        opl_raw(0xb0+voice,0);
        _enable();
    }
    return voice;
}

void stream_release(void)
{
    unsigned i;
    if(!borrowed) return;
    /* The song continued to update shadow[] during the sound effect. */
    _disable();
    for(i=0;i<13;i++){
        unsigned r=voice_regs[i];
        if(known[r]) opl_raw(r,shadow[r]);
    }
    borrowed=0;
    _enable();
}

void stream_pause(int paused)
{
    unsigned r;
    if(!data) return;
    if(paused){
        timer_hook(0);
        borrowed=0;
        opl_quiet();
        return;
    }
    /* Restore operators and feedback before key-on and percussion. */
    for(r=0;r<256;r++) if(known[r] && (r<0xb0 || r>0xbf)) opl_raw(r,shadow[r]);
    for(r=0xb0;r<=0xbf;r++) if(known[r]) opl_raw(r,shadow[r]);
    silent=0;
    timer_hook(interrupt_tick);
}

void stream_close(void)
{
    if(!data) return;
    stream_pause(1);
    _dos_freemem(FP_SEG(data));
    data=0;
}

int stream_open(const char *path,int cue,int paused)
{
    int fd;
    long bytes;
    unsigned segment,got,first,start;
    stream_close();
    fd=open(path,O_RDONLY|O_BINARY);
    if(fd<0) return 0;
    bytes=filelength(fd);
    if(bytes<11 || bytes>64000L || _dos_allocmem(((unsigned)bytes+15)/16,&segment)){
        close(fd);
        return 0;
    }
    length=(unsigned)bytes;
    data=(Byte __far *)MK_FP(segment,0);
    if(_dos_read(fd,data,length,&got)) got=0;
    close(fd);
    if(got!=length || _fmemcmp(data,"OPL1",4)) goto bad;
    loop=data[4]+256u*data[5];
    first=10+2*data[9];
    start=cue?data[6]+256u*data[7]:first;
    voice=data[8];
    if(voice>5 || start<first || start>=length || loop<first || loop>=length) goto bad;
    assign_voice();
    memset((void *)known,0,sizeof known);
    phase=0;
    borrowed=0;
    /* A cue starts in the middle of a phrase. Build its complete state
     * silently, then load patches before triggering any held notes. */
    silent=(Byte)(paused || cue);
    if(cue){
        position=10;
        pending=data[9];
        pump(255);
    }
    position=start;
    next_frame();
    pump(255);
    if(!paused){
        if(cue) stream_pause(0);
        else timer_hook(interrupt_tick);
    }
    return 1;
bad:
    _dos_freemem(segment);
    data=0;
    return 0;
}
