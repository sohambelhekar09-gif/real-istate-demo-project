/**
 * Procedural surfaces for Residence. Run with Node >= 22.15, no deps:
 *     node Tools/Residence/make_surfaces.mjs
 * Add one or more names (e.g. Marble Walnut) for a partial rebuild.
 *
 * All samples are taken at texel centers. Albedo is in sRGB, displacement
 * in millimeters. UVs increase right/down. The normal maps use DirectX
 * green, with wrapped central differences on the actual relief field.
 */
import { crc32, deflateSync } from 'node:zlib';
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const folder = join(dirname(fileURLToPath(import.meta.url)), 'Surfaces');
const wanted = process.argv.slice(2);
mkdirSync(folder, {recursive:true});

const { abs, cos, sin, floor, round, sqrt, PI, min, max, exp, imul } = Math;
const tau = PI * 2;
const fract = x => x - floor(x);
const lerp = (a,b,f) => a + (b-a)*f;
const saturate = x => min(1,max(0,x));
const cubic = x => x*x*(3-2*x);
const smooth = (a,b,v) => cubic(saturate((v-a)/(b-a)));
const byte = v => min(255,max(0,round(v)));
const bell = x => exp(-x*x);
const edge = x => abs(x-round(x));

// Periodic value noise. Integer matrix transforms of (u,v) allow a
// non-axis-aligned grain while preserving both seams.
function hash(x,y,seed=0) {
  let q = imul(x,0x3e573201) ^ imul(y,0x9e3779b1) ^ imul(seed,0x91e10da5);
  q = imul(q^(q>>>16),0x7feb352d);
  q = imul(q^(q>>>15),0x846ca68b);
  return ((q^(q>>>16))>>>0) / 2147483648 - 1;
}
function n(u,v,nx,ny,seed) {
  const x=fract(u)*nx, y=fract(v)*ny;
  const i=floor(x), j=floor(y);
  const i1=i+1===nx?0:i+1, j1=j+1===ny?0:j+1;
  const a=cubic(x-i), b=cubic(y-j);
  return lerp(lerp(hash(i,j,seed),hash(i1,j,seed),a),
              lerp(hash(i,j1,seed),hash(i1,j1,seed),a),b);
}

function pngChunk(key, data) {
  const chunk = Buffer.alloc(12+data.length);
  chunk.writeUInt32BE(data.length);
  chunk.write(key,4);
  data.copy(chunk,8);
  chunk.writeUInt32BE(crc32(chunk.subarray(4,-4)),chunk.length-4);
  return chunk;
}
function save(name, size, pixels) {
  const head=Buffer.alloc(13);
  head.writeUInt32BE(size,0);
  head.writeUInt32BE(size,4);
  head[8]=8; head[9]=2;
  const stride=size*3;
  const rows=Buffer.alloc(size*(stride+1));
  for(let y=0;y<size;y++) {
    const k=y*(stride+1), j=y*stride;
    rows[k]=1; // PNG Sub
    for(let i=0;i<stride;i++) rows[k+1+i]=pixels[j+i]-(i<3?0:pixels[j+i-3]);
  }
  const file = Buffer.concat([
    Buffer.from([137,80,78,71,13,10,26,10]),
    pngChunk('IHDR',head), pngChunk('IDAT',deflateSync(rows)), pngChunk('IEND',Buffer.alloc(0))
  ]);
  writeFileSync(join(folder,'T_'+name+'.png'),file);
}

function bake(name,size,mm,sample) {
  if(wanted.length && !wanted.includes(name)) return;
  console.time(name);
  const rgb=Buffer.alloc(size*size*3);
  const relief=mm ? new Float32Array(size*size) : null;
  for(let j=0;j<size;j++) {
    for(let i=0;i<size;i++) {
      const [r,g,b,h]=sample((i+.5)/size,(j+.5)/size,i,j);
      const k=j*size+i;
      rgb[3*k]=byte(r); rgb[3*k+1]=byte(g); rgb[3*k+2]=byte(b);
      if(relief) relief[k]=h;
    }
  }
  save(name,size,rgb);
  if(relief) {
    const mask=size-1, scale=size/(2*mm);
    for(let j=0;j<size;j++) {
      for(let i=0;i<size;i++) {
        const k=3*(j*size+i);
        const x=(relief[j*size+((i-1)&mask)]-relief[j*size+((i+1)&mask)])*scale;
        const y=(relief[((j-1)&mask)*size+i]-relief[((j+1)&mask)*size+i])*scale;
        const s=127.5/sqrt(1+x*x+y*y);
        rgb[k]=byte(127.5+x*s); rgb[k+1]=byte(127.5+y*s); rgb[k+2]=byte(127.5+s);
      }
    }
    save(name+'_N',size,rgb);
  }
  console.timeEnd(name);
}

