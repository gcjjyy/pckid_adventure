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
// Both songs use 96 VGM ticks per bar. Prepare excerpts at build time so
// even the duet plays as one standard OPL1 stream, with a single IRQ reader.
const BAR=96
function excerpt(source,start,bars,tempo){
    const first=BAR*start
    const frames=Array.from({length:bars*tempo},()=>[])
    for(let i=0;i<bars*BAR;i++)
        frames[Math.floor(i*tempo/BAR)].push(...source[first+i])

    // Start and loop on the same downbeat. Preload its patches once, then
    // release and retrigger only the sounding notes and drums on each pass.
    const state=new Map(source.slice(0,first).flat().concat(frames[0]))
    const patch=[],off=[],on=[]
    for(const [r,v] of state){
        if(r>=0xb0 && r<=0xb8 || r===0xbd){
            off.push([r,v & (r===0xbd?0xe0:0xdf)])
            on.push([r,v])
        }else patch.push([r,v])
    }
    frames[0]=off.concat(patch,on)
    frames.unshift(patch.concat(off))
    return {frames,loop:1}
}

// Soften percussion and accompaniment, keeping the top two KSL bits intact.
function shade(source,octave,backing){
    return source.map(row=>row.map(([r,v])=>{
        if(r>=0x51 && r<=0x55 || backing.includes(r))
            v=(v&192)|Math.min(63,(v&63)+10)
        if(r===0xb4 && (v&0x1c))v+=octave*4
        return [r,v]
    }))
}

function arrangements(){
    const load=name=>{
        const {frames,loop}=parse(fs.readFileSync('art/music/'+name+'.vgm'))
        return {frames:mix(frames),loop}
    }
    const six=load('ST06'),seven=load('ST07')
    // ST07 melody, echo and moving harmony (channels 3, 4, 1) over
    // ST06's riff, A pedal, bass and rhythm kit. Keep both operators of
    // each selected channel, including their envelope and wave registers.
    function fromSeven([r]){
        if(r>=0xa0 && r<0xe0)return [1,3,4].includes(r&15)
        return r>=0x20 && [1,4,8,11,9,12].includes(r&31)
    }
    const duet=seven.frames.map((row,i)=>
        six.frames[i].filter(pair=>!fromSeven(pair)).concat(row.filter(fromSeven)))
    return [
        ['ST06',six,1,64*60],
        ['ST07',seven,4,64*60],
        ['CAVE',excerpt(shade(seven.frames,1,[0x43,0x44,0x4d]),24,16,128),4,0],
        ['FOREST',excerpt(shade(six.frames,-1,[0x45,0x4b]),8,24,144),1,0],
        ['CHASE',excerpt(seven.frames,8,32,80),4,1+16*80],
        ['MIX',excerpt(duet,8,32,BAR),4,1+16*BAR]
    ]
}
if(require.main===module)for(const [name,{frames,loop},voice,cue] of arrangements()){
    const bytes=pack({frames,loop},voice,cue)
    fs.writeFileSync('dist/'+name+'.OPL',bytes)
    console.log(name,frames.length,'frames, loop',loop,bytes.length,'bytes')
}
module.exports={parse,mix,pack,arrangements}
