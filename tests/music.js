// Compare the DOS byte stream with the original VGM timeline, including loops.
const assert = require('node:assert/strict')
const fs = require('node:fs')
const {arrangements} = require('../tools/vgm')

// Keep every change in order. Comparing only the final register file would
// miss a key-off/key-on pair or a drum retrigger within one 60 Hz tick.
function apply(state, writes) {
    const changes = []
    for (const [reg, value] of writes) {
        if (state[reg] !== value) changes.push((reg << 8) | value)
        state[reg] = value
    }
    return changes
}

const songs = Object.fromEntries(arrangements().map(([name, song])=>[name,song]))

function check(name, count, loop, voice, cue, sounding=[]) {
    const {frames,loop:repeatFrame} = songs[name]
    const file = fs.readFileSync('dist/' + name + '.OPL')
    assert.equal(frames.length, count)
    assert.equal(repeatFrame, loop)
    assert.equal(file.toString('ascii', 0, 4), 'OPL1')
    assert.ok(file.length <= 64000)
    assert.equal(file[8], voice)
    const repeat = file.readUInt16LE(4), start = file.readUInt16LE(6)
    let pos = 10
    function read(n) {
        assert.ok(pos + 2 * n <= file.length, name + ' truncated')
        return Array.from({length:n}, () => [file[pos++], file[pos++]])
    }
    const snapshot = read(file[9]), intro = pos
    for (const from of cue ? [0, cue] : [0]) {
        const expected = new Int16Array(256).fill(-1)
        const actual = expected.slice()
        pos = intro
        if (from) {
            for (let i = 0; i < from; i++) apply(expected, frames[i])
            apply(actual, snapshot)
            assert.deepEqual(actual, expected, name + ' cue snapshot')
            assert.equal(actual[0xbd], 0x3f)
            for (const ch of sounding) assert.ok(actual[0xb0 + ch] & 32)
            pos = start
        } else if (!cue) assert.equal(snapshot.length, 0)

        // Preserve held notes and drum state across two jumps to the loop.
        for (let pass = 0; pass < 3; pass++) {
            for (let i = pass ? loop : from; i < count; i++) {
                const where = name + ' pass ' + pass + ' tick ' + i
                if (i === loop) assert.equal(pos, repeat, where)
                if (i === cue) assert.equal(pos, start, where)
                const row = read(file[pos++])
                // The IRQ reader can send at least 4 x 12 writes per tick.
                if (loop===1 && i>0) assert.ok(row.length<=48, where)
                assert.deepEqual(apply(actual, row), apply(expected, frames[i]), where)
                assert.deepEqual(actual, expected, where)
            }
            assert.equal(pos, file.length)
            pos = repeat
        }
    }
    console.log(name, count, 'ticks + 2 loops OK', cue ? '(including cue '+cue+')' : '')
}

check('ST06', 5377, 1, 1, 64 * 60, [0,1,4,5])
check('ST07', 4609, 769, 4, 64 * 60, [2,3,4,5])
check('CAVE', 2049, 1, 4, 0)
check('FOREST', 3457, 1, 1, 0)
check('CHASE', 2561, 1, 4, 1281, [1,2,3,4,5])
check('MIX', 3073, 1, 4, 1537, [0,1,3,4,5])

// Check the downbeat and every tempo-adjusted pitch against the originals.
function compare(name,start,bar,parts,octave) {
    const state = () => new Int16Array(256).fill(-1)
    const mix = state(), six = state(), seven = state()
    const frames = songs[name].frames
    apply(mix,frames[0])
    let tick = 0
    for (let i=1;i<frames.length;i++) {
        while (tick < start*96 + Math.ceil(i*96/bar)) {
            apply(six,songs.ST06.frames[tick])
            apply(seven,songs.ST07.frames[tick++])
        }
        apply(mix,frames[i])
        assert.equal(mix[0xbd],parts[6]==='6'?six[0xbd]:seven[0xbd])
        for (let ch=0;ch<6;ch++) {
            const ref = parts[ch]==='6'?six:seven
            const hi = ref[0xb0+ch]
            assert.equal(mix[0xa0+ch],ref[0xa0+ch])
            assert.equal(mix[0xb0+ch],ch===4 && (hi&28)?hi+4*octave:hi)
            assert.equal(mix[0xc0+ch],ref[0xc0+ch])
        }
    }
}
compare('CAVE',24,128,'7777777',1)
compare('FOREST',8,144,'6666666',-1)
compare('CHASE',8,80,'7777777',0)
compare('MIX',8,96,'6767766',0)
