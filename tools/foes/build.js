// node tools/foes/build.js
// 입력 포즈 시트와 재사용할 수 있는 glTF 2.0 스킨/애니메이션을 함께 내보낸다.
const fs=require('fs'),path=require('path');
const {render,add,sub,cross}=require('./rig');
const monsters=require('./enemies')(),king=require('./king')();
const folder=path.join(__dirname,'../../art/foes');
fs.mkdirSync(folder,{recursive:true});
render(path.join(folder,'enemies-rig.png'),monsters,2,4,352);
render(path.join(folder,'boss-rig.png'),[king],6,3,448);

function save(root){
 const bones=Array.from(root.tree());
 const nodes=bones.map(b=>{
  const n={name:b.name,translation:b.anchor,rotation:b.keys[0]};
  if(b.children.length)n.children=b.children.map(c=>bones.indexOf(c));
  return n;
 });
 nodes.push({name:root.name+' skin',mesh:0,skin:0});
 const data=[],bufferViews=[],accessors=[];
 let offset=0;
 const attribute=(values,type,componentType=5126,target)=>{
  const block=componentType===5126?new Float32Array(values)
   :componentType===5123?new Uint16Array(values):new Uint8Array(values);
  const length={SCALAR:1,VEC3:3,VEC4:4,MAT4:16}[type];
  const a={bufferView:data.length,componentType,type,count:values.length/length};
  if(type==='VEC3'||type==='SCALAR'){
   a.min=Array(length).fill(Infinity);
   a.max=Array(length).fill(-Infinity);
   block.forEach((v,i)=>{
    const j=i%length;
    a.min[j]=Math.min(a.min[j],v);
    a.max[j]=Math.max(a.max[j],v);
   });
  }
  bufferViews.push({buffer:0,byteOffset:offset,byteLength:block.byteLength,target});
  const bytes=Buffer.alloc((block.byteLength+3)&~3);
  Buffer.from(block.buffer).copy(bytes);
  offset+=bytes.length;
  data.push(bytes);
  return accessors.push(a)-1;
 };
 const pos=[],colors=[],weights=[],joints=[],idx=[],bind=[],world=[];
 bones.forEach((b,j)=>{
  const anchor=world[j]=b.parent?add(world[bones.indexOf(b.parent)],b.anchor):b.anchor;
  const [x,y,z]=anchor;
  bind.push(1,0,0,0, 0,1,0,0, 0,0,1,0, -x,-y,-z,1);
  const points=new Map();
  for(const {pts,color} of b.triangles){
   const normal=cross(sub(pts[1],pts[0]),sub(pts[2],pts[0]));
   if(Math.hypot(...normal)<.00001)continue;
   for(const p of pts){
    const id=[color,...p.map(t=>Math.round(t*100000))].join('/');
    if(!points.has(id)){
     points.set(id,pos.length/3);
     pos.push(...add(p,anchor));
     const rgb=[color>>16,color>>8&255,color&255];
     colors.push(...rgb.map(c=>Math.round(255*Math.pow(c/255,2.2))),255);
     joints.push(j,0,0,0);weights.push(255,0,0,0);
    }
    idx.push(points.get(id));
   }
  }
 });
 if(pos.length/3>65535||bones.length>255)throw Error('Model capacity');
 const attributes={
  POSITION:attribute(pos,'VEC3',5126,34962),
  JOINTS_0:attribute(joints,'VEC4',5121,34962),
  WEIGHTS_0:attribute(weights,'VEC4',5121,34962),
  COLOR_0:attribute(colors,'VEC4',5121,34962)
 };
 accessors[attributes.COLOR_0].normalized=true;
 accessors[attributes.WEIGHTS_0].normalized=true;
 const primitive={attributes,indices:attribute(idx,'SCALAR',5123,34963),material:0};
 const inverseBindMatrices=attribute(bind,'MAT4');
 const frames=Math.max(...bones.map(b=>b.keys.length));
 const times=Array.from({length:frames+1},(_,i)=>i*(frames===6?.17:.16));
 const input=attribute(times,'SCALAR');
 const channels=[],samplers=[];
 bones.forEach((b,node)=>{
  if(b.keys.length===1)return;
  channels.push({sampler:samplers.length,target:{node,path:'rotation'}});
  const keys=times.flatMap((_,i)=>b.keys[i%b.keys.length]);
  samplers.push({input,output:attribute(keys,'VEC4'),interpolation:'LINEAR'});
 });
 const gltf={
  asset:{version:'2.0',generator:'PC Kid'},scene:0,scenes:[{nodes:[0,bones.length]}],
  nodes,accessors,bufferViews,buffers:[{byteLength:offset}],
  meshes:[{primitives:[primitive]}],
  materials:[{doubleSided:true,pbrMetallicRoughness:{metallicFactor:0,roughnessFactor:.76}}],
  skins:[{inverseBindMatrices,skeleton:0,joints:bones.map((_,i)=>i)}],
  animations:[{name:root.name+' loop',channels,samplers}]
 };
 const json=Buffer.from(JSON.stringify(gltf));
 const body=Buffer.alloc((json.length+3)&~3,32);
 json.copy(body);
 const header=(...n)=>Buffer.from(new Uint32Array(n).buffer);
 const bytes=Buffer.concat([
  header(0x46546c67,2,28+body.length+offset,body.length,0x4e4f534a),
  body,header(offset,0x004e4942),...data
 ]);
 fs.writeFileSync(path.join(folder,root.name.toLowerCase()+'.glb'),bytes);
 console.log(root.name,idx.length/3,'faces',bones.length,'joints',frames,'poses');
}
[...monsters,king].forEach(save);
