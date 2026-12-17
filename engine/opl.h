#ifndef PK_OPL_H
#define PK_OPL_H

/* YM3812 / AdLib. Each voice is one pair of operators. */
#define OPL_VOICES 9

typedef struct {
    unsigned char mode, level, attack_decay, sustain_release, wave;
} OplOperator;

typedef struct {
    OplOperator modulator, carrier;
    unsigned char feedback;
} OplPatch;

void opl_init(void);
/* Both port writes must be inside the same interrupt-disabled region. */
void opl_raw(unsigned reg, unsigned value);
void opl_patch(unsigned voice, const OplPatch *patch);
/* MIDI notes 12..107. Slide preserves the current envelope. */
void opl_note(unsigned voice, unsigned note);
void opl_slide(unsigned voice, unsigned note);
void opl_off(unsigned voice);
/* Hard mute also clears operator levels. Reload patches before playing. */
void opl_quiet(void);

#endif
