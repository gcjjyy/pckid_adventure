// HANULSO.PCX의 머리, 눈, 나팔 모양 귀와 두 발을 분리한 관절 모델.
// 키 순서: 대기, 도약, 투척, 웅크리기, 달리기 1, 달리기 2.
const {Bone}=require('./rig');
const red=0xc24550, skin=0xd17f6b, umber=0x945848, dark=0x5c3841,
      ink=0x23213d, gold=0xffda43, white=0xf2f2f0;
function king(){
 const root=new Bone('KING',[0,0,0],[[0,-13],[0,-30],[0,-40],[0,-39],[0,-58],[0,-54]]);
 const chest=root.bone('Spine',[0,-3,0],[[0],[2,0,-8],[12],[34],[25],[20]]);
 chest.ball(red,[0,4,0],[7.8,10,5.2]);
 root.ball(red,[0,-4,0],[7.9,4.2,5]);
 chest.ball(dark,[0,12,0],[7.8,2,5]);
 const head=chest.bone('Head',[0,12,0],[[0],[0,14,-6],[-11,22,0],[-22,15],[-19,29],[-18,27]]);
 head.ball(umber,[0,10,0],[10,10,8]);
 head.ball(skin,[0,4,4],[10,5.8,5]);
 head.ball(ink,[0,3,8.8],[6.2,1.5,1]);
 head.ball(red,[0,1.9,9.3],[3,1,0.6]);
 head.ball(skin,[0,7.8,9.6],[3,2.7,3.7]);
 head.ball(umber,[0,19,0],[10,2.2,6.7]);
 for(let s of [-1,1]){
   let side=s===1?'R':'L',right=s===1;
   head.ball(white,[s*3.6,11,7],[4.1,5.25,2.9]);
   head.ball(ink,[s*3.7-1.1,12,9.6],[1.35,2.15,.76]);
   head.ball(dark,[s*4.1,16.3,7.5],[5.1,1.15,1.8],[0,0,-s*13]);
   // Two yellow tips on the narrow red headband
   head.rod(red,[s*7,17,0],[s*9.7,21,0],2,1.2);
   head.rod(gold,[s*9.7,20.3,0],[s*10.3,23.6,0],1.6,.5);
   const ear=head.bone('Ear.'+side,[s*8,8,0],[[0],[0,0,-s*10],[0],[0,0,s*11],[0,0,-s*22],[0,0,-s*14]]);
   ear.rod(skin,[0,0,0],[s*7,6,0],3.3,.4);
   ear.rod(red,[s*.4,.2,2],[s*6,5,1],1.8,.3);
   const arm=chest.bone('UpperArm.'+side,[s*7,9,0],[
    [0,0,s*36],[-82,0,s*60],right?[34,0,40]:[-80,0,-24],[34,0,s*32],
    right?[44,0,21]:[-24,0,-27],right?[-60,0,29]:[49,0,-28]]);
   arm.rod(red,[0,0,0],[0,-7,0],2.7,2);
   const wrist=arm.bone('Elbow.'+side,[0,-7,0],[
    [-7,0,-s*82],[-33],[right?-97:-6],[-73],[right?-75:-64],[right?-45:-77]]);
   wrist.rod(red,[0,0,0],[0,-6.7,0],2,1.6);
   wrist.ball(skin,[0,-7.5,0],[2.35,2.8,2.5]);
   const thigh=root.bone('Hip.'+side,[s*4.7,-5,0],[
    [0,0,s*5],[right?-74:13],[-16,0,s*21],[-56,0,s*26],[right?-66:39],[right?22:-57]]);
   thigh.rod(red,[0,0,0],[0,-8.7,0],2.7,1.9);
   const knee=thigh.bone('Knee.'+side,[0,-8.7,0],[
    [2],[right?65:59],[28],[91],[right?29:54],[right?73:63]]);
   knee.rod(red,[0,0,0],[0,-9,0],1.8,1.4);
   const shoe=knee.bone('Foot.'+side,[0,-9,0],[
    [0,s*54],[10,s*14],[0,s*33],[-34,s*45],[right?35:-22],[right?-52:5]]);
   shoe.ball(gold,[0,0,0],[2.4,2.6,2.7]);
   shoe.ball(gold,[0,-1.1,2.5],[2.75,1.8,5]);
 }
 return root;
}
module.exports=king;
