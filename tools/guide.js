// Run node tools/guide.js to bake the tutorial into the sketch.
// Use --preview to export 480 x 272 PNGs from the final RGB565 pixels.
'use strict';
const sharp = require('sharp');
const fs = require('node:fs');
const width=480, height=272;
const ink='#07192f', navy='#102943', mint='#65f6c7', pale='#dcefff';
const cyan='#48efff', white='#fff', amber='#ffcc55', green='#00ff89', red='#ff4437';
let svg;
const add=s=>svg.push(s);
const group=(x,y,a=0,k=1)=>add(`<g transform="translate(${x} ${y}) rotate(${a}) scale(${k})">`);
const end=()=>add('</g>');
const box=(x,y,w,h,r,c,stroke='none',sw=1)=>add(
  `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}" rx="${r}" stroke="${stroke}" stroke-width="${sw}"/>`);
const path=(d,c,w=1,fill='none',opacity=1)=>add(
  `<path d="${d}" fill="${fill}" stroke="${c}" stroke-width="${w}" opacity="${opacity}" stroke-linecap="round" stroke-linejoin="round"/>`);
const dot=(x,y,r,c,o=1)=>add(`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}" opacity="${o}"/>`);
const text=(x,y,str,size=17,c=pale,bold=500,anchor='start')=>add(
  `<text x="${x}" y="${y}" text-anchor="${anchor}" font-family="Segoe UI,Arial,sans-serif" font-size="${size}" fill="${c}" font-weight="${bold}">${str}</text>`);

function car(x,y,angle,c,k=1) {
  group(x,y,angle,k);
  box(-15,-6,30,15,5,ink);
  box(-15,-8,30,15.5,5,c,ink,1.3);
  path('M-12 -6H11',white,1,'none',0.68);
  box(-9,-6,17,12,3,ink);
  box(-6,-6,9,12,2,c);
  path('M5 -4L6 -2V3','#6ca4ce',1);
  for (const side of [-1,1]) {
    dot(12,4*side,1.65,'#fff6c5');
    box(-14,4*side-1.6,2,3.2,0.8,'#ff2743');
  }
  end();
}

function ambulance(x,y) {
  group(x,y);
  box(-21,-10,42,24,5,ink);
  box(-21,-11,42,22,4,white,ink,1.3);
  path('M-18 -8H7M-18 8H7','#00b7a0',3);
  box(-10,-6.5,5,13,0.5,'#fc1433');
  box(-14,-2.5,13,5,0.5,'#fc1433');
  box(10,-8,6,16,2,ink);
  box(2,-10,6,20,1,ink);
  for(const d of [-1,1]) {
    const c=d<0?'#ff1739':'#2398ff';
    dot(5,d*9,9,c,0.4);
    path('M5 '+(d*4)+'v'+(d*11),c,4);
    dot(5,7*d,2.5,white);
    dot(18,6*d,1.5,amber);
  }
  end();
}

// The open direction has two outward chevrons, matching the playable map.
function junction(x,y,k=1) {
  group(x,y,0,k);
  for (let a=0;a<360;a+=90) {
    group(0,0,a);
    const open=a%180!==0,c=open?green:red;
    path('M-12 -23H12',c,17,'none',0.16);
    path('M-12 -23H12',ink,11);
    path('M-12 -23H12',c,6.5);
    if (open) path('M-5 -8L0 -13L5 -8',c,3.8);
    else for (const xx of [-8,0,8]) dot(xx,-23,1.5,'#ffd0b0');
    end();
  }
  end();
}

function tree(x,y) {
  dot(x+1,y+2,7,'#27644c');
  dot(x,y,6.4,'#4cc464');
  dot(x-1,y-1,4.3,'#9fdf56');
  dot(x-2,y-2,1.7,'#dae86d');
}

function streets(x,y,r) {
  const cross=(w,c)=>path('M0 '+y+'H210M'+x+' 46V219',c,w);
  box(12,54,190,156,0,'#56a46e');
  cross(2*r+10,'#c2b597');
  cross(2*r+4,'#eef4d5');
  cross(2*r,'#334960');
  box(x-r,y-r,2*r,2*r,3,'#273c56');
  for(let i=0;i<360;i+=90) {
    group(x,y,i);
    for(let p=r+8;p<120;p+=18) path('M0 '+p+'v8','#94a7b8',1.6);
    end();
  }
}

function practice() {
  streets(105,132,31);
  for(const dx of [0,132]) {
    box(25+dx,67,29,19,3,'#958768');
    box(25+dx,64,29,19,3,'#f7cc8b',white,1.5);
    for(const x of [29,40]) box(x+dx,68,7,7,1,'#417298');
    tree(60+dx*0.9,89); tree(28+dx,182); tree(51+dx,196);
  }
  for(let a=0;a<=270;a+=90) {
    group(105,132,a);
    for(let xx=-24;xx<25;xx+=7) path('M'+xx+' -37v4','#dce7f5',3.6);
    end();
  }
  car(48,147,0,'#ffb01e');
  car(162,117,180,'#3faff9');
  car(90,76,90,'#f05f69',0.94);
  car(120,188,-90,white,0.94);
  junction(105,132);
}

