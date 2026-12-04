// Convert the approved, numbered artwork into Win32 DIB cursor resources.
const fs=require('node:fs'),sharp=require('sharp'),{PNG}=require('pngjs');
const roles=require('../art/roles.json'),bounds=require('../art/bounds2.json'),eyes=require('../art/eyes.json');
const sheet=PNG.sync.read(fs.readFileSync('art/approved.png'));
const sizes=[32,40,48,56,64,72,80,96,128],frames=16;
const cat=Buffer.concat,put=(p,x)=>fs.writeFileSync(p,x);
for (const p of ['build','build/cursors','build/png','docs'])fs.mkdirSync(p,{recursive:true});
function source([key,id,cn,en,hx,hy]){
 const [l,t,r,b,,,holes=[]]=bounds[id-1],w=r-l,h=b-t;
 const img=new PNG({width:w,height:h}); PNG.bitblt(sheet,img,l,t,w,h,0,0);
 const d=img.data,seen=new Uint8Array(w*h),stack=[];
 // Only remove connected white background. Preserve the white eyes, mouth and shirt.
 function visit(i){
  if(i<0||i>=w*h||seen[i])return;seen[i]=1;
  const x=l+i%w,y=t+Math.floor(i/w),k=i*4;
  if(eyes[id-1].some(([a,b,r])=>(x-a)**2+(y-b)**2<=(r+.45)**2))return;
  const m=Math.min(d[k],d[k+1],d[k+2]),M=Math.max(d[k],d[k+1],d[k+2]);
  if(m<240||M-m>15)return;
  d.fill(0,k,k+4);stack.push(i);
 }
 for(let x=0;x<w;x++){visit(x);visit((h-1)*w+x)}
 for(let y=0;y<h;y++){visit(y*w);visit(y*w+w-1)}
 for(const [x,y] of holes)visit((y-t)*w+x-l);
 while(stack.length){const i=stack.pop();if(i%w)visit(i-1);if(i%w<w-1)visit(i+1);visit(i-w);visit(i+w)}
 // Keep only the main connected silhouette, discarding isolated specks at the label edge.
 const keep=new Uint8Array(w*h);let largest=[];
 for(let i=0;i<w*h;i++)if(d[4*i+3]&&!keep[i]){
  const group=[i];keep[i]=1;
  for(let p=0;p<group.length;p++){
   const j=group[p],x=j%w;
   for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
    const n=j+dy*w+dx;if(x+dx<0||x+dx>=w||!d[4*n+3]||keep[n])continue;
    keep[n]=1;group.push(n);
   }
  }
  if(group.length>largest.length)largest=group;
 }
 let x0=w,y0=h,x1=0,y1=0;
 for(const i of largest){keep[i]=2;const x=i%w,y=Math.floor(i/w);x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y)}
 for(let i=0;i<w*h;i++)if(keep[i]!==2)d.fill(0,i*4,i*4+4);
 const s=Math.max(x1-x0,y1-y0)+11,dx=Math.floor((s-x1-x0-1)/2),dy=Math.floor((s-y1-y0-1)/2);
 const master=new PNG({width:s,height:s});PNG.bitblt(img,master,x0,y0,x1-x0+1,y1-y0+1,x0+dx,y0+dy);
 return {key,s,master,hx:hx-l+dx,hy:hy-t+dy,ox:l-dx,oy:t-dy};
}
function illuminate(a,phase){
 const {s,master,ox,oy,key}=a,d=Buffer.from(master.data);
 if(phase===null)return d;
 const [cx,cy,inner,outer]=key==='Wait'?[397,683,51,96]:[1062,96,21,46];
 // A moving highlight follows only the exposed blue ring. The pointer and hotspot never move.
 for(let i=0;i<s*s;i++){
  let k=i*4,x=i%s+ox-cx,y=Math.floor(i/s)+oy-cy,r=Math.hypot(x,y);
  if(!d[k+3]||r<inner||r>outer||d[k+2]-d[k]<65||d[k+2]<120)continue;
  if(key==='Wait'&&x>0&&y<24&&d[k]>58)continue;
  const ang=Math.atan2(y,x)-phase*2*Math.PI+Math.PI/2;
  const glow=Math.pow(.5+.5*Math.cos(ang),12),v=(r-inner)/(outer-inner);
  const edge=.73+.27*Math.sin(Math.PI*v),light=.55+.45*Math.cos(ang+.8);
  const color=[5+180*glow,93+80*light+78*glow,220+35*light];
  for(let c=0;c<3;c++)d[k+c]=Math.round(Math.min(255,color[c]*edge*.92+d[k+c]*.08));
 }
 return d;
}
async function raster(a,n,phase){
 const raw={width:a.s,height:a.s,channels:4};
 const buf=await sharp(illuminate(a,phase),{raw}).resize(n,n,{kernel:'lanczos3'}).raw().toBuffer();
 const x=Math.round((a.hx+.5)*n/a.s-.5),y=Math.round((a.hy+.5)*n/a.s-.5);
 // Add a light contour so that the fish remains legible on dark backgrounds.
 const orig=Buffer.from(buf);
 for(let j=0;j<n;j++)for(let i=0;i<n;i++){
  const k=4*(j*n+i),A=orig[k+3]/255;
  let m=0;
  for(const [u,v] of [[-1,0],[1,0],[0,1],[0,-1]])if(i+u>=0&&i+u<n&&j+v>=0&&j+v<n)m=Math.max(m,orig[k+4*(u+v*n)+3]/255);
  const halo=Math.max(0,m-A)*.72*(1-A),alpha=A+halo;
  if(alpha<.05){buf.fill(0,k,k+4);continue}
  for(let c=0;c<3;c++)buf[k+c]=Math.round((orig[k+c]*A+255*halo)/alpha);
  buf[k+3]=Math.round(alpha*255);
 }
 // The precise target remains visible through the crosshair, even at 32 px.
 if(a.key==='Crosshair'){
  let r=Math.floor(n/90);for(let v=y-r;v<=y+r;v++)for(let u=x-r;u<=x+r;u++)buf.fill(0,4*(v*n+u),4*(v*n+u+1));
 }
 return {n,x,y,buf};
}
function dib({n,buf}){
 const stride=4*Math.ceil(n/32),len=4*n*n+stride*n,out=Buffer.alloc(40+len);
 [40,n,n*2].forEach((v,i)=>out.writeUInt32LE(v,i*4));out.writeUInt16LE(1,12);out.writeUInt16LE(32,14);out.writeUInt32LE(4*n*n,20);
 for(let j=0;j<n;j++)for(let i=0;i<n;i++){
  const k=4*(j*n+i),v=n-1-j,o=40+4*(v*n+i);
  out[o]=buf[k+2];out[o+1]=buf[k+1];out[o+2]=buf[k];out[o+3]=buf[k+3];
  if(!buf[k+3])out[40+4*n*n+v*stride+(i>>3)]|=128>>(i%8);
 }
 return out;
}
function directory(images,icon=false){
 const header=Buffer.alloc(6+16*images.length);header.writeUInt16LE(icon?1:2,2);header.writeUInt16LE(images.length,4);
 let at=header.length;
 const chunks=images.map((im,i)=>{
  const off=6+16*i,data=dib(im);header[off]=header[off+1]=im.n%256;
  header.writeUInt16LE(icon?1:im.x,off+4);header.writeUInt16LE(icon?32:im.y,off+6);
  header.writeUInt32LE(data.length,off+8);header.writeUInt32LE(at,off+12);at+=data.length;return data;
 });
 return cat([header,...chunks]);
}
function words(...values){let b=Buffer.alloc(4*values.length);values.forEach((v,i)=>b.writeUInt32LE(v,i*4));return b}
function chunk(tag,data){return cat([Buffer.from(tag),words(data.length),data,Buffer.alloc(data.length%2)])}
function ani(list){
 const n=list.length;
 return chunk('RIFF',cat([Buffer.from('ACON'),chunk('anih',words(36,n,n,0,0,0,0,4,1)),
   chunk('rate',words(...Array(n).fill(4))),
   chunk('LIST',cat([Buffer.from('fram'),...list.map(v=>chunk('icon',v))]))]));
}
async function main(){
 let meta=[],files=[],previews={};
 for(const role of roles){
  const a=source(role),key=a.key;
  const still=await Promise.all([...sizes,192,256].map(n=>raster(a,n,null)));
  const name=key+'.cur';files.push(name);put('build/cursors/'+name,directory(still));
  put('build/png/'+key+'.png',PNG.sync.write(a.master));
  if(key==='Arrow')put('build/fish.ico',directory(still,true));
  meta.push({key,design:role[1],zh:role[2],en:role[3],hotspots:Object.fromEntries(still.map(({n,x,y})=>[n,[x,y]]))});
  if(!['Wait','AppStarting'].includes(key))continue;
  const list=[];previews[key]=[];
  for(let f=0;f<frames;f++){
   // Keep each embedded CUR small for the Windows animation loader.
   const images=await Promise.all([32,48,64,128].map(n=>raster(a,n,f/frames)));
   list.push(directory(images.slice(0,3)));previews[key].push(images.at(-1).buf);
  }
  put('build/cursors/'+key+'.ani',ani(list));
 }
 files.push('AppStarting.ani','Wait.ani');
 put('docs/roles.json',JSON.stringify(meta,null,2)+'\n');
 put('build/assets.rc',files.map((f,i)=>(200+i)+' RCDATA "build/cursors/'+f+'"').join('\n')+'\n');
 put('build/files.h','static const wchar_t *files[]={'+files.map(f=>'L"'+f+'"').join(',')+'};\nstatic const wchar_t *roles[]={'+roles.map(r=>'L"'+r[0]+'"').join(',')+'};\n');
 const rows=[];
 for(let f=0;f<frames;f++){
  const row=await sharp({create:{width:320,height:160,channels:4,background:'#ecf5f4'}})
   .composite(['AppStarting','Wait'].map((k,i)=>({input:previews[k][f],raw:{width:128,height:128,channels:4},left:16+160*i,top:16}))).raw().toBuffer();
  rows.push(row);
 }
 await sharp(cat(rows),{raw:{width:320,height:160*frames,channels:4,pageHeight:160}}).gif({loop:0,delay:Array.from({length:frames},(_,i)=>i%3===2?60:70)}).toFile('docs/motion.gif');
}
main().catch(e=>{console.error(e);process.exitCode=1});
