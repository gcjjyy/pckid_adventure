// Compare the DOS byte stream with the original VGM timeline, including loops.
const assert = require('node:assert/strict')
const fs = require('node:fs')
const {parse, mix} = require('../tools/vgm')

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

function check(name, count, loop, voice, cue) {
    const source = parse(fs.readFileSync('art/music/' + name + '.vgm'))
    const frames = mix(source.frames)
    const file = fs.readFileSync('dist/' + name + '.OPL')
    assert.equal(frames.length, count)
    assert.equal(source.loop, loop)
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
            for (const ch of [0, 1, 4, 5]) assert.ok(actual[0xb0 + ch] & 32)
            pos = start
        } else if (!cue) assert.equal(snapshot.length, 0)

        // Preserve held notes and drum state across two jumps to the loop.
        for (let pass = 0; pass < 3; pass++) {
            for (let i = pass ? loop : from; i < count; i++) {
                const where = name + ' pass ' + pass + ' tick ' + i
                if (i === loop) assert.equal(pos, repeat, where)
                if (i === cue) assert.equal(pos, start, where)
                const row = read(file[pos++])
                assert.deepEqual(apply(actual, row), apply(expected, frames[i]), where)
                assert.deepEqual(actual, expected, where)
            }
            assert.equal(pos, file.length)
            pos = repeat
        }
    }
    console.log(name, count, 'ticks + 2 loops OK', cue ? '(including 64s cue)' : '')
}

check('ST06', 5377, 1, 1, 64 * 60)
check('ST07', 4609, 769, 4, 0)
