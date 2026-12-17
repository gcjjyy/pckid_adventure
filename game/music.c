/* 피시키드의 모험 - 애드립 악보와 효과음.
 * 내장 악보에서는 6~8번을 효과음으로 쓴다.
 * VGM 재생 중에는 리듬 모드를 유지하고 보조 성부를 잠깐 빌린다.
 */
#include "music.h"
#include "../engine/opl.h"
#include "../engine/stream.h"

typedef unsigned char Byte;

/* Each operator has mode, attenuation, AD, SR and waveform. */
static const OplPatch flute = {
    {0x21,0x1d,0xc3,0x47,0}, {0x61,0x06,0xc3,0x27,0}, 0x04
};
static const OplPatch reed = {
    {0x22,0x1d,0xd5,0x57,0}, {0x21,0x07,0xe4,0x28,0}, 0x06
};
static const OplPatch glass = {
    {0x03,0x16,0xe5,0x45,0}, {0x01,0x09,0xf4,0x35,0}, 0x02
};
static const OplPatch brass = {
    {0x21,0x12,0xc4,0x37,0}, {0x61,0x07,0xd4,0x28,0}, 0x08
};
static const OplPatch harp = {
    {0x02,0x1e,0xf6,0x86,0}, {0x01,0x0d,0xf5,0x77,0}, 0x02
};
static const OplPatch celesta = {
    {0x06,0x20,0xf5,0x64,0}, {0x01,0x10,0xf4,0x55,0}, 0x00
};
static const OplPatch bass = {
    {0x01,0x13,0xf8,0x76,0}, {0x21,0x09,0xf4,0x3a,0}, 0x06
};
static const OplPatch pulse = {
    {0x21,0x12,0xe4,0x28,1}, {0x21,0x09,0xe4,0x2a,0}, 0x0a
};
static const OplPatch kit[] = {
    {{0x01,0x11,0xfa,0xa9,0}, {0x01,0x03,0xf7,0xaa,0}, 0x02},
    {{0x0b,0x03,0xfc,0x9a,0}, {0x01,0x0a,0xf7,0xbb,0}, 0x0e},
    {{0x0d,0x06,0xfa,0xba,2}, {0x07,0x12,0xf9,0xbc,0}, 0x0e}
};
static const OplPatch effects[] = {
    {{0x22,0x1c,0xf7,0x55,0}, {0x21,0x06,0xf5,0x2b,0}, 0x04},
    {{0x05,0x08,0xf7,0x57,0}, {0x01,0x07,0xf6,0x6a,0}, 0x0c},
    {{0x03,0x1a,0xf6,0x55,0}, {0x01,0x05,0xf5,0x56,0}, 0x02}
};

/* Diatonic notes, relative to the tonic. c d e f g a b, C starts
 * the next octave, h is the raised seventh in minor, k is flat 2.
 * A dash holds the previous note and a dot releases it. */
static const Byte scale[][11] = {
    {9,11,0,2,4,5,7,11,0,0,1}, {8,10,0,2,3,5,7,11,0,0,1}
};
enum { I, ii, iii, IV, V, vi, iM, ivM, bVI, bIII, bVII, bII, Vs };
static const Byte changes[][4] = {
    {0,4,7,14}, {2,5,9,12}, {4,7,11,14}, {5,9,12,14},
    {7,11,14,17}, {9,12,16,19}, {0,3,7,14}, {5,8,12,15},
    {8,12,15,19}, {3,7,10,14}, {10,14,17,19}, {1,5,8,13},
    {7,12,14,17}
};

typedef struct {
    Byte chord;
    char melody[16];
} Bar;

/* Bass and harp use 0..3 for chord tones, 4..7 for the octave above.
 * Percussion: X kick, s snare, o hi-hat, + kick/hat, * snare/hat. */
typedef struct {
    char bass[16], harp[16], drums[16];
} Beat;

/* 타이틀 - 종이비행기 */
static const Bar title[] = {
    {I,   "e-g.C---D-C.g-e."},
    {IV,  "a---g-f.e---c-.."},
    {ii,  "d-f.a---C-a.f-d."},
    {V,   "g-----..d-e.f-g."},
    {vi,  "a-C.E---D---C-a."},
    {IV,  "f-a.C---g-f.e-d."},
    {V,   "b---g-d.f---e-d."},
    {I,   "c---..g.e-----.."}
};
static const Beat glide[] = {
    {"0--...2.4--.2-..","..1-..2...3-..2.", "X...o...X...o..."},
    {"0--.2-..4--.2-..","..2-..3...2-..1.", "X...o...X...o.o."}
};

