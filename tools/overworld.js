// Five miniature landscapes in the common VGA palette. Road and marker are
// overlaid at runtime so the travelled stretch can light up independently.
module.exports=function({img,rect,oval,line,pt,pal}){
 const m=img(320,200)
 const colors=[...pal,...('162667 173e91 1554a6 116cc0 098ac8 0daacc 30cfce 72ede1 '+
   '174362 165884 0e748a 29a78c 97f4ac 457830 65ac34 aadd49 '+
   '363068 5554a1 8376bc b899d8 cfbff0 521e4a 91305f d35668 '+
   '24346b 164a65 167372 239779 59c485 7be39d f6de83 d9a447').split(' ').map(c=>Buffer.from(c,'hex'))]
 let seed=7331
 function rand(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return (seed>>>8)%n}
 const r=(...a)=>rect(m,...a),o=(...a)=>oval(m,...a),l=(...a)=>line(m,...a),p=(...a)=>pt(m,...a)
 for(let y=0;y<200;y++)r(0,y,320,1,65+Math.min(3,Math.floor((y+4)/39)))
 for(let i=0;i<600;i++){
  const x=rand(320),y=rand(142)
  r(x,y,2+rand(9),1,m[y][x]+(rand(3)?1:2))
  if(i%9===0){r(x+2,y-1,3,1,71);p(x+3,y-2,33)}
 }
 function island(cx,cy,rx,ry,grass){
  const coast=[]
  for(let i=-rx;i<=rx;i++){
   const h=ry*Math.sqrt(1-(i/rx)**2)
   coast.push([cx+i,cy-Math.round(h+Math.sin(i*.25)*2),cy+Math.round(h+Math.sin(i*.39)*2)])
  }
  for(const [x,t,b] of coast){
   r(x-4,t+5,9,b-t+8,69);r(x-2,t+5,5,b-t+6,70)
  }
  for(const [x,t,b] of coast){
   r(x,t+4,1,b-t+5,72)
   r(x,t+6,1,b-t+2,[54,53,52,51,52,53,54,52][x&7])
   r(x,t+3,1,b-t+2,95)
   p(x,b+9,71)
  }
  for(const [x,t,b] of coast){
   r(x,t,1,b-t+2,grass[0]);r(x,t,1,b-t,grass[1])
   r(x,t,1,1,grass[3])
   for(let y=t+2;y<b-2;y++)if(rand(14)===0)r(x,y,rand(3)+1,1,grass[2+rand(2)])
  }
 }
 const lawn=[28,26,27,25],forest=[88,90,89,91],rock=[80,82,81,83]
 island(43,93,39,23,lawn)
 island(94,63,36,26,rock)
 island(158,97,38,22,lawn)
 island(219,79,39,25,forest)
 island(282,60,32,19,[85,86,87,58])
 function pine(x,y,s,night=false){
  const c=night?[88,89,91,92]:[30,28,27,26]
  o(x,y,s,2,c[0]);r(x-1,y-6,3,6,54)
  for(let i=0;i<3;i++){
   const k=s-i,b=y-3-i*(s-1)
   for(let j=0;j<=k+2;j++){
    const w=Math.round(k*j/(k+2))
    r(x-w,b-k-2+j,w*2+1,1,c[0])
    if(w>0 && j<k+2){r(x-w+1,b-k-2+j,w*2-1,1,c[1]);r(x-w+1,b-k-2+j,w,1,c[2])}
    if(j<k)p(x-w+1,b-k-2+j,c[3])
   }
  }
 }
 function roof(x,b,w,h,night){
  for(let i=0;i<h;i++){
   const a=Math.floor((i+1)*w/h)
   r(x-a,b-h+i,2*a+1,1,1)
   if(a){r(x-a+1,b-h+i,2*a-1,1,night?85:21);r(x-a+1,b-h+i,a,1,night?86:20)}
   if(a>1)p(x-a+1,b-h+i,night?23:18)
  }
  r(x-w,b,2*w+1,2,1)
 }
 function tower(x,y,w,h,night){
  o(x,y,w+3,2,night?85:28)
  r(x-w,y-h,2*w+1,h,1)
  r(x-w+1,y-h,2*w-1,h-1,night?80:51)
  r(x-w+1,y-h,w+1,h-1,night?82:9)
  r(x-w+1,y-h,2,h-1,night?83:8)
  for(let j=y-h+2;j<y-4;j+=7){
   r(x-1,j,3,5,1);r(x,j+1,1,3,17)
   p(x+2,j+2,night?81:52)
  }
  roof(x,y-h,w+2,w+6,night)
 }
 // Windmill with four sails and a cottage.
 for(const [x,y] of [[14,96],[21,86],[58,88],[68,91],[61,95],[19,104]])pine(x,y,4)
 tower(37,89,6,17,false)
 for(const [dx,dy] of [[1,2],[-2,1],[-1,-2],[2,-1]]){
  for(const [c,w] of [[1,2],[8,1]]){
   l(37,74,37+dx*6,74+dy*6,c)
   l(37+dx*2,74+dy*2,37+dx*6,74+dy*6,c,w)
  }
 }
 o(37,74,3,3,52);o(37,74,1,1,17)
 // Faceted mountains and a crystal-lined cave.
 for(const [x,b,h] of [[79,60,19],[111,61,24],[94,60,33]]){
  for(let i=0;i<h;i++){
   const a=Math.floor(i*.63)
   r(x-a,b-h+i,a*2+1,1,80)
   r(x-a+1,b-h+i,a,1,82)
   if(i<10+Math.sin(i)*2)r(x-a,b-h+i,a+1,1,32)
   if(i<7)r(x,b-h+i,a+1,1,6)
   if(i%4<2)r(x-a+1,b-h+i,2,1,84)
  }
 }
 o(96,59,12,10,81);o(96,59,9,9,80);o(96,59,7,7,1);r(89,59,15,4,1)
 for(const [x,y,h] of [[78,65,10],[84,66,6],[108,63,11],[114,66,8]]){
  for(let i=0;i<h;i++){
   const a=Math.min(i,2)
   r(x-a,y-h+i,2*a+1,1,35);r(x-a,y-h+i,a+1,1,33);p(x-a,y-h+i,7)
  }
 }
 // Clock face and two smaller roofs.
 for(const x of [133,141,180])pine(x,92,4)
 tower(145,99,4,11,false);tower(170,99,4,14,false)
 tower(157,99,7,32,false)
 o(157,76,8,8,1);o(157,76,7,7,18);o(157,76,6,6,8)
 l(157,76,157,71,1);l(157,76,161,78,1)
 r(157,47,1,8,1);r(158,47,7,4,22);r(165,48,2,2,21)
 // Dark pines threaded with fireflies.
 for(let row=0;row<3;row++)for(let col=0;col<5;col++){
  const x=193+col*11+rand(5),y=66+row*8+rand(5)
  pine(x,y,4+rand(4),true)
 }
 for(let i=0;i<22;i++){const x=191+rand(52),y=54+rand(25);p(x,y,24);p(x+1,y,25)}
 // Red moon, keep, lit gate and spires.
 o(296,39,15,15,21);o(296,39,13,13,22);o(294,37,11,11,10)
 tower(282,60,6,23,true)
 for(const x of [269,295])tower(x,61,4,15,true)
 r(273,52,19,10,1);r(273,53,19,7,81)
 for(let x=273;x<294;x+=4)r(x,50,2,4,80)
 o(282,59,5,5,1);o(282,59,3,4,19);r(280,57,5,5,17)
 const dac=Buffer.alloc(768)
 colors.forEach((c,i)=>c.copy(dac,3*i))
 return Buffer.concat([dac.map(c=>c>>2),Buffer.from(m.flat())])
}
