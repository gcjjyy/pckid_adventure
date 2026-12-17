// VGA 공용색과 장면별 색을 한 DAC 팔레트에 넣는다.
const fs=require('fs');
const colors=(`060723 121032 262050 3c3472 605492 918ac0 cccbec ffffff
  fff7c2 ffda9d ffa078 e06459 883442 451935 653225 a54327
  ffec84 ffcc32 ff9414 f96309 dc3510 a31724 ff3853 ff8282
  f4ff9b d1f74c 92dc38 4daf36 19844a 106349 114744 152e39
  dcffff 72f7ff 20dae1 11a6cf 1077b4 104289 16225a 21206c
  ffbbfa ff79d8 e345b5 932281 65abff 5968dd 5739aa 392279
  fff59b f4bc62 d17c43 a55836 783c31 53232e 3a1a2e 2d1433
  ffefda f0be96 c37b7b 945174 622f66 452661 2a1b53 170f30`).trim().split(/\s+/);
if(colors.length!==64)throw Error('palette');
const pal=colors.map(c=>Buffer.from(c,'hex'));
function img(w,h){return Array.from({length:h},()=>Array(w).fill(0))}
function pt(m,x,y,c){if(m[y] && x>=0&&x<m[0].length)m[y][x]=c}
function rect(m,x,y,w,h,c){if(!Number.isInteger(c))throw Error("color");for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)pt(m,i,j,c)}
function oval(m,x,y,a,b,c){
 for(let i=-a;i<=a;i++)for(let j=-b;j<=b;j++)
 if((i/(a+.3))**2+(j/(b+.3))**2<=1)pt(m,x+i,y+j,c)
}
function line(m,x,y,u,v,c,r=0){
 let n=Math.max(Math.abs(x-u),Math.abs(y-v))||1;
 for(let i=0;i<=n;i++)oval(m,Math.round(x+(u-x)*i/n),Math.round(y+(v-y)*i/n),r,r,c)
}
function draw(m,x,y,pattern,key){
 pattern.trim().split(/\s+/).forEach((s,j)=>[...s].forEach((k,i)=>{
 if(k!=='.'){if(!key[k])throw Error(k);pt(m,x+i,y+j,key[k])}
 }))
}
function paste(m,n,x,y,c){n.forEach((row,j)=>row.forEach((k,i)=>{if(k)pt(m,x+i,y+j,c||k)}))}
function outline(m,c=1,r=1){
 let n=m.map(row=>row.slice());
 for(let y=-r;y<=r;y++)for(let x=-r;x<=r;x++)if(x*x+y*y<=r*r+1)paste(m,n,x,y,c);
 paste(m,n,0,0)
}
function flip(m){return m.map(row=>row.slice().reverse())}
const sprites={};
function add(name,m){sprites[name]=m}
const K={k:1,w:7,a:8,b:9,c:10,g:24,h:25,i:26,j:27,l:28,s:16,y:17,o:18,r:19,t:20,d:21,n:37,u:45,p:23};
let star=img(17,17);
draw(star,1,1,`.......y.......
......ysy......
......ysy......
.....yswsy.....
....ysswssy....
yyyysswwsssyyyy
oyysswwssssyyyo
.oyssssssssyyo.
..oyssysssyyo..
...oysysyoyo...
...oyyyyyyyo...
...oyyyoyyyo...
..oyyyo.oyyyo..
..oyoo...ooyo..
..oo.......oo..`,K);
outline(star);add('STAR',star);
for(let i=0;i<3;i++){
 let m=img(13,13);for(let a=0;a<6;a++){let b=Math.round(a*[.95,.62,.24][i]);
 rect(m,6-b,1+a,b*2+1,11-2*a,34);rect(m,6-b,1+a,b+1,11-2*a,33)}
 line(m,6,2,6,5,7);pt(m,5,5,7);outline(m);add('GEM'+i,m)
}
for(let i=0;i<2;i++){
 let m=img(13,12);
 draw(m,1,1,`.ppp...ppp.
pwwpp.ppppp
pwppppppppp
ppppppppppp
dpppppppppd
.ddppppppd.
..ddppppd..
...ddppd...
....ddd....
.....d.....`,i?{w:4,p:3,d:2}:{w:7,p:22,d:21});
 outline(m);add('HEART'+i,m)
}
for(let i=0;i<3;i++){
 let m=img(11,11);let r=[2,4,2][i];
 line(m,5,5-r,5,5+r,16);line(m,5-r,5,5+r,5,16);oval(m,5,5,1,1,7);add('SHINE'+i,m);
 m=img(11,11);oval(m,5,5,4,4,[17,22,33][i]);oval(m,5,5,3,3,[18,42,35][i]);oval(m,4,4,2,2,7);outline(m);
 if(!i){
  m=img(11,11);
  draw(m,1,1,`....y....
...ywy...
...ywy...
yyyswsyyy
.yswwwsy.
..yswsy..
..ysssy..
..yyyyy..
.yy...yy.`,K);
  outline(m)
 }
 add('SHOT'+i,m);
}
for(let i=0;i<2;i++){
 let m=img(32,40);oval(m,15,16,14,14,3);rect(m,1,16,29,23,3);
 oval(m,15,16,12,12,6);rect(m,3,16,25,21,5);
 oval(m,15,16,10,10,1);rect(m,5,16,21,22,1);
 for(let x of [2,25]){rect(m,x,17,4,18,4);rect(m,x,17,1,18,6);rect(m,x-1,15,6,2,17);rect(m,x-1,34,6,3,18)}
 if(!i){for(let x=8;x<26;x+=5)rect(m,x,14,1,23,3);
 oval(m,15,22,5,6,17);rect(m,11,22,9,5,18);oval(m,15,21,2,2,1);rect(m,14,22,3,4,1)}
 else{for(let j=0;j<5;j++){let c=[35,34,33,32,7][j];
 oval(m,15,17,9-j*2,9-j*2,c);rect(m,6+j*2,17,19-j*4,21,c)}}
 rect(m,1,37,29,2,i?33:6);oval(m,15,4,4,4,51);oval(m,15,4,3,3,17);oval(m,14,3,1,1,7);
 outline(m);add('GATE'+i,m)
}
let spring=img(24,13);
for(let j=0;j<3;j++)line(spring,5,6+j*3,18,4+j*3,6);
rect(spring,1,1,22,4,22);rect(spring,1,1,22,1,8);rect(spring,2,10,20,2,17);outline(spring);add('SPRING',spring);
let spikes=img(16,12);
for(let x of [4,11])for(let i=0;i<10;i++){let a=i>>2;rect(spikes,x-a,1+i,a*2+1,1,23);rect(spikes,x,1+i,a+1,1,22);pt(spikes,x-a,1+i,8)}
outline(spikes);add('SPIKES',spikes);
let flower=img(14,16);rect(flower,6,6,2,10,28);oval(flower,4,12,3,1,26);oval(flower,9,10,3,1,27);
for(let [x,y] of [[4,4],[9,4],[6,7],[6,2]])oval(flower,x,y,2,2,8);
oval(flower,6,5,2,2,18);outline(flower,29);add('FLOWER',flower)
let quartz=img(18,20);
for(let [x,h] of [[4,9],[9,17],[14,12]]){rect(quartz,x-2,20-h,5,h,35);rect(quartz,x-2,20-h,2,h,33);rect(quartz,x-1,19-h,3,3,32);pt(quartz,x,18-h,7)}
outline(quartz);add('QUARTZ',quartz)
let lamp=img(14,24);rect(lamp,6,6,2,17,3);rect(lamp,4,20,6,4,4);rect(lamp,2,5,10,8,18);rect(lamp,3,5,8,5,16);rect(lamp,6,6,2,5,7);
line(lamp,3,4,7,2,4,1);line(lamp,7,2,10,4,4,1);outline(lamp);add('LAMP',lamp)
let bell=img(21,21);
oval(bell,10,3,2,2,16);oval(bell,10,10,7,7,43);rect(bell,3,10,15,6,43);
oval(bell,10,9,6,5,42);oval(bell,8,8,4,4,41);oval(bell,7,7,2,2,40);
rect(bell,6,6,2,2,7);oval(bell,10,17,2,2,17);
rect(bell,2,14,17,3,43);rect(bell,2,14,17,2,40);
outline(bell);add('BELL',bell);
let seal=img(25,25);
for(let k of [1,21]){
 rect(seal,k,1,3,23,43);rect(seal,k,1,1,23,40);
 rect(seal,1,k,23,3,43);rect(seal,1,k,23,1,40)
}
for(let k of [8,15])rect(seal,k,4,1,17,41);
outline(seal);add('SEAL',seal);
// 글자마다 획을 직접 배치한 2단 타이틀 로고
const letters=[
'111111..1/.1..1...1/.1..1...1/.1..1...1/.1..1...1/.1..1...1/111111..1/........1/........1',
'..1.....1/..1.....1/..1.....1/..1.....1/.1.1....1/.1.1....1/1...1...1/........1/........1',
'111111..1/.....1..1/.....1..1/111111..1/.....1..1/.....1..1/.....1..1/........1/........1',
'.1111111./.1......./.1......./.1......./.1111111./........./........./111111111/.........',
'.1111...1/1....1..1/1....1..1/1....1..1/.1111...1/........1/1111111.1/........1/........1',
'.1111111./.1.....1./.1.....1./.1111111./........./....1..../....1..../111111111/.........',
'..11....1/111111..1/..11....1/.1..1.111/..11....1/........./.11111111/.1......1/.11111111'
];
function logo(m,indices,x,y,k,ramp){
 let layer=img(320,200);
 for(let i of indices){
  let yy=y+(i%2===1?-2:0);
  letters[i].split('/').forEach((row,j)=>[...row].forEach((p,a)=>{
   if(p==='1')rect(layer,x+a*k+Math.floor((8-j)/3),yy+j*k,k+1,k+1,7)
  })); x+=k*10+2;
 }
 let face=layer.map(r=>r.slice());outline(layer,1,2);
 for(let i=4;i>=0;i--)paste(m,layer,0,i,1);
 for(let i=3;i>=1;i--)paste(m,face,0,i,ramp[3]);
 face.forEach((row,j)=>row.forEach((c,i)=>{
  if(c)pt(m,i,j,!face[j-1][i]?7:(!face[j+1][i]?ramp[2]:ramp[j<y+k*4?0:1]))
 }))
}
fs.writeFileSync('dist/WORLD.VGA',require('./overworld')({img,rect,oval,line,pt,pal}))
const atlas=require('./atlas')
// Retain the shared palette of the original three stages.
const groups=atlas.extract(), shared=atlas.palette(groups.slice(0,3),pal)
for(let i=0;i<6;i++){
 const {table,rows:m}=atlas.background(i,i?shared:pal)
 const buf=Buffer.alloc(768)
 table.forEach((p,j)=>p.copy(buf,j*3))
 if(!i){
  logo(m,[0,1,2,3,4],6,32,3,[8,16,17,20])
  logo(m,[5,6],40,68,4,[32,33,34,36])
  paste(m,star,14,79);paste(m,star,134,78)
 }else{
  fs.writeFileSync('dist/SCENE'+i+'.PAN',Buffer.from(m.flat()))
 }
 const screen=i?[...img(320,18),...m.map(row=>row.slice(0,320))]:m
 fs.writeFileSync('dist/SCENE'+i+'.VGA',Buffer.concat([buf.map(c=>c>>2),Buffer.from(screen.flat())]))
}
// Eight adjacent 16x16 terrain cells per scenario. Only 8 pixels of the
// second tile row are visible below the floor at y=176.
for(let i=0;i<3;i++){
 const rgb=atlas.convert(['art/terrain.png','-crop','627x418+0+'+418*i,'+repage','-resize','64x24!','-unsharp','0x0.6+0.65+0','-depth','8','rgb:-'])
 const pixels=Array.from({length:24},(_,y)=>Array.from({length:64},(_,x)=>{
   const p=(y*64+x)*3
   return rgb.subarray(p,p+3)
 }))
 const texture=atlas.indexed(pixels,shared,.68)
 for(let j=0;j<8;j++){
   const x=(j%4)*16
   const m=Array.from({length:16},(_,y)=>texture[Math.min(23,y+(j>=4?16:0))].slice(x,x+16))
   if(j<4) m[0].fill([16,32,16][i])
   add('TILE'+(i*8+j),m)
 }
}
const night={},decor={}
require('./night')({img,pt,rect,oval,line,draw,paste,outline,add:(name,m)=>{
 if(name.startsWith('NIGHT'))night[name]=m
 else if(name.startsWith('TILE'))add(name,m)
 else decor[name]=m
}})
Object.assign(sprites,decor)
let wave=img(13,13)
oval(wave,6,6,5,5,18);oval(wave,6,6,4,4,16);oval(wave,6,6,3,3,0)
oval(wave,3,3,1,1,7);outline(wave);add('WAVE',wave)
const names=[]
function pack(filename,items){
 const bank=Buffer.alloc(64000)
 let pos=Object.keys(items).length*2
 Object.entries(items).forEach(([name,m],index)=>{
  names.push(name)
  bank.writeUInt16LE(pos,index*2);bank[pos++]=m[0].length;bank[pos++]=m.length
  for(let row of m){
   for(let x=0;x<row.length;){
    if(!row[x]){x++;continue}
    let start=x++
    while(x<row.length&&row[x])x++
    bank[pos++]=start;bank[pos++]=x-start
    for(let j=start;j<x;j++)bank[pos++]=row[j]
   }
   bank[pos++]=255
  }
  if(pos>bank.length)throw Error(name+' overflow '+pos)
 })
 console.log(filename,Object.keys(items).length,pos,'bytes')
 fs.writeFileSync('dist/'+filename+'.PAK',bank.subarray(0,pos))
}
const preview=img(560,420)
for(let [i,group] of groups.entries()){
 const items=i===0?sprites:{}
 for(let [name,rgb] of Object.entries(group)){
  const pixels=atlas.indexed(rgb,shared,i===0?.84:.42)
  items[name]=pixels
  if(i)items['REV'+name]=flip(pixels)
  if(i){
   const n=Object.keys(group).indexOf(name)
   if(i===3)paste(preview,pixels,n<6?n*90+14:(n-2)*90+4,n<6?342:198)
   else if(i===2 && n>=16)paste(preview,pixels,(n-16)*90+12,250)
   else paste(preview,pixels,(n%6)*90+4,6+Math.floor(n/6)*48+(i===1?0:96))
  }
 }
 if(i===3)Object.assign(items,night)
 pack(['ART','ACTOR','FOES','NIGHT'][i],items)
}
fs.writeFileSync('game/art.h','/* tools/pack.js */\nenum {\n    '+names.map(k=>'S_'+k).join(',\n    ')+'\n};\n')
const bytes=Buffer.concat(preview.flat().map(i=>shared[i||4]))
atlas.convert(['-size','560x420','-depth','8','rgb:-','-scale','200%','build/sprites.png'],bytes)