/* 스테이지 1 - 바람 우체국 */
static const Bar hills[] = {
    {I,   "c.e.g-.e..g.a-g."},
    {IV,  "f.a.C---..a.g-f."},
    {I,   "e.g.C-.g..e.d-c."},
    {V,   "d---..g...d.e-f."},
    {vi,  "e.g.a-.C..E.D-C."},
    {ii,  "a-f.d---..f.a-C."},
    {V,   "b-g.d-g.f-e.d-b."},
    {I,   "C-----..g.e.d..."},
    {IV,  "a---C-a.f---e-f."},
    {iii, "g---b-g.e---d-e."},
    {ii,  "f-a.C-a.D-C.a-f."},
    {V,   "g-----..d.g.b..."},
    {vi,  "C-E.D-C.a---g-a."},
    {IV,  "C-a.f-d.e-f.g-a."},
    {V,   "b---..g.D-b.g-d."},
    {I,   "e-g.C---..g.e-d."}
};
static const Beat bounce[] = {
    {"0--.2.4.0--.2.4.", "..1...2...3...2.", "+.o.*.o.+.o.*.o."},
    {"0--.2.4.0-2.4-2.", "..2...3...2...1.", "+.o.*.oX+.o.*.os"}
};

/* 스테이지 2 - 자수정 호수 */
static const Bar cave[] = {
    {iM,   "g-----e.d---c---"},
    {bVI,  "...aC-----..g---"},
    {bIII, "b-----g.e---d---"},
    {bVII, "f-d-----....g-a."},
    {ivM,  "C-----a.g---f---"},
    {iM,   "...eg-----..D---"},
    {bVI,  "E---D-C.g-------"},
    {V,    "...hD-----..f---"},
    {iM,   "e---g---C---D-E."},
    {bVII, "D-----b.f---d---"},
    {bVI,  "e---g---a---C-E."},
    {bIII, "G-------..E.D-b."},
    {ivM,  "a-----C.f---g-a."},
    {bVI,  "C---g---e---g---"},
    {Vs,   "d---f---C---D---"},
    {V,    "h-------..g.f-d."}
};
static const Beat lake[] = {
    {"0-------....2---", "0-2-3-..1-2-4-..", "X.....o.....o..."},
    {"0-------2---....", "0-2-1-..3-2-1-..", "X.....o.X......." }
};

/* 스테이지 3 - 자정의 태엽. 3/4박자 */
static const Bar tower[] = {
    {iM,   "c-g.e-g.c-g."},
    {iM,   "D---C-h.g-.."},
    {bVI,  "a-e.g-e.a-C."},
    {V,    "h---d-f.g-.."},
    {ivM,  "f-a.C-a.f-C."},
    {bIII, "b---g-e.d-.."},
    {bII,  "k-f.a-f.k-a."},
    {V,    "g---h---D-.."},
    {iM,   "E-D.C-g.e-g."},
    {bVII, "f-d.b---g-f."},
    {bVI,  "e-c.a---C-D."},
    {bIII, "E---b---g-.."},
    {ivM,  "C-a.f-a.C-a."},
    {iM,   "g-e.c-e.g-e."},
    {V,    "d-f.g-h.D-h."},
    {iM,   "C-----..g-e."}
};
static const Beat clockwork[] = {
    {"0--.2-..2-..", "..2.1.2.3.2.", "+.o.o.o.*.o."},
    {"0--.2-..4-..", "..1.2.3.2.1.", "+.o.o.o.*.os"}
};

/* 하늘소 - 돌진 경보 */
static const Bar boss[] = {
    {iM,   "c.c.g-.c..g.a-g."},
    {bII,  "k.k.f-.k..f.a-f."},
    {iM,   "c.c.g-.c..g.C-g."},
    {V,    "h---g-f.d---h-g."},
    {iM,   "c.g.e-c.g.e.c-g."},
    {bVI,  "a.g.e-c.a.g.e-c."},
    {ivM,  "f.a.C-f.a.C.E-C."},
    {V,    "D---h---g.f.d.h."},
    {iM,   "C---..g.E---D-C."},
    {bVII, "b---..f.D---C-b."},
    {bVI,  "a---..e.C---b-a."},
    {V,    "g-f.d-h.g---..d."},
    {ivM,  "f-f.a-C.E-C.a-f."},
    {bII,  "k-k.f-a.C-a.f-k."},
    {Vs,   "g.g.d.g.f.g.C.g."},
    {V,    "h.D.F.D.h.g.f.d."}
};
static const Beat march[] = {
    {"0.0.4.0.2.0.4-2.", "0.2.1.2.4.2.1.2.", "+.oX*.o.+.oX*.oo"},
    {"0.0.4.0.2.4.2.0.", "0.1.2.3.4.3.2.1.", "+.o.*.oX+.o.*sss"}
};

