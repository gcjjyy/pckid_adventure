// 작은 적 캐릭터 여섯 종의 두 프레임 순환 동작.
const {Bone}=require('./rig');
const ink=0x211c43,ivory=0xffe5a8,red=0xff2949,gold=0xffc83d,
 orange=0xe6652b,sky=0x22e8ff,white=0xfffef2,blue=0x3387d5,
 silver=0xcccafe,indigo=0x464185,pink=0xf86bcb,purple=0x7949de;
const sides=[-1,1],name=s=>s>0?'.R':'.L';
function eyes(root,x,y,z,r,angle=0){
 for(const s of sides){
  const b=root.bone('Eye'+name(s),[s*x,y,z]);
  b.ball(white,[0,0,0],[r,r*1.3,r*.7]);
  b.ball(ink,[-.2*r,0,r*.65],[r*.48,r*.83,r*.38]);
  b.ball(white,[-.31*r,r*.33,r],[r*.16,r*.22,r*.12]);
  if(angle)b.ball(ink,[0,r,r*.7],[r*1.35,r*.25,r*.3],[0,0,angle*s]);
 }
}
function steps(root,x,y,color,swing=28){
 for(const s of sides){
  const shin=root.bone('Leg'+name(s),[s*x,y,0],[[s*swing,0,6*s],[-s*swing,0,6*s]]);
  shin.rod(ink,[0,0,0],[0,-3,0],1.7);
  const foot=shin.bone('Boot'+name(s),[0,-3,0],[[-s*15],[s*15]]);
  foot.ball(color,[0,0,1.5],[3.6,2.5,5]);
 }
}
function berry(){
 const root=new Bone('BERRY',[0,0,0],[[3,-34,6],[12,-31,-8]]);
 root.ball(red,[0,1,0],[10,9,9]);
 root.rod(red,[0,-9,0],[0,3,0],3,9.7);
 for(const s of sides){
  const leaf=root.bone('Leaf'+name(s),[0,9,0],[[0,0,21*s],[0,0,5*s]]);
  leaf.ball(0xbdd932,[4*s,.4,0],[6,2.3,3.5]);
  for(const [x,y,z] of [[8,3,5.4],[7,-1,6.4],[5,-4,6.1]])
   root.ball(ivory,[x*s,y,z],[.65,1,.6]);
 }
 root.rod(0x518442,[0,7,0],[-1,14,0],1.1);
 root.ball(ink,[0,-3,7.8],[2,1.1,1.2]);
 eyes(root,3.35,1,8,3,11);
 steps(root,4,-6,orange);
 return root;
}
function bat(){
 const root=new Bone('BAT',[0,0,0],[[0,-23,5],[10,-25,-5]]);
 root.ball(purple,[0,1,0],[9,8,8]);
 root.ball(ink,[0,-2,7],[4,2.5,2]);
 eyes(root,3.25,2.3,7,3,14);
 for(const s of sides){
  root.rod(purple,[s*5,5,0],[s*8,13,0],3.8,.1);
  root.rod(pink,[s*5,6,2],[s*8,12,1],2,.1);
  root.rod(white,[s*2.25,-1,9],[s*2.5,-5,9],1,.15);
  const wing=root.bone('Wing'+name(s),[s*6,0,0],[[0,0,s*23],[0,0,-s*35]]);
  const fan=[[0,0,0],[6*s,6,0],[15*s,6,0],[14*s,-3,0],[10*s,-1,0],
    [9*s,-5,0],[6*s,-3,0],[4*s,-7,0]];
  for(let n=1;n<fan.length-1;n++)wing.tri(pink,fan[0],fan[n],fan[n+1]);
  wing.rod(purple,fan[0],fan[1],1.5);
  wing.rod(purple,fan[1],fan[2],1.5,.3);
  wing.rod(purple,fan[1],fan[5],1,.3);
 }
 return root;
}
function turret(){
 const root=new Bone('TURRET',[0,0,0],[[7,-43]]);
 root.rod(indigo,[0,-10,0],[0,-5,0],11,9);
 root.rod(silver,[0,-8,0],[0,-6,0],11);
 const dome=root.bone('Dome',[0,-4,0],[[0,-3],[-6,5]]);
 dome.ball(blue,[0,5,0],[9,9,9]);
 dome.ball(ink,[0,8,5],[8,3.8,4.6]);
 dome.ball(red,[0,8,9],[4.6,1.8,1.5]);
 const gun=dome.bone('Cannon',[0,3,7],[[8],[-13]]);
 gun.rod(indigo,[0,0,0],[0,0,8],3.25);
 gun.rod(silver,[0,0,5],[0,0,9],4);
 gun.rod(ink,[0,0,9],[0,0,9.1],2.7);
 const beacon=dome.bone('Beacon',[0,12,0],[[0,0,-15],[0,0,-50]]);
 beacon.rod(ink,[0,0,0],[0,5,0],.8);
 beacon.ball(gold,[0,5,0],[2.2,2.2,2.2]);
 return root;
}
function bee(){
 const root=new Bone('BEE',[0,0,0],[[0,-47,3],[0,-50,-9]]);
 root.ball(gold,[0,0,-4],[9,8.8,12]);
 for(let j=0;j<2;j++)root.rod(ink,[0,0,-5-j*6],[0,0,-2-j*6],9.2-j*1.4,9.2-j*.4);
 root.rod(ink,[0,0,-13],[0,0,-21],3.4,0);
 const head=root.bone('Head',[0,0,8],[[0,10,5],[5,11,0]]);
 head.ball(gold,[0,0,0],[9,9,8]);
 eyes(head,3.45,1,7,3.3,24);
 head.ball(ink,[0,-3,7],[2,1.1,1.2]);
 for(const s of sides){
  const wing=root.bone('Wing'+name(s),[s*2,5,-4],[[0,0,s*55],[0,0,-s*25]]);
  wing.ball(0x99f5ff,[s*8,0,0],[10,4,4]);
  wing.ball(white,[s*10,1,2],[5,1.7,2]);
  const tip=[s*6,13,1];
  head.rod(ink,[s*3,6,0],tip,.8);
  head.ball(ink,tip,[1.8,1.8,1.8]);
  for(let j=0;j<2;j++){
   const leg=root.bone('Leg'+j+name(s),[s*4,-6,-1-j*5],[[0],[35]]);
   leg.rod(ink,[0,0,0],[s*1.5,-3.5,1],1.3);
  }
 }
 return root;
}
function mushroom(){
 const root=new Bone('MUSHROOM',[0,0,0],[[1,-31,4],[3,-33,-8]]);
 root.ball(ivory,[0,-2,0],[8,9,7]);
 const cap=root.bone('Cap',[0,2,0],[[0,0,5],[10,0,-2]]);
 cap.ball(pink,[0,.6,0],[13,3.2,12]);
 cap.rod(purple,[0,1,0],[0,4,0],13,11);
 cap.ball(purple,[0,3,0],[11,9,10]);
 for(const [x,y,z,r] of [[-6,6,7,2.6],[2,8,7,3.1],[9,4,6,2.6],[0,11,0,2.5]])
  cap.ball(white,[x,y,z],[r,r,r]);
 eyes(root,3,-3,6,2.6,12);
 root.ball(ink,[0,-7,5],[1.5,1,1]);
 steps(root,4,-8,0xbd396e,40);
 return root;
}
function knight(){
 const root=new Bone('KNIGHT',[0,0,0],[[4,-42,4],[5,-42,-6]]);
 root.ball(indigo,[0,-5,0],[6,6,6]);
 root.rod(gold,[0,-8,0],[0,-6,0],6,6.25);
 const helm=root.bone('Helmet',[0,2,0],[[4],[-6]]);
 helm.ball(silver,[0,0,0],[9,9,8.5]);
 helm.ball(ink,[0,0,5],[8,3.7,5]);
 for(const s of sides)helm.ball(gold,[s*3,0,9],[1.1,2.1,1]);
 helm.rod(gold,[0,1,9],[0,7,6],.85);
 const plume=helm.bone('Plume',[0,8,0],[[0,0,-17],[19,0,5]]);
 plume.ball(red,[0,3,-4],[3,3,8],[25]);
 const hand=root.bone('Sword arm',[-8,-4,6],[[19,0,35],[-6,0,17]]);
 root.rod(indigo,[-4,-4,1],[-8,-4,6],2.2);
 hand.ball(indigo,[-.5,0,2],[3,3,4]);
 hand.rod(silver,[0,0,4],[0,13,9],2.1,.3);
 hand.rod(gold,[-3,1,4],[3,1,4],1);
 const shield=root.bone('Shield',[6,-4,4],[[0,20],[0,7]]);
 shield.ball(gold,[0,0,0],[5.6,6,2]);
 shield.ball(blue,[0,0,1.5],[4.5,5,1.3]);
 shield.ball(gold,[0,0,2.5],[2,2,1.2]);
 steps(root,4,-8,indigo,44);
 return root;
}
module.exports=()=>[berry(),bat(),turret(),bee(),mushroom(),knight()];
