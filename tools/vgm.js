// ST0607.zip contains 60 Hz Furnace captures for one YM3812 in rhythm mode.
// One file fits in a single DOS segment after removing redundant port writes.
const fs = require('fs')
function parse(d) {
    const word = p => d.readUInt32LE(p)
    if(d.toString('ascii',0,4)!=='Vgm ' || word(0x50)!==3579545)
        throw Error('Expected a single 3.579545 MHz YM3812')
    const frames=[]
    let row=[],loop=-1
    for(let p=0x34+word(0x34);;){
        if(p===0x1c+word(0x1c)){
            if(row.length)throw Error('Loop splits a frame')
            loop=frames.length
        }
        const c=d[p++]
        if(c===0x66)break
        if(c===0x62){frames.push(row);row=[];continue}
        if(c!==0x5a || p+2>d.length)throw Error('Unsupported VGM command at '+(p-1))
        row.push([d[p++],d[p++]])
    }
    if(row.length || frames.length*735!==word(0x18) || loop<0 ||
       (frames.length-loop)*735!==word(0x20))throw Error('Invalid VGM timing')
    return {frames,loop}
}
function mix(frames) {
    // OPL total level has two KSL bits. Adjust carriers and rhythm outputs
    // by 9 dB, leaving the FM modulation indices alone.
    const levels = new Set([0x43,0x44,0x45,0x4b,0x4c,0x4d,0x51,0x52,0x53,0x54,0x55])
    return frames.map(row=>row.map(([r,v])=>{
        // ST07's opening additive voice also routes the first operator out.
        if(levels.has(r) || (r===0x4a && v===0))v=(v&192)|Math.min(63,(v&63)+12)
        return [r,v]
    }))
}
function pack({frames,loop},voice,cue=0){
    const state=new Map(),end=new Map()
    for(const row of frames)for(const [r,v] of row)end.set(r,v)
    const data=[],header=Buffer.alloc(10)
    header.write('OPL1')
    header[8]=voice
    let snapshot=[],repeat,start
    for(let i=0;i<frames.length;i++){
        if(i===loop){
            repeat=data.length
            // A write is redundant only if both paths into the loop agree.
            for(const [r,v] of end)if(state.get(r)!==v)state.delete(r)
        }
        if(i===cue){
            start=data.length
            snapshot=[...state].flat()
        }
        const mark=data.length
        data.push(0)
        for(const [r,v] of frames[i]){
            if(state.get(r)===v)continue
            state.set(r,v)
            data.push(r,v)
            data[mark]++
        }
        if(data[mark]>255)throw Error('Too many writes')
    }
    const offset=header.length+snapshot.length
    if(offset+data.length>64000 || start===undefined)throw Error('Invalid OPL layout')
    header.writeUInt16LE(repeat+offset,4)
    header.writeUInt16LE(start+offset,6)
    header[9]=snapshot.length/2
    return Buffer.concat([header,Buffer.from(snapshot),Buffer.from(data)])
}
const tracks=[['ST06',1,64*60],['ST07',4,0]]
if(require.main===module)for(const [name,voice,cue] of tracks){
    const {frames,loop}=parse(fs.readFileSync('art/music/'+name+'.vgm'))
    const bytes=pack({frames:mix(frames),loop},voice,cue)
    fs.writeFileSync('dist/'+name+'.OPL',bytes)
    console.log(name,frames.length,'frames, loop',loop,bytes.length,'bytes')
}
module.exports={parse,mix,pack,tracks}