/* 엔딩 - 돌아온 아침 */
static const Bar ending[] = {
    {I,   "c-e.g-C.E-----.."},
    {V,   "D---b-g.f-----.."},
    {vi,  "e-a.C-E.G---E-D."},
    {IV,  "C-----..a---g-f."},
    {ii,  "d-f.a-C.D---C-a."},
    {V,   "b-D.F-D.b-g.d-g."},
    {I,   "C-E.G---E---D-C."},
    {I,   "C---------......"}
};

typedef struct {
    unsigned root, minor, length, rows, even, odd;
    const Bar *score;
    const Beat *beat;
    const OplPatch *lead, *arp, *low;
} Song;

#define SCORE(a) (sizeof(a) / sizeof((a)[0]))
enum { TITLE_SCORE, HILLS_SCORE, CAVE_SCORE, TOWER_SCORE, BOSS_SCORE, END_SCORE };
static const Song songs[] = {
    {60,0,SCORE(title), 16,5,4,title, glide,     &flute,&celesta,&bass},
    {62,0,SCORE(hills), 16,5,3,hills, bounce,    &reed, &harp,   &bass},
    {62,1,SCORE(cave),  16,6,6,cave,  lake,      &glass,&celesta,&bass},
    {64,1,SCORE(tower), 12,5,5,tower, clockwork, &reed, &glass,  &pulse},
    {60,1,SCORE(boss),  16,4,3,boss,  march,     &brass,&harp,   &pulse},
    {60,0,SCORE(ending),16,5,4,ending,bounce,    &brass,&celesta,&bass}
};

/* Bit 7 retriggers, unmarked notes bend the pitch. 1 is a rest. */
#define HIT(n) ((n) | 128)
static const Byte jump[] = {HIT(59),62,66,70,73,75,76,0};
static const Byte air[] = {HIT(72),76,79,HIT(83),86,88,89,0};
static const Byte shot[] = {HIT(84),76,65,55,46,0};
static const Byte hit[]  = {HIT(65),53,38,32,0};
static const Byte gem[]  = {HIT(81),81,HIT(88),88,88,0};
static const Byte hurt[] = {HIT(64),60,57,54,51,HIT(58),55,52,49,46,43,0};
static const Byte door[] = {
    HIT(60),60,HIT(64),64,HIT(67),67,HIT(72),72,HIT(79),79,79,79,0
};
static const Byte boom[] = {
    HIT(59),41,31,HIT(52),37,32,HIT(46),37,33,31,28,26,24,22,20,17,0
};
static const Byte select_fx[] = {HIT(69),69,HIT(76),76,0};
static const Byte win[] = {
    HIT(60),60,HIT(67),67,HIT(72),72,1,1,HIT(76),76,76,1,
    HIT(79),79,79,1,HIT(84),84,84,84,84,84,84,0
};

typedef struct {
    Byte lane, priority;
    const Byte *notes;
} Effect;

typedef struct {
    Byte priority, pitch, lane;
    const Byte *next;
} Player;

static const Effect fx[FX_COUNT] = {
    {2,1,jump}, {0,1,shot}, {1,1,hit}, {2,2,gem}, {0,3,hurt},
    {2,3,door}, {1,2,boom}, {2,2,select_fx}, {2,4,win}, {2,2,air}
};
static Player players[3];
static const Song *song;
static unsigned bar, row, countdown, kick;
static int enabled, muted, streaming, patch;
static unsigned fx_voice;

static void reset_players(void)
{
    unsigned n;
    for (n = 0; n < 3; ++n) players[n].next = 0;
    patch = -1;
    kick = 0;
}

static void load_score(void)
{
    opl_patch(0, song->lead);
    opl_patch(1, song->arp);
    opl_patch(2, song->low);
}

static void load_instruments(void)
{
    unsigned n;
    for (n = 0; n < 3; ++n) {
        opl_patch(3+n, &kit[n]);
        opl_patch(6+n, &effects[n]);
    }
    if (song) load_score();
}

void music_init(void)
{
    opl_init();
    enabled = 1;
    muted = 0;
    song = 0;
    reset_players();
}