// Growth rings seen through a gently curved cut. A periodic warp follows
// the long fibers, with darker, recessed pores concentrated in latewood.
function grain(x,y,seed,oak) {
  const bend=n(x,y,4,6,seed)*.009+n(x,y,11,13,seed+1)*.0019+
             n(x,y,30,24,seed+2)*.0005+n(x,y,95,65,seed+3)*.00017;
  const cross=y+bend;
  const radius=oak ? sqrt(cross*cross + (.017+.011*sin(tau*x))**2) : cross;
  const rings=radius*(oak?213:211)+n(x,cross,4,39,seed+4)*.51+
              n(x,cross,13,140,seed+10)*.16;
  const late=bell(edge(rings)*7);
  const fleck=n(x,cross,36,302,seed+5);
  const rays=n(x,cross,196,80,seed+6);
  const fibers=n(x,cross,46,902,seed+7);
  const wash=n(x,cross,5,31,seed+8);
  const stripe=n(x,cross,7,145,seed+9);
  const open=smooth(.27,.9,fibers*.83+fleck*.66+late*.26);
  const color=wash*11+stripe*8+fibers*8+fleck*4+rays*4-
              open*24-(late-.26)*(9+5*wash)+sin(rings*tau)*3;
  return [color,.028*stripe+.045*fibers-.14*open-.035*late];
}

// Two staggered lengths per 20cm course. Each plank has its own
// growth center, heartwood tint, fiber offsets and occasional pin knot.
function oak(u,v,i,j) {
  const row=floor(v*15);
  const s=fract(u+row*.17+hash(row,48)*.034);
  const cut=.5+.102*hash(row,290);
  const plank=s<cut?row*2:row*2+1;
  const w=s<cut?cut:1-cut, t=s<cut?s:s-cut;
  const across=fract(v*15);
  const d=min(min(t,w-t)*3000,min(across,1-across)*200);
  const seam=1-smooth(.15,1.8,d);
  const bevel=1-smooth(0,3.1,d);
  const x=2*t+hash(plank,91), y=(across-.5)/7.5+.16*hash(plank,74);
  let dx=0, dy=0, knot=0;
  if(hash(plank,55)>.4) {
    const a=(t/w-.5-hash(plank,87)*.41)*54, b=(across-.5-hash(plank,94)*.44)*16;
    const rad=sqrt(a*a+b*b);
    const influence=bell(rad*.33);
    dx=.016*a*influence; dy=.004*b*influence;
    knot=(sin(rad*19)*9*influence+58*bell(rad*1.3));
  }
  const [fiber,height]=grain(x+dx,y+dy,plank*17+3,true);
  const tone=hash(plank,31)*10+hash(plank,305)*6;
  const warm=hash(plank,391)*6;
  const value=tone+fiber+hash(i,j,4)*5-knot;
  const ao=1-.34*seam-.065*bevel;
  return [(188+value+warm*.39)*ao,(147+value)*ao,(103+value-warm)*ao,
          height-.74*bevel-.21*seam-.002*knot];
}
function walnut(u,v,i,j) {
  const [fiber,h]=grain(v,u,805,false);
  const figure=n(v,u,3,17,411)*15+n(v,u,3,6,412)*12;
  const value=figure+fiber+hash(i,j,260)*4;
  return [126+value,84+value*.85,56+value*.68,h*.75];
}

