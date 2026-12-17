// 숲과 악마성은 공용 VGA 팔레트의 앞 64색으로 그린다.
module.exports=function({img,pt,rect,oval,line,draw,outline,add}){
 const moss=img(16,20),torch=img(16,24)
 const fungus=`
 ...aab...
 ..aabbc..
 .aabbabc.
 .abbabbc.
 bbbbbbccc
 cccddddee
 ...ed....
 ...db....
 ...db....
 ...db....
 ...dbb...`
 const glow={a:32,b:33,c:35,d:37,e:38}
 draw(moss,5,2,fungus,glow)
 draw(moss,1,9,`
 ..aa...
 .aabc..
 abbbbc.
 cccddd.
 ...db..
 ...db..
 ..db...`,glow)
 draw(moss,1,12,`
 ...........a.
 ..a...a...ab.
 ..ab..ab.ab.a
 a..ab.bb.b.ab
 ba.babbba.ab.
 .babbcbbabab.
 bbbcccccccbbb
 ccccccccccccc`,{a:26,b:28,c:30})
 outline(moss)
 pt(moss,2,5,24)
 add('MOSS',moss)
 draw(torch,2,1,`
 ......r.....
 .....rr.....
 .....or.....
 ..r.oor..r..
 ..r.oyor.r..
 ..orroyoor..
 .rooyyyoor..
 .royywyyoor.
 .roywwwyyor.
 .roowwwyor..
 ..roywyor...
 ..rrooor....
 .hhhhhhhhhh.
 .bbbaaaaabb.
 ..bbbabbbb..
 ...hbdbbh...
 ....bdbb....
 ....bdbb....
 ....bdba....
 ....bdba....
 ...hhhaah...
 ..hbbbaabb..`,{w:8,y:17,o:19,r:21,h:49,a:51,b:60,d:3})
 outline(torch)
 add('TORCH',torch)

 const forest=img(64,32),castle=img(64,32)
 // 겹친 뿌리와 이끼 사이로 풀잎이 늘어진다.
 rect(forest,0,0,64,32,1)
 for(let y=2;y<32;y+=9)for(let i=-1;i<4;i++){
  const x=i*16+(y%2)*8
  const k=2+(i+y)%4
  for(const [dy,c] of [[0,2],[1,62],[3,61],[5,60]]){
   line(forest,x,y+dy,x+k,y+dy+k,c,1)
   line(forest,x+k,y+dy+k,x+10,y+dy+3,c,1)
   line(forest,x+10,y+dy+3,x+15,y+dy,c,1)
  }
  line(forest,x+3,y+5,x+k+3,y+5+k,61)
  line(forest,x+8,y+7,x+11,y+6,62)
  line(forest,x+9,y+9,x+14,y+6,3)
  pt(forest,x+k,y+6+k,59)
  pt(forest,x+12,y+7,4)
 }
 rect(forest,0,0,64,5,31)
 for(let i=0;i<16;i++){
  const x=i*4,h=[2,4,3,6,4,7,3,2,5,3,4,7,3,5,2,4][i]
  rect(forest,x,2,4,h,31)
  rect(forest,x,1,4,h,29)
  rect(forest,x,1,2,h-1,28)
  line(forest,x,3,x+2,1,27)
  line(forest,x+1,1,x+3,1,i%3===0?25:26)
  pt(forest,x+2,3,28)
  pt(forest,x+1,h,27)
  if(h>=6){
   line(forest,x+1,5,x+1,12,30)
   for(let j=0;j<3;j++)line(forest,x+(j%2?2:0),6+j*2,x+1,7+j*2,j?28:27)
  }
 }
 rect(forest,0,0,64,1,24)

 // 붉은 보석을 감싼 금속 테와 반 장씩 엇갈리는 돌벽
 rect(castle,0,0,64,32,1)
 for(let y=4;y<32;y+=6)for(let i=-1;i<4;i++){
  const x=i*16+(y%4?8:0)
  rect(castle,x,y,15,5,62)
  rect(castle,x+1,y,13,4,3)
  rect(castle,x+1,y+1,13,3,2)
  rect(castle,x+1,y,4,1,4)
  rect(castle,x+10,y,4,1,60)
  pt(castle,x+11,y+1,61)
  pt(castle,x+2,y+1,3)
  pt(castle,x+14,y+3,61)
 }
 for(let x=0;x<64;x+=16)draw(castle,x,0,`
 aaaaaaaaaaaaaaaa
 yyzzzzyyyyyyyyzz
 bbcccbbyyyyyybbc
 .......bbyybb...
 ......b..bb..b..
 .....b..rrro..b.
 ....b..rooowr..b
 ....b..rooyor..b
 .....b..roor..b.
 ......b..rr..b..
 .......b....b...
 ........bbbb....
 .........cc.....`,{a:16,y:49,z:50,b:51,c:53,...(x%32?{o:60,r:53,w:58}:{o:19,r:21,w:8})})
 for(const [stage,strip] of [forest,castle].entries())for(let i=0;i<8;i++){
  const x=(i%4)*16,y=i<4?0:16
  add('TILE'+(24+stage*8+i),strip.slice(y,y+16).map(row=>row.slice(x,x+16)))
 }

 // 숲길의 속이 빈 고목과 달의 비석
 const tree=img(64,72),stone=img(64,72)
 function branch(...points){
  for(const [depth,color] of [[0,1],[1,2],[2,3],[3,2],[5,1]]){
   for(let i=1;i<points.length;i++){
    const [x,y,w]=points[i-1],[u,v,r]=points[i]
    const n=Math.max(Math.abs(x-u),Math.abs(y-v))
    for(let j=0;j<=n;j++){
     const a=x+Math.round((u-x)*j/n),b=y+Math.round((v-y)*j/n)
     const t=w+Math.round((r-w)*j/n)-depth
     if(t>=0)oval(tree,a+(depth>>1),b,t,t,color)
    }
   }
  }
 }
 branch([27,56,13],[20,44,11],[31,28,8],[26,18,5],[30,9,3],[40,3,0])
 branch([27,17,4],[17,13,2],[12,5,0])
 branch([28,34,7],[47,22,4],[53,9,0])
 branch([43,24,3],[57,21,2],[62,15,0])
 branch([19,40,5],[8,30,3],[4,16,0])
 branch([8,31,2],[12,24,1],[11,20,0])
 branch([33,54,7],[44,57,4],[50,66,2],[61,69,0])
 branch([22,56,7],[12,65,5],[1,69,1])
 oval(tree,27,53,8,11,3)
 oval(tree,28,54,7,11,1)
 line(tree,24,49,26,50,49)
 line(tree,31,49,29,50,49)
 for(const [x,y,h] of [[16,12,6],[42,25,12],[54,20,8],[6,29,9]]){
  for(let i=0;i<9;i++){
   const length=i%4===2?h:2+i%3
   rect(tree,x+i,y-i%3,1,length,31)
   line(tree,x+i,y-i%3,x+i,y,29)
   pt(tree,x+i,y-i%3,i%3?28:36)
   if(length===h)pt(tree,x+i,y+length-3,29)
  }
 }
 for(const [x,y,w] of [[7,42,6],[40,35,8],[22,15,11]]){
  for(let j=0;j<5;j++){
   const c=[1,37,3,2,38][j]
   rect(stone,x+j,y,2*w-2*j,72-y,c)
   oval(stone,x+w,y,w-j,w-j,c)
  }
  line(stone,x+w,y+5,x+w,y+15,37)
  line(stone,x+4,y+9,x+w*2-4,y+9,37)
  line(stone,x+1,y+2,x+4,y+6,1)
  line(stone,x+4,y+6,x+2,y+8,1)
  for(let j=0;j<4;j++){
   line(stone,x+w-5,y+18+2*j,x+w-3+j,y+18+2*j,2)
   line(stone,x+w+j,y+18+2*j,x+w+4,y+18+2*j,37)
  }
 }
 oval(stone,33,17,5,5,35)
 oval(stone,35,15,5,5,38)
 for(const m of [tree,stone]){
  for(const [x,y] of [[11,67],[53,63],[44,70],[26,68]]){
   oval(m,x,y,10,6,1)
   oval(m,x,y,9,5,31)
   oval(m,x,y-3,7,2,30)
   line(m,x-5,y-4,x-2,y-5,29)
   if(m===tree || x===53)draw(m,x-4,y-14,fungus,{a:34,b:35,c:36,d:37,e:38})
   for(let j=0;j<4;j++)line(m,x+j+2,y-3,x+2*j,y-8+j,29+j%3)
  }
 }
 add('NIGHT0',tree)
 add('NIGHT1',stone)

 // 첨탑과 어두운 성벽 사이의 철문
 const spire=img(64,72),gate=img(64,72)
 function turret(m,x,y,w){
  for(let i=0;i<3*w;i++){
   const a=Math.floor(i*i/(9*w))+1
   rect(m,x-a,y+i,2*a+1,1,63)
   rect(m,x-a,y+i,a,1,62)
   pt(m,x-a,y+i,60)
   if(i%5===3)rect(m,x-a,y+i,a,1,3)
  }
  const roof=y+3*w
  rect(m,x-w,roof,2*w+1,72-roof,1)
  rect(m,x-w+1,roof,2*w-2,72-roof,62)
  rect(m,x-w+2,roof,w-3,72-roof,3)
  for(let j=roof;j<72;j+=5){
   rect(m,x-w+1,j,2*w-2,1,2)
   rect(m,x-w+1,j,2,1,60)
   rect(m,x-w+2+j%4,j+1,1,4,2)
   rect(m,x+w-3,j+1,1,4,1)
  }
  rect(m,x-w-2,roof-1,w*2+5,3,1)
  rect(m,x-w-2,roof-1,w*2+5,1,60)
  for(let i=-1;i<=1;i++){
   const a=x+i*Math.floor(w/2),b=roof+6+2*Math.abs(i)
   rect(m,a-1,b,3,10,1)
   rect(m,a,b-1,1,9,11)
   rect(m,a,b+2,1,4,49)
   pt(m,a,b+4,12)
   pt(m,a,b+9,60)
  }
 }
 turret(spire,11,24,7)
 turret(spire,49,13,8)
 turret(spire,29,0,11)
 for(let i=0;i<=8;i++){
  const x=8+6*i,y=32-Math.abs(i-4)*4
  rect(gate,x-1,y,3,72-y,1)
  rect(gate,x-1,y,1,72-y,3)
  for(let j=0;j<5;j++)rect(gate,x-(j>>1),y-5+j,2*(j>>1)+1,1,63)
  pt(gate,x,y-5,59)
  for(let k=0;k<3;k++)if(i<8)line(gate,x,y+2+k*8,x+6,y+2+k*8+(i<4?4:-4),1,1)
 }
 for(let y=51;y<68;y+=7)rect(gate,8,y,49,2,1)
 for(const x of [6,58]){
  rect(gate,x-5,18,11,54,1)
  rect(gate,x-4,18,8,54,62)
  rect(gate,x-4,18,2,54,3)
  for(let y=18;y<72;y+=9){
   rect(gate,x-5,y,11,1,60)
   rect(gate,x-5,y+1,11,1,1)
   rect(gate,x-4,y+2,3,1,4)
   pt(gate,x+3,y+7,1)
  }
  oval(gate,x,13,4,6,1)
  oval(gate,x,13,3,5,11)
  rect(gate,x-1,10,3,6,49)
  rect(gate,x,7,1,10,53)
  rect(gate,x-5,8,11,2,1)
  rect(gate,x-5,17,11,2,1)
  line(gate,x,4,x,7,1,1)
 }
 add('NIGHT2',spire)
 add('NIGHT3',gate)
}