function emergency() {
  streets(112,136,24);
  for(const [x,y] of [[36,94],[69,174],[45,191],[173,178]]) tree(x,y);
  box(22,65,86,29,14,ink,'#ff6886',1.5);
  dot(37,79.5,9,'#ff2d48');
  path('M37 75v9M32.5 79.5h9',white,3);
  text(77,85,'30 s',17,white,750,'middle');
  ambulance(45,146);
  junction(112,136,0.72);
  for(let a=0;a<360;a+=90) {
    group(112,136,a);
    path('M-14 -23H-19Q-23 -23-23 -19V-14',ink,6);
    path('M-14 -23H-19Q-23 -23-23 -19V-14',cyan,3);
    end();
  }
  for(const x of [72,81,140,148]) {
    group(x,136);
    path('M0 -6L5 0L0 6',ink,7);
    path('M0 -6L5 0L0 6',cyan,3.5);
    end();
  }
  car(167,148,-28,'#fa6850',0.86);
  car(182,123,160,'#3da3ff',0.84);
  path('M172 115L189 145H155Z',ink,5,amber);
  path('M172 125v8',ink,4);
  dot(172,139,2,ink);
}

function scoring() {
  streets(144,130,22);
  for(const [x,y] of [[27,97],[107,92],[28,176],[98,193],[55,182]]) tree(x,y);
  box(26,66,71,28,14,ink,mint);
  text(61,86,'+100',18,mint,800,'middle');
  car(30,141,0,'#3da3ff',0.92);
  car(63,141,0,'#ec5362',0.92);
  car(96,141,0,'#ffb720',0.92);
  junction(144,130,0.72);
  for(const x of [171,180]) {
    group(x,141);
    path('M0 -5L5 0L0 5',mint,3.5);
    end();
  }
  car(155,180,-90,white,0.92);
}
function page(index) {
  svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1088" viewBox="0 0 480 272">'];
  box(0,0,width,height,0,ink);
  const road='M245 -54Q348 80 434 -47M59 292L95 256Q144 201 225 295';
  path(road,'#19405a',38);
  path(road,'#0c263f',35);
  add(`<path d="${road}" fill="none" stroke="#264c64" stroke-width="2" stroke-dasharray="9 10"/>`);
  dot(33,28,16,'#1b4059');
  text(33,34,String(index+1),18,mint,800,'middle');
  text(60,37,['Switch the lights','Emergency calls','Beat gridlock'][index],25.5,white,750);
  box(393,12,71,33,16.5,'#15364f','#4a718c');
  text(428,34,'Skip',16,white,650,'middle');
  add('<defs><clipPath id="scene"><rect x="16" y="58" width="178" height="148" rx="17"/></clipPath></defs><g clip-path="url(#scene)">');
  [practice,emergency,scoring][index]();
  end();
  box(16,58,178,148,17,'none',index===0?mint:'#7aafc5',1.8);
  const line=(y,str,c,b)=>text(211,y,str,17,c,b);
  if (!index) {
    path('M228 76H211L218 69M211 76L218 83',mint,2.5);
    text(237,82,'Tap the junction',18,mint,700);
    line(108,'Green arrows show who');
    line(130,'can go. Tap again');
    line(152,'to switch directions.');
    line(180,'Amber',amber,750);
    text(270,180,'means the lights');
    line(202,'are changing.');
  } else if (index===1) {
    line(78,'Follow the cyan arrows.',cyan,750);
    line(101,'Give the responder green');
    line(124,'lights along the route.');
    line(155,'Reach the crash within');
    line(178,'30 seconds',white,700);
    text(304,178,'to earn');
    line(201,'500 bonus points.',mint,750);
  } else {
    line(78,'Earn 100 points per trip.',mint,750);
    line(103,'Each waiting car costs');
    line(126,'one point per second.');
    line(155,'Open the exit first.',white,750);
    line(178,'Clear queues before the');
    line(201,'countdown runs out.');
  }
  if (index) {
    box(16,221,100,41,20.5,'#193a56','#547b99');
    path('M40 235L33 241.5L40 248M33 241.5H48',white,2.5);
    text(58,247,'Back',17,white,700);
  }
  for(let i=0;i<3;++i) {
    if (i===index) box(208+i*23,237,18,8,4,mint);
    else dot(217+i*23,241,4,'#55809c');
  }
  box(354,221,110,41,20.5,mint);
  text(394,247,index===2?'Done':'Next',17,navy,750,'middle');
  path(index===2?'M427 241L433 247L443 235':'M428 241.5H442M435 235L442 241.5L435 248',navy,2.8);
  add('</svg>');
  return svg.join('');
}