function marble(u,v,i,j) {
  // Long mineral fractures, with small recursive perturbations added
  // first so that short tributaries share the same distortion.
  let x=u, y=v;
  for(let k=512;k>=4;k/=2) {
    const a=n(x,y,k,k,51+k), b=n(x,y,k,k,99+k);
    x+=.154*a/k; y+=.157*b/k;
  }
  const s=x-y, t=x+y;
  const fold=n(s,t,3,6,19)+.23*n(s,t,6,18,30)+.041*n(s,t,17,42,203);
  const vein=abs(fold);
  const secondary=abs(n(x,s,7,11,42)+n(x,y,15,12,11)*.13);
  const fog=n(s,t,5,9,17)*.60+n(s,t,16,25,31)*.24+n(x,y,60,60,53)*.16;
  const mask=smooth(-.64,.42,n(x,y,6,5,414)*.75+n(x,y,19,21,704)*.25);
  const streak=mask*(bell(vein/.19)*16+bell(vein/.037)*24+bell(vein/.011)*22+
                     bell(secondary/.033)*21+bell(abs(fold-.2)/.015)*12);
  const dust=hash(i,j,12);
  const cloud=n(x,y,3,4,210)*4+fog*13+n(x,y,32,43,92)*3+n(x,y,190,211,808)*3+dust*2;
  const d=min(edge(u*3),edge(v*3))*1000;
  const grout=1-smooth(.64,1.85,d);
  const bevel=1-smooth(.2,3.0,d);
  return [lerp(229+cloud-streak,144,grout),
          lerp(225+cloud-streak*.94,137,grout),
          lerp(216+cloud-streak*.8,125,grout),
          -.71*bevel-.26*grout-.0007*streak+.009*dust];
}

function linen(u,v,i,j) {
  const s=u*220+n(u,v,53,8,49)*.3, t=v*220+n(u,v,8,61,33)*.28;
  const warp=cos(s*tau), weft=cos(t*tau);
  const raised=cos(s*PI)*cos(t*PI);
  const weave=lerp(warp,weft,.5+.5*raised);
  const fuzz=hash(i,j,11);
  const slub=n(u,v,200,13,65)+n(u,v,20,198,42);
  const color=231+weave*14+fuzz*12+slub*6+n(u,v,37,42,9)*4;
  return [color,color,color,weave*.12+slub*.025+fuzz*.044];
}
function paint(u,v,i,j) {
  const grit=n(u,v,452,452,88)+hash(i,j,7)*.61;
  const body=n(u,v,58,61,99)+n(u,v,173,153,39);
  const color=233+grit*3+body*1.4+n(u,v,11,9,22)*1.5;
  return [color,color,color,.047*grit+.023*body];
}

// A flat-woven wool carpet. Coordinates and border widths are expressed
// in fractions of the shorter side of the actual 3:2 carpet.
function rug(u,v,i,j) {
  const x=u*1.5+.0018*n(u,v,18,21,314)+.001*hash(i,j,54);
  const y=v+.0016*n(u,v,18,21,109)+.001*hash(i,j,58);
  const d=min(x,1.5-x,y,1-y);
  const edgeDist=min(u*1.5,1.5-u*1.5,v,1-v);
  const warp=sin(tau*(u*373+n(u,v,13,15,33)*.27));
  const weft=sin(tau*(v*308+n(u,v,31,10,11)*.24));
  const wool=hash(i,j,33)*21+n(u,v,303,106,71)*12+n(u,v,91,41,41)*7;
  const variation=warp*7+weft*4+wool+n(u,v,8,93,11)*6+n(u,v,9,14,44)*7;
  const cream=[213,201,178], sand=[190,173,145], umber=[138,108,83], ink=[73,66,55];
  let color=cream;
  if(edgeDist<.009) color=umber;
  else if(d<.028) color=sand;
  else if(d<.037 || abs(d-.052)<.0025) color=ink;
  else if(d>.075) {
    const a=x-.505, b=y-.5;
    const arch=sqrt(a*a+min(0,b)**2);
    const bend=sqrt((a-.505)**2+max(0,b)**2);
    if(arch<.405 || (bend>.327 && x>1.01)) color=sand;
    if(arch<.324) color=cream;
    if(bend<.321) color=sand;
    if(arch<.157 || bend<.118) color=umber;
    if(arch<.114) color=sand;
    if(bend<.069) color=ink;
    const radius=x<.751?arch:bend;
    if(radius>.155 && radius<.245 && edge(radius*38)<.111) color=ink;
    if((abs(arch-.37)<.007 && x<.86) || (abs(bend-.38)<.007 && x>.86)) color=ink;
    if(x>1.29 && y<.215 && x<1.368) color=umber;
    if(x<.217 && y>.781 && x>.124) color=ink;
  }
  const worn=hash(i,j,61)>.89? .47: .08;
  return color.map((c,k)=>lerp(c,cream[k],worn)+variation);
}

