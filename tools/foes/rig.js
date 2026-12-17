// 3D 캐릭터, 회전축이 있는 관절, 마디별 강체 스키닝.
// 오른손 좌표계로 Y가 위, +Z 쪽에 정사영 카메라가 있다.
const {execFileSync}=require('child_process');
const rad=Math.PI/180;
const add=([x,y,z],[u,v,w])=>[x+u,y+v,z+w];
const sub=([x,y,z],[u,v,w])=>[x-u,y-v,z-w];
const mul=([x,y,z],s)=>[x*s,y*s,z*s];
const dot=([x,y,z],[u,v,w])=>x*u+y*v+z*w;
const cross=([x,y,z],[u,v,w])=>[y*w-z*v,z*u-x*w,x*v-y*u];
const unit=v=>mul(v,1/(Math.hypot(...v)||1));

function rotation([x=0,y=0,z=0]){
 const c=a=>Math.cos(a*rad/2),s=a=>Math.sin(a*rad/2);
 return [
  s(x)*c(y)*c(z)-c(x)*s(y)*s(z),
  c(x)*s(y)*c(z)+s(x)*c(y)*s(z),
  c(x)*c(y)*s(z)-s(x)*s(y)*c(z),
  c(x)*c(y)*c(z)+s(x)*s(y)*s(z)
 ];
}
function turn(q,p) {
 const t=mul(cross(q,p),2);
 return add(add(p,mul(t,q[3])),cross(q,t));
}
class Bone {
 constructor(name,anchor,keys,parent){
  this.name=name;
  this.anchor=anchor;
  this.keys=keys.map(rotation);
  this.parent=parent;
  this.triangles=[];
  this.children=[];
 }
 bone(name,anchor,keys=[[]]){
  const b=new Bone(name,anchor,keys,this);
  this.children.push(b);
  return b;
 }
 *tree(){
  yield this;
  for(const b of this.children)yield* b.tree();
 }
 place(p,k){
  const q=this.keys[k%this.keys.length];
  const r=add(this.anchor,turn(q,p));
  return this.parent?this.parent.place(r,k):r;
 }
 tri(color,a,b,c){this.triangles.push({color,pts:[a,b,c]})}
 quad(color,a,b,c,d){this.tri(color,a,b,c);this.tri(color,a,c,d)}
 // 구와 타원구는 12각형 위선 8단으로 구성한다.
 ball(color,center,size,angles=[]){
  const q=rotation(angles);
  const point=(i,j)=>{
   const a=i*Math.PI/6,t=(j-4)*Math.PI/8;
   return add(center,turn(q,[size[0]*Math.cos(a)*Math.cos(t),
    size[1]*Math.sin(t),size[2]*Math.sin(a)*Math.cos(t)]));
  };
  for(let j=0;j<8;j++)for(let i=0;i<12;i++)
   this.quad(color,point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j));
 }
 rod(color,a,b,r1,r2=r1){
  const n=unit(sub(b,a)),u=unit(cross(n,Math.abs(n[0])>.8?[0,1,0]:[1,0,0])),v=cross(n,u);
  const ring=(center,r,i)=>{
   const t=i*Math.PI/6;
   return add(center,add(mul(u,r*Math.cos(t)),mul(v,r*Math.sin(t))));
  };
  for(let i=0;i<12;i++){
   const p=ring(a,r1,i),q=ring(a,r1,i+1),s=ring(b,r2,i),t=ring(b,r2,i+1);
   this.quad(color,p,q,t,s);this.tri(color,a,q,p);this.tri(color,b,s,t)
  }
 }
}
function render(file,rigs,nframes,cols,cell){
 const width=cols*cell,height=Math.ceil(rigs.length*nframes/cols)*cell;
 const pixels=Buffer.alloc(width*height*3);
 const bg=0xa2b7c8;
 const Z=new Float32Array(width*height).fill(-1e6);
 const lamp=unit([-.5,1,1]);
 for(let i=0;i<Z.length;i++)pixels.writeUIntBE(bg,i*3,3);
 function raster(color,a,b,c){
  const norm=unit(cross(sub(c,a),sub(b,a)));
  const light=.51+.54*Math.max(0,dot(lamp,norm[2]>=0?norm:mul(norm,-1)));
  const rgb=[color>>16,color>>8&255,color&255].map(x=>Math.min(255,Math.round(x*light)));
  const x0=Math.floor(Math.min(a[0],b[0],c[0])),x1=Math.ceil(Math.max(a[0],b[0],c[0]));
  const y0=Math.floor(Math.min(a[1],b[1],c[1])),y1=Math.ceil(Math.max(a[1],b[1],c[1]));
  const w=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
  if(Math.abs(w)<.000001)return;
  for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){
   const u=((x-a[0])*(c[1]-a[1])-(y-a[1])*(c[0]-a[0]))/w;
   const v=((y-a[1])*(b[0]-a[0])-(x-a[0])*(b[1]-a[1]))/w;
   if(u<0||v<0||u+v>1)continue;
   const z=a[2]*(1-u-v)+b[2]*u+c[2]*v,p=y*width+x;
   if(z<=Z[p])continue;
   Z[p]=z;
   pixels[p*3]=rgb[0];pixels[p*3+1]=rgb[1];pixels[p*3+2]=rgb[2];
  }
 }
 rigs.forEach((root,i)=>{
  const poses=[];
  let x0=1e6,x1=-1e6,y0=1e6,y1=-1e6;
  for(let k=0;k<nframes;k++){
   const faces=[];
   for(const b of root.tree())for(const t of b.triangles){
    const pts=t.pts.map(p=>b.place(p,k));
    for(const [x,y] of pts){
     x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y);
    }
    faces.push({pts,color:t.color});
   }
   poses.push(faces);
  }
  const zoom=cell*.81/Math.max(x1-x0,y1-y0);
  poses.forEach((faces,k)=>{
   const cellIndex=i*nframes+k;
   const xoffset=(cellIndex%cols+.5)*cell-zoom*(x1+x0)/2;
   const yoffset=(Math.floor(cellIndex/cols)+.5)*cell+zoom*(y1+y0)/2;
   for(const {pts,color} of faces)
    raster(color,...pts.map(([x,y,z])=>[xoffset+x*zoom,yoffset-y*zoom,z*zoom]));
  });
 });
 for(let i=width*2;i<Z.length-width*2;i++)for(const d of [-2,2,-2*width,2*width]){
  if(Z[i+d]>Z[i]+cell*.07){pixels.writeUIntBE(0x161331,i*3,3);break}
 }
 execFileSync('convert',['-size',width+'x'+height,'-depth','8','rgb:-','-strip',file],{input:pixels});
}
module.exports={Bone,render,add,sub,cross,unit};
