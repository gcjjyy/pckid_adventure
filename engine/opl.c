/* 9채널 애드립 드라이버. IRQ와 메인 루프가 두 포트를 공유한다. */
#include <conio.h>
#include <i86.h>
#include "opl.h"

#define OPL_ADDR 0x388
#define OPL_DATA 0x389
#define KEY_ON   0x20

static const unsigned char slot[OPL_VOICES] = {
    0, 1, 2, 8, 9, 10, 16, 17, 18
};
static unsigned char key[OPL_VOICES];

void opl_raw(unsigned reg, unsigned value)
{
    unsigned n;
    /* YM3812 address/data recovery delays on the ISA bus. */
    outp(OPL_ADDR, reg);
    for (n = 0; n < 6; ++n) inp(OPL_ADDR);
    outp(OPL_DATA, value);
    for (n = 0; n < 35; ++n) inp(OPL_ADDR);
}

static void reg_write(unsigned reg, unsigned value)
{
    _disable();
    opl_raw(reg,value);
    _enable();
}

void opl_quiet(void)
{
    unsigned v;
    reg_write(0xbd,0);
    for (v = 0; v < OPL_VOICES; ++v) {
        reg_write(0x40 + slot[v], 63);
        reg_write(0x43 + slot[v], 63);
        reg_write(0xb0 + v, 0);
        key[v] = 0;
    }
}

void opl_init(void)
{
    reg_write(0x01, 0x20); /* enable waveforms */
    reg_write(0x08, 0);
    reg_write(0xbd, 0);    /* use melodic channels 6..8 */
    opl_quiet();
}

void opl_off(unsigned voice)
{
    if (voice < OPL_VOICES && (key[voice] & KEY_ON)) {
        key[voice] &= ~KEY_ON;
        reg_write(0xb0 + voice, key[voice]);
    }
}

static void set_operator(unsigned s, const OplOperator *op)
{
    reg_write(0x20 + s, op->mode);
    reg_write(0x40 + s, op->level);
    reg_write(0x60 + s, op->attack_decay);
    reg_write(0x80 + s, op->sustain_release);
    reg_write(0xe0 + s, op->wave);
}

void opl_patch(unsigned voice, const OplPatch *patch)
{
    if (voice >= OPL_VOICES) return;
    opl_off(voice);
    set_operator(slot[voice], &patch->modulator);
    set_operator(slot[voice] + 3, &patch->carrier);
    reg_write(0xc0 + voice, patch->feedback);
}

void opl_slide(unsigned voice, unsigned note)
{
    static const unsigned fnum[] = {
        345,365,387,410,435,460,488,517,547,580,615,651
    };
    unsigned block, freq, hi;
    if (voice >= OPL_VOICES || note < 12 || note > 107) return;
    block = note / 12 - 1;
    freq = fnum[note % 12];
    hi = KEY_ON | (block << 2) | (freq >> 8);
    reg_write(0xa0 + voice, freq & 255);
    if (key[voice] != hi) {
        key[voice] = (unsigned char)hi;
        reg_write(0xb0 + voice, hi);
    }
}

void opl_note(unsigned voice, unsigned note)
{
    opl_off(voice);
    opl_slide(voice, note);
}