// Two companion linocuts on toothy ivory paper, designed for 2:3 frames.
// Distort pigment boundaries at several scales for a hand-printed edge.
function print(u,v,i,j,night) {
  const paper=[237,226,205], ink=[41,48,46], sienna=[177,79,47];
  const clay=[211,150,102], ochre=[212,164,86], olive=[111,118,87], mist=[204,192,164];
  const deckle=n(u,v,75,107,77)*.0013+hash(i,j,582)*.001;
  const x=u+.004*n(u,v,10,15,11)+deckle;
  const y=v*1.5+.004*n(u,v,8,13,31)+deckle;
  const tooth=hash(i,j,201);
  const texture=tooth*10+n(u,v,172,190,23)*8+n(u,v,53,80,219)*4;
  const brush=n(u,v,21,33,71)*7+n(u,v,84,5,11)*3+n(u,v,9,13,111)*6;
  const len=(a,b)=>sqrt(a*a+b*b);
  let pigment=paper;
  if(x>.086 && x<.914 && y>.094 && y<1.406) {
    if(!night) {
      const sun=len(x-.631,y-.455);
      const ridge=.78-.33*x+.037*sin(x*8);
      const field=1.09-.15*x+.14*sin(x*5.7-.81);
      const cove=len(x+.06,y-1.62);
      if(x<.378 && y<.98 && x>.125 && y>.164 && edge(x*71)<.172) pigment=mist;
      if(sun<.206) pigment=sienna;
      else if(abs(sun-.233)<.002) pigment=ochre;
      if(y>ridge) pigment=clay;
      if(y>.59+.44*x+.037*cos(x*8)) pigment=olive;
      if(y>field) pigment=ink;
      if(cove<.545) pigment=sienna;
      if(cove<.776 && cove>.5 && edge(cove*43)<.081) pigment=paper;
      if(x>.715 && x<.81 && y>1.178) pigment=ochre;
    } else {
      const sun=len(x-.365,y-.446);
      const canopy=len(x-.67,max(.515-y,0));
      const hill=len(x-.862,y-1.377);
      const wave=len(x-.117,y-1.7);
      if(canopy<.242) pigment=ink;
      if(sun<.173) pigment=ochre;
      else if(sun<.233 && edge(sun*69)<.133) pigment=sienna;
      if(y>.733+.124*sin(x*4.54-.36)+.018*cos(12*x)) pigment=mist;
      if(y>.838+.181*sin(x*5.5-1.9)) pigment=sienna;
      if(hill<.462) pigment=olive;
      if(wave<.571) pigment=ink;
      if(wave<.83 && wave>.619 && edge(wave*39)<.111) pigment=paper;
      if(x>.197 && x<.275 && y>1.288) pigment=clay;
    }
  }
  const wear=.019+.37*smooth(.996,1.31,tooth+n(u,v,173,316,7)*.33);
  if(pigment===paper) return paper.map(c=>c+texture*.75);
  return pigment.map((c,k)=>lerp(c,paper[k],wear)+texture+brush);
}

bake('Oak',2048,3000,oak);
bake('Walnut',1024,1500,walnut);
bake('Marble',2048,3000,marble);
bake('Linen',1024,500,linen);
bake('Paint',1024,1000,paint);
bake('Rug',1024,0,rug);
bake('ArtA',1024,0,(u,v,i,j)=>print(u,v,i,j,false));
bake('ArtB',1024,0,(u,v,i,j)=>print(u,v,i,j,true));