void music_song(int index)
{
    static const struct { const char *file; Byte cue,score; } tracks[] = {
        {0,           0,TITLE_SCORE},
        /* 스테이지 */
        {"ST07.OPL",  0,HILLS_SCORE},
        {"CAVE.OPL",  0,CAVE_SCORE},
        {"ST06.OPL",  0,TOWER_SCORE},
        {"FOREST.OPL",0,CAVE_SCORE},
        {"MIX.OPL",   1,TOWER_SCORE},
        /* 여왕벌, 갑옷 기사, hachya, 박쥐, 하늘소 */
        {"CHASE.OPL", 0,BOSS_SCORE},
        {"ST07.OPL",  1,BOSS_SCORE},
        {"MIX.OPL",   0,BOSS_SCORE},
        {"CHASE.OPL", 1,BOSS_SCORE},
        {"ST06.OPL",  1,BOSS_SCORE},
        {0,           0,END_SCORE}
    };
    if (!enabled) return;
    if (streaming) stream_close();
    else opl_quiet();
    reset_players();
    streaming = 0;
    song = 0;
    kick = bar = row = countdown = 0;
    if (index >= 0 && index < (int)SCORE(tracks)) {
        if (tracks[index].file && stream_open(tracks[index].file,tracks[index].cue,muted)) {
            streaming = 1;
            return;
        }
        song = &songs[tracks[index].score];
        if (!muted) load_instruments();
    }
}

void music_stop(void)
{
    if (streaming) stream_close();
    else if (enabled) opl_quiet();
    streaming = 0;
    song = 0;
    enabled = 0;
}

void music_mute(int flag)
{
    if (!enabled || muted == (flag != 0)) return;
    muted = (flag != 0);
    if (streaming) {
        reset_players();
        stream_pause(muted);
        return;
    }
    if (muted) {
        reset_players();
        opl_quiet();
    } else load_instruments();
}

void music_fx(int id)
{
    const Effect *e;
    Player *p;
    if (!enabled || muted || id < 0 || id >= FX_COUNT) return;
    e = &fx[id];
    p = &players[streaming ? 0 : e->lane];
    if (p->next && (p->priority > e->priority ||
        (streaming && id == FX_SHOOT && p->priority == e->priority))) return;
    p->next = e->notes;
    p->lane = e->lane;
    p->priority = e->priority;
    p->pitch = 0;
}

static void effect_tick(unsigned v, Player *p)
{
    unsigned n;
    if (!p->next) return;
    n = *p->next++;
    if (!n) {
        opl_off(v);
        p->next = 0;
    } else if (n == 1) opl_off(v);
    else if (n & 128) opl_note(v, n & 127);
    else if (n != p->pitch) opl_slide(v, n);
    p->pitch = (Byte)(n & 127);
}

static void melody(char c)
{
    unsigned octave = 0;
    if (c == '-') return;
    if (c == '.') {
        opl_off(0);
        return;
    }
    if (c >= 'A' && c <= 'K') {
        octave = 12;
        c += 'a' - 'A';
    }
    if (c >= 'a' && c <= 'k')
        opl_note(0, song->root + octave + scale[song->minor][c - 'a']);
}

static void chord_note(unsigned v, char c, unsigned root, const Byte *notes)
{
    unsigned n;
    if (c == '.') opl_off(v);
    else if (c >= '0' && c <= '7') {
        n = c - '0';
        opl_note(v, root + notes[n & 3] + (n >= 4 ? 12 : 0));
    }
}

static void next_row(void)
{
    const Bar *b = &song->score[bar];
    const Beat *beat = &song->beat[bar & 1];
    const Byte *notes = changes[b->chord];
    char d = beat->drums[row];

    melody(b->melody[row]);
    chord_note(1, beat->harp[row], song->root, notes);
    chord_note(2, beat->bass[row], song->root - 24, notes);
    if (d == '+' || d == 'X') {
        opl_note(3, 50);
        kick = 2;
    }
    if (d == '*' || d == 's') opl_note(4, 58);
    if (d == '+' || d == '*' || d == 'o') opl_note(5, 80);
    countdown = (row & 1) ? song->odd : song->even;
    if (++row == song->rows) {
        row = 0;
        if (++bar == song->length) bar = 0;
    }
}

void music_tick(void)
{
    unsigned n;
    if (!enabled || muted) return;
    if (streaming) {
        Player *p = &players[0];
        if (p->next) {
            if (patch != p->lane) {
                fx_voice = stream_borrow();
                patch = p->lane;
                opl_patch(fx_voice,&effects[patch]);
            }
            effect_tick(fx_voice,p);
            if (!p->next) {
                stream_release();
                patch = -1;
            }
        }
        return;
    }
    for (n = 0; n < 3; ++n) effect_tick(6 + n, &players[n]);
    if (!song) return;
    if (kick) {
        --kick;
        opl_slide(3, kick ? 38 : 32);
    }
    if (!countdown) next_row();
    --countdown;
}
