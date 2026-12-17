// Convert full resolution GPT Image atlases into indexed DOS sprites.
// Work in the build step only. No scaling, transparency tests or quantization at runtime.
const {execFileSync}=require('child_process');
function convert(args, input){
    return execFileSync('convert',args,{input,maxBuffer:32*1024*1024})
}
const raw = (args,input) => convert([...args,'-alpha','off','-depth','8','rgb:-'],input)
function sheet(file,cols,rows,green=false){
    const [W,H]=convert([file,'-format','%w %h','info:']).toString().split(' ').map(Number)
    const buf=raw([file]);
    function key(i){
        const r=buf[i],g=buf[i+1],b=buf[i+2]
        return green?g>78&&g>r*1.6&&g>b*1.55:Math.min(r,b)>68&&Math.min(r,b)>g*1.8&&Math.abs(r-b)<86
    }
    // Trim each cell by its occupied rows and columns. Reject small JPEG specks.
    return Array.from({length:cols*rows},(_,n)=>{
        const left=Math.round(n%cols*W/cols),top=Math.round(Math.floor(n/cols)*H/rows)
        const cw=Math.floor(W/cols),ch=Math.floor(H/rows)
        const xs=new Array(cw).fill(0),ys=new Array(ch).fill(0)
        for(let y=0;y<ch;y++)for(let x=0;x<cw;x++)
            if(!key(((y+top)*W+x+left)*3)){xs[x]++;ys[y]++}
        const x0=left+xs.findIndex(v=>v>4),y0=top+ys.findIndex(v=>v>4)
        const w=left+xs.findLastIndex(v=>v>4)-x0+1,h=top+ys.findLastIndex(v=>v>4)-y0+1
        return (width,height,{soft=false,dx=0,dy=0,scale=1}={})=>{
            let k=Math.min((width-1)/w,(height-1)/h)*scale
            const sw=Math.min(width,Math.round(w*k)),sh=Math.min(height,Math.round(h*k))
            const pixels=Array.from({length:height},()=>new Array(width).fill(null))
            for(let v=0;v<sh;v++)for(let u=0;u<sw;u++){
                // Area sample against an alpha matte. A dark line crossing the cell
                // carries extra weight to keep tiny eyes/ink outlines legible.
                const c=[0,0,0];let total=0,visible=0,weight=0
                for(let j=0;j<8;j++)for(let i=0;i<8;i++){
                    const x=x0+Math.floor((u+(i+.5)/8)*w/sw)
                    const y=y0+Math.floor((v+(j+.5)/8)*h/sh)
                    const a=(y*W+x)*3
                    total++
                    if(key(a))continue
                    const z=(!soft && buf[a]<55&&buf[a+1]<55&&buf[a+2]<83)?1.64:1
                    visible++
                    weight+=z
                    for(let t=0;t<3;t++) c[t]+=buf[a+t]*z
                }
                if(visible/total<(soft?.48:.38))continue
                const xx=Math.round((width-sw)/2)+u+dx,yy=height-sh+v+dy
                if(xx<0||yy<0||xx>=width||yy>=height)throw Error(file+' clipped '+n)
                pixels[yy][xx]=c.map((q,t)=>{
                    let color=q/weight
                    if(soft)color=color*.78+[19,25,41][t]
                    else color=visible/total<.72?color*.5:(color-122)*1.20+122
                    return Math.max(0,Math.min(255,Math.round(color)))
                })
            }
            return pixels
        }
    })
}
function extract(){
    const kids=sheet('art/hero/sheet.png',4,3)
    const enemies=sheet('art/foes/enemies.png',4,3,true)
    const king=sheet('art/foes/boss.png',3,2,true)
    const hachya=sheet('art/foes/hachya.png',3,2,true)
    const props=sheet('art/props.png',3,3)
    let groups=[{}, {}, {}, {}]
    props.slice(0,8).forEach((get,i)=>{
        const size=[84,76,92,69,76,86,84,71][i]
        groups[0]['PROP'+i]=get(size,size,{soft:true})
    })
    groups[0].RABBIT=props[8](29,28)
    kids.forEach((get,i)=>groups[1]['KID'+i]=get(40,44,{dx:i===10?1:0,dy:[2,5,7].includes(i)?-1:0,scale:[3,6].includes(i)?.96:1}))
    enemies.forEach((get,i)=>groups[2]['FOE'+i]=get(32,30))
    for(let i=0;i<4;i++)groups[2]['GUARD'+i]=enemies[[6,7,10,11][i]](48,44)
    // Keep the feet on a common baseline and the torso centered when throwing.
    king.forEach((get,i)=>groups[2]['KING'+i]=get(64,74,{
        scale:[1,1,.99,.87,.91,.95][i],dx:i===2?5:0
    }))
    // Normalise the six silhouettes to the same cap size, including the crouch.
    hachya.forEach((get,i)=>groups[3]['HACHYA'+i]=get(56,60,{
        scale:[1,.85,.89,.94,.96,.96][i]
    }))
    for(let i=0;i<2;i++)groups[3]['BAT'+i]=enemies[2+i](48,44)
    return groups
}
function quantize(rgb,w,h,n) {
    let palette=raw(['-size',w+'x'+h,'-depth','8','rgb:-','+dither','-colors',String(n),'-unique-colors'],rgb)
    return Array.from({length:palette.length/3},(_,i)=>palette.slice(i*3,i*3+3))
}
// Serpentine Floyd-Steinberg. Error never diffuses into transparent pixels.
function indexed(rows,pal,gain){
    let w=rows[0].length, h=rows.length
    let out=rows.map(row=>row.map(()=>0)),cur=new Float32Array(3*(w+2))
    for(let y=0;y<h;y++){
        const next=new Float32Array(cur.length),dir=y&1?-1:1
        for(let i=0;i<w;i++){
            const x=dir===1?i:w-i-1, color=rows[y][x], at=(x+1)*3
            if(!color) continue
            const r=color[0]+cur[at],g=color[1]+cur[at+1],b=color[2]+cur[at+2]
            let min=Infinity,best=1
            for(let n=1;n<pal.length;n++){
                const a=pal[n], dr=r-a[0],dg=g-a[1],db=b-a[2]
                const d=dr*dr*3+dg*dg*4+db*db*2
                if(d<min){ min=d;best=n }
            }
            out[y][x]=best
            for(let c=0;c<3;c++){
                const p=at+c,e=(color[c]+cur[p]-pal[best][c])*gain/16
                cur[p+3*dir]+=7*e;next[p-3*dir]+=3*e;next[p]+=5*e;next[p+3*dir]+=e
            }
        }
        cur=next
    }
    return out
}
function palette(groups,base){
    const pixels=groups.flatMap(g=>Object.values(g).flat(2).filter(Boolean))
    const data=Buffer.from(pixels.flat())
    const computed=quantize(data.subarray(0,Math.floor(pixels.length/64)*192),64,Math.floor(pixels.length/64),56)
    return [...base,...['fffbcf','e5ff76','bdde5d','ffe7ab','ffab89','ed560e','971605','10102a'].map(c=>Buffer.from(c,'hex')),...computed]
}
function background(i,pal){
    const w=i?480:320,h=i?182:200
    const cmd=i>=4?['art/night.png','-crop','1254x627+0+'+(627*(i-4)),'+repage']:
        i?['art/worlds.png','-crop','1024x512+0+'+(512*(i-1)),'+repage']:['art/title.png']
    const pixels=raw([...cmd,'-resize',w+'x'+h+'!'])
    let table=[...pal,...quantize(pixels,w,h,256-pal.length)]
    if(table.length>256) throw Error('palette overflow')
    const rgb=Array.from({length:h},(_,y)=>Array.from({length:w},(_,x)=>{
        const p=(y*w+x)*3
        return pixels.subarray(p,p+3)
    }))
    return {table,rows:indexed(rgb,table,.95)}
}
module.exports={extract,palette,background,indexed,convert}