// Pack a palette index per pixel. Distances are in pixels so a decoder can
// reference an earlier part of the RGB565 output with no history buffer.
// 0..127 store 1..128 literal indices, 128..255 copy 3..130 prior pixels.
function pack(a) {
  const out=[],last=new Map(),prev=new Int32Array(a.length);
  let start=0;
  function literal(end) {
    while (start<end) {
      const n=Math.min(end-start,128);
      out.push(n-1,...a.subarray(start,start+n));
      start+=n;
    }
  }
  function remember(i) {
    const key=a[i]+(a[i+1]<<8)+(a[i+2]<<16);
    prev[i]=last.get(key)??-1;
    last.set(key,i);
  }
  for(let i=0;i<a.length;) {
    remember(i);
    const limit=Math.min(a.length-i,130);
    let n=0,dist=0,count=0;
    for(let j=prev[i];j>=0 && i-j<=65535 && count++<48;j=prev[j]) {
      let m=0;
      while (m<limit && a[i+m]===a[j+m]) ++m;
      if (m>n) { n=m; dist=i-j; }
      if (m===limit) break;
    }
    if (n<4) { ++i; continue; }
    literal(i);
    out.push(128+n-3,dist&255,dist>>8);
    for(let j=1;j<n;++j) remember(i+j);
    start=i+=n;
  }
  literal(a.length);
  return out;
}

async function render(name,svg) {
  const indexed=await sharp(Buffer.from(svg)).resize(width,height)
    .png({palette:true,colours:192,dither:0}).toBuffer();
  const rgb=await sharp(indexed).removeAlpha().raw().toBuffer();
  const keys=new Map(),indices=new Uint8Array(width*height);
  for(let i=0;i<rgb.length;i+=3) {
    const r=rgb[i]>>3,g=rgb[i+1]>>2,b=rgb[i+2]>>3,c=(r<<11)|(g<<5)|b;
    if (!keys.has(c)) keys.set(c,keys.size);
    indices[i/3]=keys.get(c);
    rgb[i]=(r<<3)|(r>>2);
    rgb[i+1]=(g<<2)|(g>>4);
    rgb[i+2]=(b<<3)|(b>>2);
  }
  if (keys.size>256) throw Error('Guide exceeds palette');
  const packed=pack(indices);
  if (process.argv.includes('--preview')) {
    const raw={width,height,channels:3};
    await sharp(rgb,{raw}).png().toFile('guide-'+name+'.png');
    if (name==='lights') {
      const light=await sharp(rgb,{raw}).extract({left:74,top:101,width:62,height:62}).rotate(90).png().toBuffer();
      await sharp(rgb,{raw}).composite([{input:light,left:74,top:101}]).png().toFile('guide-switched.png');
    }
  }
  const size=packed.length+2*keys.size;
  console.log(name,size);
  return {name,packed,palette:[...keys.keys()],size};
}

function array(type,name,values) {
  const lines=[];
  for(let i=0;i<values.length;i+=28) lines.push('    '+values.slice(i,i+28).join(',')+',');
  return 'inline constexpr '+type+' '+name+'[]={\n'+lines.join('\n')+'\n};\n';
}
async function main() {
  const scenes=[];
  for (const [i,name] of ['lights','rescue','score'].entries())
    scenes.push(await render(name,page(i)));
  const size=scenes.reduce((total,s)=>total+s.size,0);
  console.log(size,'bytes in flash');
  if (size>70000) throw Error('Tutorial exceeds its flash budget');
  let out=`// Generated by tools/guide.js. RGB565 tutorial scenes.
#pragma once
#include <stdint.h>

namespace Guide {
`;
  for (const s of scenes) out+=array('uint16_t',s.name+'Palette',s.palette)+array('uint8_t',s.name,s.packed);
  out+=`
inline void draw(uint16_t* dst,unsigned page,bool flipped) {
    const uint8_t* src=page==1 ? rescue : page==2 ? score : lights;
    const uint16_t* palette=page==1 ? rescuePalette : page==2 ? scorePalette : lightsPalette;
    uint16_t* signal=dst+101*480+74;
    const uint16_t* end=dst+480*272;
    while (dst<end) {
        const int token=*src++;
        if (token<128) {
            for(int i=0;i<=token;++i) *dst++=palette[*src++];
        } else {
            const unsigned distance=src[0]+(src[1]<<8);
            src+=2;
            const uint16_t* match=dst-distance;
            // Overlapping matches expand solid blocks and repeated rows.
            for(int i=0;i<token-128+3;++i) *dst++=*match++;
        }
    }
    // The 62 px square at the centre is rotationally symmetric except for
    // the signal. Rotate it in place, keeping the cars and text untouched.
    if (page==0 && flipped) {
        for(int y=0;y<31;++y) for(int x=y;x<61-y;++x) {
            auto& top=signal[y*480+x];
            auto& left=signal[(61-x)*480+y];
            auto& bottom=signal[(61-y)*480+61-x];
            auto& right=signal[x*480+61-y];
            const uint16_t saved=top;
            top=left;
            left=bottom;
            bottom=right;
            right=saved;
        }
    }
}
} // namespace Guide
`;
  fs.writeFileSync('src/graphics/Guide.h',out);
}
main().catch(e=>{console.error(e);process.exitCode=1;});
