// Bake the garden's seamless canopy tile with Node 22.15+ and no packages.
// Every branch and its shadow wraps at the edges. The layered relief is
// part of the diffuse color so that distant crowns require just one sample.
import { crc32, deflateSync } from 'node:zlib';
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const {abs, cos, sin, exp, floor, ceil, sqrt, imul, PI, min, max} = Math;
const N = 1024, MASK = N-1;
const pixels = new Uint8ClampedArray(N*N*3);
const clamp = t => min(1,max(0,t));
const ease = t => t*t*(3-2*t);
let state = 417;
function random() {
  state = (imul(1664525,state) + 1013904223) >>> 0;
  return state / 4294967296;
}
function grid(side) {
  const values = Array.from({length:side*side}, ()=>random()*2-1);
  const at = (x,y) => values[(x&(side-1))+(y&(side-1))*side];
  return (x,y)=>{
    x *= side/N; y *= side/N;
    const i=floor(x), j=floor(y), u=ease(x-i), v=ease(y-j);
    return (1-v)*((1-u)*at(i,j)+u*at(i+1,j))+v*((1-u)*at(i,j+1)+u*at(i+1,j+1));
  };
}
const broad=grid(4), clumps=grid(8), dapple=grid(16), tips=grid(32), flecks=grid(128);
const index = (x,y) => 3*((x&MASK)+(y&MASK)*N);
for(let y=0;y<N;y++) for(let x=0;x<N;x++) {
  const k=index(x,y), n=10*clumps(x,y)+9*tips(x,y)+5*flecks(x,y);
  pixels[k]=15+n; pixels[k+1]=34+n; pixels[k+2]=21+n*.6;
}

function leaf(x,y,angle,length,width,light) {
  const cs=cos(angle), sn=sin(angle);
  const bend=1.3*(random()-.5), fold=random()-.5, hue=random()-.5;
  const intensity=light*(.69+.59*random());
  const pale=clamp((intensity-.52)*1.65);
  const red=18+intensity*(78+31*pale+21*hue);
  const green=32+intensity*(95+19*pale+12*hue);
  const blue=22+intensity*(40-10*hue);
  const reach=width*(.65+abs(bend)*.32)+2;
  const dx=length*cs, dy=length*sn;
  for(let j=floor(y+min(0,dy)-reach); j<=ceil(y+max(0,dy)+reach); j++) {
    for(let i=floor(x+min(0,dx)-reach); i<=ceil(x+max(0,dx)+reach); i++) {
      const u=((i-x)*cs+(j-y)*sn)/length;
      if(u<=0 || u>=1) continue;
      const v=2*((j-y)*cs-(i-x)*sn)/width-bend*sin(u*PI);
      const radius=sin(PI*u)**.75*(1.17-.34*u)*(1+.023*sin(u*41));
      const side=abs(v)/radius;
      if(side>1) continue;
      // A narrow half-tone penumbra on the leaves immediately underneath.
      const shadow=index(i+3,j+5);
      for(let c=0;c<3;c++) pixels[shadow+c]*=.59;
      const rib=exp(-500*v*v)*(1-u)*.22;
      const veins=max(0,cos(47*(u-.24*abs(v))))**9*.068;
      const shape=1+.4*fold*Math.sign(v)+.38*u-.19*side+.065*sin(u*9+v*.7);
      const sun=shape+rib+veins+random()*.105-.107;
      const k=index(i,j);
      pixels[k]=red*sun; pixels[k+1]=green*sun; pixels[k+2]=blue*sun;
    }
  }
}

// Newer leaves grow toward the ends of alternating paired shoots.
for(let layer=0;layer<5;layer++) {
  for(let shoot=0;shoot<156-layer*15;shoot++) {
    const x0=random()*N, y0=random()*N, direction=random()*2*PI;
    const vigor=.62+random()*.78;
    const light=.07+layer*.166+.18*random()+.11*broad(x0,y0);
    for(let i=0;i<9;i++) {
      const dist=i*6.9*vigor, theta=direction+.20*sin(i*.7);
      const x=x0+cos(theta)*dist, y=y0+sin(theta)*dist;
      const a=theta+(i%2===0?1:-1)*(i===8?0:.71+random()*.69);
      const len=(29+random()*35)*vigor;
      leaf(x,y,a,len,len*(.24+random()*.30), light*(.73+i*.056));
    }
  }
}

for(let y=0;y<N;y++) for(let x=0;x<N;x++) {
  const k=index(x,y);
  const sun=clamp(.51+.59*broad(x,y)+.48*clumps(x,y)+.42*dapple(x,y)+.27*tips(x,y));
  const tone=.63+.73*sun+.09*flecks(x,y);
  pixels[k] *= tone*(.91+.15*sun);
  pixels[k+1] *= tone;
  pixels[k+2] *= .89+.13*sun;
}

function chunk(key,payload) {
  const b=Buffer.alloc(12+payload.length);
  b.writeUInt32BE(payload.length);
  b.write(key,4);
  payload.copy(b,8);
  b.writeUInt32BE(crc32(b.subarray(4,-4)),b.length-4);
  return b;
}
const header=Buffer.alloc(13);
header.writeUInt32BE(N,0); header.writeUInt32BE(N,4);
header[8]=8; header[9]=2;
const rows=Buffer.alloc(N*(3*N+1));
for(let j=0;j<N;j++) {
  rows.set(pixels.subarray(3*N*j,3*N*(j+1)),j*(3*N+1)+1);
}
const folder=join(dirname(fileURLToPath(import.meta.url)), 'Surfaces');
mkdirSync(folder,{recursive:true});
writeFileSync(join(folder,'T_Canopy.png'), Buffer.concat([
  Buffer.from([137,80,78,71,13,10,26,10]),
  chunk('IHDR',header),chunk('IDAT',deflateSync(rows)),chunk('IEND',Buffer.alloc(0)),
]));
