// Run from the sketch root with Node.js, sharp and qrcode.
// The workshop's About page uses https://thelastoutpostworkshop.github.io/portrait.webp
// The local copy keeps the artwork reproducible without a network connection.
'use strict';
const fs = require('node:fs');
const sharp = require('sharp');
const QRCode = require('qrcode');

const width = 480, height = 272;
const destination = 'https://thelastoutpostworkshop.github.io/makertools/';

const svg = ['<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="1920" height="1088" viewBox="0 0 480 272">'];
const add = shape => svg.push(shape);
const mint = '#65f6c7';
const rect = (x,y,w,h,r,fill,stroke='none') => add(`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" stroke="${stroke}"/>`);
const dot = (x,y,r,fill,opacity=1) => add(`<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" opacity="${opacity}"/>`);
const label = (x,y,text,size,weight=700,fill='white',anchor='start') => add(
  `<text x="${x}" y="${y}" text-anchor="${anchor}" font-family="Segoe UI,Arial,sans-serif" font-size="${size}" font-weight="${weight}" fill="${fill}">${text}</text>`
);

add(`<defs>
  <linearGradient id="bg" x2="0" y2="1"><stop stop-color="#112f4d"/><stop offset="1" stop-color="#040e1f"/></linearGradient>
  <linearGradient id="sky" x2="0" y2="1"><stop stop-color="#00aced"/><stop offset="1" stop-color="#a1ffdb"/></linearGradient>
  <clipPath id="photo"><rect x="16" y="61" width="120" height="120" rx="17"/></clipPath>
</defs>`);
rect(0,0,width,height,0,'url(#bg)');
const road = 'M78 -60L150 5Q280 103 348 45L497 -55M-27 200L71 276';
for (const [color,size,dash] of [['#204563',44,''],['#0b213a',40,''],['#294963',2,'10 10']])
  add(`<path d="${road}" fill="none" stroke="${color}" stroke-width="${size}" stroke-dasharray="${dash}"/>`);

// The entire upper left 110 x 58 area responds to Back.
rect(15,10,82,37,18.5,mint);
add('<path d="M40 22L33 28.5L40 35M33 28.5H46" fill="none" stroke="#10273f" stroke-linecap="round" stroke-linejoin="round" stroke-width="2.5"/>');
label(52,34,'Back',16,700,'#10273f');
label(240,38,'About Traffic <tspan fill="#65f6c7">Jam</tspan>',26,750,'white','middle');
rect(400,14,63,29,14.5,'#041427','#587a92');
for (const [i,color] of ['#ff4c40','#ffb816','#00f392'].entries()) {
  dot(413.5+18*i,28.5,8.4,color,0.15);
  dot(413.5+18*i,28.5,6.2,color);
  dot(412+18*i,27,2,'white',0.54);
}

add('<g clip-path="url(#photo)">');
rect(16,61,120,120,0,'url(#sky)');
dot(38,89,16,'#fff2a8',0.3);
dot(38,89,12,'#fff2a8');
for (const [i,h] of [33,56,45,72,42,48,77,53,56,39,62,44,51].entries()) {
  const x=14+i*10;
  rect(x,181-h,10,80,0,'#2376a2');
  rect(x,181-h,3,80,0,'#4095bd');
  for (let y=185-h;y<180;y+=6) rect(x+5,y,3,3,0,'#8be0e8');
}
add(`<image x="14" y="63" width="119" height="119" xlink:href="data:image/png;base64,PORTRAIT"/>`);
add('</g>');
rect(16,61,120,120,17,'none','#7dd5e3');
label(151,98,'The Last',24);
label(151,126,'Outpost',24);
label(151,154,'Workshop',24,750,mint);
for (const [i,line] of ['Building props led me to coding.', 'Now I share tools and tutorials', 'for Arduino and ESP32 projects.'].entries())
  label(16,207+i*22,line,16,500,'#deefff');

// Four white modules on every side plus a little room for the rounded frame.
const qr = QRCode.create(destination,{errorCorrectionLevel:'M'});
const scale=4, side=qr.modules.size*scale;
const cx=377, cy=149;
if (side>132) throw new Error('QR exceeds the available width');
rect(cx-87,cy-87,174,174,16,'white');
label(cx,259,'Scan for <tspan fill="#65f6c7">Maker Tools</tspan>',16,700,'white','middle');
add('</svg>');

// A token with bit 15 set repeats the next pixel. Otherwise copy the
// indicated number of literal pixels. The portrait keeps full RGB565 detail.
function pack(pixels) {
  const words=[];
  let start=0;
  function literal(end) {
    while (start<end) {
      const n=Math.min(end-start,0x7fff);
      words.push(n,...pixels.slice(start,start+n));
      start+=n;
    }
  }
  for (let i=0;i<pixels.length;) {
    let j=i+1;
    while (j<pixels.length && j-i<0x7fff && pixels[i]===pixels[j]) ++j;
    if (j-i>=3) {
      literal(i);
      words.push(0x8000|(j-i),pixels[i]);
      start=j;
    }
    i=j;
  }
  literal(pixels.length);
  return words;
}

async function build() {
  const portrait=(await sharp('tools/portrait.webp').png().toBuffer()).toString('base64');
  const rgb=await sharp(Buffer.from(svg.join('').replace('PORTRAIT',portrait))).resize(width,height).removeAlpha().raw().toBuffer();
  // Paint modules at the final resolution. No resampling or blurred edges.
  for (let y=0;y<side;++y) for (let x=0;x<side;++x) {
    const at=3*((cy-side/2+y)*width+cx-side/2+x);
    rgb.fill(qr.modules.get(Math.floor(y/scale),Math.floor(x/scale)) ? 0 : 255,at,at+3);
  }
  const pixels=[];
  for (let i=0;i<rgb.length;i+=3) {
    const r=rgb[i]>>3, g=rgb[i+1]>>2, b=rgb[i+2]>>3;
    pixels.push((r<<11)|(g<<5)|b);
    rgb[i]=(r<<3)|(r>>2);
    rgb[i+1]=(g<<2)|(g>>4);
    rgb[i+2]=(b<<3)|(b>>2);
  }
  await sharp(rgb,{raw:{width,height,channels:3}}).png().toFile('docs/about.png');
  const packed=pack(pixels);
  console.log('About screen in flash:',2*packed.length,'bytes');
  const lines=[];
  for (let i=0;i<packed.length;i+=16)
    lines.push('    '+packed.slice(i,i+16).map(v=>'0x'+v.toString(16).padStart(4,'0')).join(',')+',');
  fs.writeFileSync('src/graphics/About.h',`// Generated by tools/about.js. Maker Tools QR target: ${destination}
#pragma once
#include <stdint.h>
#include <string.h>

namespace About {
inline constexpr uint16_t packed[] = {
${lines.join('\n')}
};

// Decode directly into the 480 x 272 frame on entry to the About page.
inline void draw(uint16_t* dst) {
    const uint16_t* src=packed;
    const uint16_t* end=packed+sizeof(packed)/sizeof(*packed);
    while (src<end) {
        const unsigned token=*src++, n=token&0x7fff;
        if (token&0x8000) {
            const uint16_t color=*src++;
            for (unsigned i=0;i<n;++i) *dst++=color;
        } else {
            memcpy(dst,src,n*sizeof(*src));
            dst+=n;
            src+=n;
        }
    }
}
} // namespace About
`);
}
build().catch(e=>{ console.error(e); process.exitCode=1; });
