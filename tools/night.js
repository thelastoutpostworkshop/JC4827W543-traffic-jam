// Night lighting for the RGB565 maps. Run after tools/paint.js.
// One indexed image per district keeps all three night maps in 339 KB of
// flash. Rows 0..37 come from the HUD and are never replaced by this pass.
const fs = require('node:fs');
const sharp = require('sharp');
const art = fs.readFileSync('src/graphics/Art.h', 'utf8');
const width = 480, height = 272, top = 38;
const warm = [255, 148, 45], gold = [255, 196, 87];
const blue = [57, 161, 255], aqua = [44, 239, 255], pink = [255, 57, 96];

function unpack(p) {
  return [Math.round((p >> 11) * 255 / 31), Math.round((p >> 5 & 63) * 255 / 63),
    Math.round((p & 31) * 255 / 31)];
}

function illuminate(name) {
  const header = 'uint16_t ' + name + '[] = {';
  const start = art.indexOf(header);
  if (start < 0) throw new Error('Missing map ' + name);
  const pixels = art.slice(start + header.length, art.indexOf('};', start)).match(/\d+/g);
  if (pixels.length !== width * height) throw new Error('Unexpected dimensions for ' + name);
  const image = new Float32Array(width * height * 3);
  const day = Buffer.from(pixels.flatMap(p => unpack(Number(p))));
  let seed = 4827543;
  function rand() {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
    return seed / 4294967296;
  }
  // Keep the original shading, curb lines and roof details under moonlight.
  for (let i = width * top * 3; i < day.length; i += 3) {
    const r = day[i], g = day[i + 1], b = day[i + 2];
    const leaf = Math.max(0, g - b);
    image[i] = 2 + r * 0.26 - leaf * 0.14 + Math.max(0, r - g) * 0.3;
    image[i + 1] = g * 0.36 + b * 0.018 + 3 + leaf * 0.035;
    image[i + 2] = 14 + g * 0.12 + b * 0.49 + leaf * 0.16;
    // A brighter shoulder for retroreflective paint and lane markings.
    const gray = Math.max(r,g,b) - Math.min(r,g,b);
    if (gray < 34 && g > 76 && g < 219) {
      const sheen = 17 * (1-gray/34) * Math.min(1, (g-76)/48, (219-g)/32);
      image[i] += sheen;
      image[i + 1] += sheen;
      image[i + 2] += sheen;
    }
  }

  // Accumulate light in a float buffer before clamping, quantizing and
  // converting to the panel's bit depth. Sample at LCD pixel centers.
  function area(cx, cy, rx, ry, visit) {
    const left = Math.max(0, Math.floor(cx - rx)), right = Math.min(width, Math.ceil(cx + rx));
    const bottom = Math.min(height, Math.ceil(cy + ry));
    for (let y = Math.max(top, Math.floor(cy - ry)); y < bottom; ++y)
      for (let x = left; x < right; ++x)
        visit(3 * (width * y + x), x + 0.5 - cx, y + 0.5 - cy);
  }
  function add(i, color, strength) {
    for (let c = 0; c < 3; ++c) image[i+c] += strength * color[c];
  }
  function glow(x, y, rx, ry, color, intensity) {
    area(x, y, 2*rx, 2*ry, (i, dx, dy) => {
      const d = (dx/rx)**2 + (dy/ry)**2;
      if (d < 4) add(i, color, intensity * Math.exp(-1.5*d));
    });
  }
  function pin(x, y, color, gain = 1) {
    glow(x, y, 8, 7, color, 0.22*gain);
    glow(x, y, 3.4, 3.4, color, 0.45*gain);
    glow(x, y, 1.4, 1.4, color, 1.6*gain);
  }
  function lamp(x, y, dx, dy, color = gold) {
    glow(x + dx, y + dy, dx ? 12 : 17, dx ? 17 : 12, color, 0.26);
    pin(x, y, color);
  }
  function windowLight(x, y, w, h) {
    if (rand() < 0.24) return;
    const color = rand() < 0.13 ? aqua : (rand() < 0.5 ? gold : warm);
    const intensity = 0.56 + 0.45*rand();
    glow(x, y, w*1.7, h*1.65, color, 0.19*intensity);
    area(x, y, w/2 + 0.5, h/2 + 0.5, (i, dx, dy) => {
      const cover = d => Math.max(0, Math.min(1, d + 0.5));
      add(i, color, cover(w/2 - Math.abs(dx)) * cover(h/2 - Math.abs(dy)) * intensity);
    });
  }
  function reflection(x, y, length, color) {
    glow(x, y + length*0.33, 5, Math.abs(length)*0.55, color, 0.15);
    for (let k = 2; k < Math.abs(length); k += 1 + rand()*2) {
      const f = 1 - k/Math.abs(length);
      glow(x + (rand() - 0.5)*6, y + k*Math.sign(length), 1 + 4*rand(), 0.8,
        color, f*(0.35 + 0.65*rand()));
    }
  }
  function fountain(x, y, rx, ry) {
    glow(x, y, rx*1.6, ry*1.6, blue, 0.3);
    area(x, y, rx, ry, (i, dx, dy) => {
      if ((dx/rx)**2 + (dy/ry)**2 > 1) return;
      add(i, aqua, 0.12 + day[i]/340);
    });
    pin(x, y, aqua, 0.65);
  }
  function grid() {
    for (const y of [66, 150, 234]) {
      for (const x of [28, 119, 260]) lamp(x, y-15, 0, 6);
      for (const x of [7, 176, 317]) lamp(x, y+15, 0, -6);
    }
    for (const x of [77, 218, 359]) {
      lamp(x+15, 104, -6, 0, blue);
      lamp(x-15, 195, 6, 0, blue);
    }
  }

  function midtown() {
    grid();
    // Window strips below the roof edges and glass-walled offices.
    for (const [x, y, w] of [[-13,119,37], [29,120,27], [99,118,40],
      [145,106,46], [-12,198,54], [240,203,28], [272,205,33], [309,202,27]]) {
      for (let a = x+3; a < x+w-4; a += 5.3) {
        windowLight(a+2.9, y+1.2, 3.2, 1.9);
        if (w !== 46) windowLight(a+2.9, y+4.2, 3.2, 1.6);
      }
    }
    for (const x of [5,18,44,98,111,125,145,158,184,239,252,265,287,306,329])
      windowLight(x, 39.5, 5.2, 2.5);
    for (const [x, y, count] of [[-6,97,4],[106,97,5],[316,180,3]]) {
      for (let i = 0; i < count; ++i) {
        windowLight(x+i*6, y, 4.5, 7);
        windowLight(x+i*6, y+11, 4.5, 8);
      }
    }
    // The riverside park, tennis floodlights and rooftop pool.
    fountain(289,107,14,14);
    for (const [x, y] of [[251,109],[312,109],[180,121],[188,121],[168,193]])
      pin(x, y, warm, 0.85);
    glow(15, 186, 28, 11, aqua, 0.38);
    glow(130, 191, 36, 24, blue, 0.28);
    for (const x of [103, 158]) for (const y of [175, 208]) pin(x, y, aqua);
    for (const y of [93,123,176,206]) lamp(406, y, -6, 0);
    for (const y of [66,150,234]) {
      for (const side of [-1,1]) {
        const h = y + side*16;
        for (let x = 393.5; x < 480; x += 13) {
          const color = x < 410 ? gold : blue;
          pin(x, h, color);
          if (x > 410) reflection(x, h + side*2, side*(13 + 9*rand()), color);
        }
      }
    }
  }

  function montreal() {
    grid();
    for (const [x,y,w] of [[-8,87,32],[27,87,29],[105,88,85],
      [99,172,23],[124,172,23],[149,172,23],[174,172,23]]) {
      for (let k = 4; k <= w-6; k += 8)
        if (w !== 85 || k < 24 || k > 55) windowLight(x+k+2.2, y+20.5, 2.8, 3.1);
      for (let k = 3; k < w-3; k += 6)
        if (w !== 85 || k < 26 || k > 55) windowLight(x+k+1.5, y+29.5, 2.8, 4.8);
    }
    // Copper cupola and the Biosphère's backlit geodesic skeleton.
    glow(148,119,20,9,gold,0.42);
    for (const x of [136,159]) pin(x,125,warm,0.8);
    glow(148,100,17,16,aqua,0.29);
    pin(147.5,98.5,gold);
    glow(288,105,33,30,blue,0.27);
    area(288,105,21,21,(i,dx,dy) => {
      if (dx*dx+dy*dy <= 441) add(i,aqua,0.78*(day[i]/255)**2);
    });
    for (const x of [266,310]) pin(x,110,aqua,0.85);
    for (const y of [175,208]) for (const x of [258,318]) pin(x,y,blue);
    glow(288,191,38,24,blue,0.21);
    for (const [x,y] of [[14,177],[26,189],[42,201]]) pin(x,y,gold,0.85);
    for (const y of [49,86,128,172,213,254]) lamp(386,y,-5,0);
    for (const y of [66,234]) {
      for (const dy of [-10,0,10]) pin(398.5,y+dy,warm,0.85);
      reflection(411,y+12,20,warm);
    }
    for (const side of [-1,1]) {
      for (const x of [419,469]) {
        const y = 150 + side*37;
        for (let k = -24; k <= 24; k += 8) pin(x+k,150+17*side,aqua,0.55);
        glow(x,150+side*25,4,14,warm,0.64);
        pin(x,y,pink);
        reflection(x,y+side*3,side*49,side>0 ? pink : warm);
        reflection(x+10,y+side*2,side*30,blue);
      }
      reflection(444,150+19*side,side*59,aqua);
      glow(444,150+15*side,40,4,blue,0.42);
    }
  }

  function paris() {
    for (const [x,y,w,cafe] of [[-5,66,42,true],[38,69,34,true],[405,170,43,true],
      [449,170,36,true],[125,20,36],[162,22,33],[288,24,33],[322,18,35],
      [125,239,39],[165,246,31],[285,245,36],[322,237,34],[401,78,76]]) {
      for (let k = 4; k <= w-7; k += 8)
        if (w !== 76 || k < 19 || k > 55) windowLight(x+k+2, y+20, 2.6, 3.4);
      const n = Math.floor((w-3)/6);
      for (let j = 0; j < n; ++j) {
        const u = 2.5+(w-5)*(j+0.5)/n;
        if (w !== 76 || u < 19 || u > 56) windowLight(x+u, y+(cafe ? 27 : 29), 3, cafe ? 3 : 6.2);
      }
      if (cafe) glow(x+w/2,y+35,w/1.55,11,warm,0.31);
    }
    for (const [x,y] of [[6,116],[23,116],[49,119],[427,220],[446,220],[465,220]])
      pin(x,y,gold,0.83);
    glow(440,88,17,16,aqua,0.44);
    glow(440,106,22,9,gold,0.52);
    pin(440,85,gold,0.8);
    fountain(36,204,22,16);
    for (const x of [206,274]) fountain(x,254,8,14);

    // Project the light back up the stonework from the foot of each pier.
    glow(240,150,39,39,warm,0.18);
    area(240,150,25,22,(i,dx,dy) => {
      const stone = day[i] / 255;
      if (dy > -1 && dy < 9 && dx > -7 && dx < 4) {
        for (let c = 0; c < 3; ++c) image[i+c] = day[i+c] * 0.92;
      } else {
        const flood = dy < -8 ? 0.58 : 0.38+0.41*Math.exp(-((Math.abs(dx)-14)**2)/25);
        add(i,gold,stone**2*flood);
      }
    });
    for (const x of [225,253]) pin(x,167,warm);
    for (let n = 0; n < 8; ++n) {
      const a = n * Math.PI/4;
      pin(240+36*Math.cos(a),150+36*Math.sin(a),gold,0.76);
    }
    // Tower lattice, golden observation decks and the Louvre pyramid.
    glow(240,65,18,24,warm,0.23);
    for (const x of [220, 260]) pin(x,76,gold,0.7);
    for (let y = 40; y <= 77; ++y) {
      const half = y < 46 ? 0 : 1+13*((y-46)/32)**2;
      for (const side of [-1,1]) glow(240+side*half,y,1.65,1.1,gold,0.52);
    }
    for (const [y,w] of [[46,3],[60,6],[68,10]]) glow(240,y,w,1.4,gold,0.94);
    pin(240,40,pink,0.9);
    glow(240,250,32,20,blue,0.32);
    area(240,249,24,23,(i,dx,dy) => {
      if (Math.abs(dx) < dy+23 && dy < 12-Math.abs(dx)*0.41) add(i,aqua,0.8*(day[i]/255)**2);
    });
    pin(240,228,aqua,0.78);
    for (const side of [-1,1]) {
      const x = 240+side*132;
      for (const y of [107,192]) lamp(x-side*15,y,side*7,0,blue);
      for (const dir of [-1,1]) {
        lamp(240+side*45,150+dir*15,0,-dir*6);
        lamp(240+side*95,150+dir*15,0,-dir*6);
        lamp(240+side*81,150+dir*69,0,-dir*7);
        lamp(240+side*189,150+dir*86,0,dir*6);
        lamp(240+side*27,150+dir*63,0,-dir*6);
      }
      lamp(240+side*195,135,0,6);
      lamp(240+side*225,165,0,-6);
    }
  }
  ({city:midtown, montreal, paris})[name]();
  const rgb = Buffer.from(Uint8ClampedArray.from(image));
  day.copy(rgb,0,0,3*width*top);
  return rgb;
}

// Quantize each map independently so the palettes can favor its own
// materials. Reconstruct the native preview from the exact stored words.
async function indexMap(name, index) {
  const buffer = illuminate(name);
  const raw = {width, height:height-top, channels:3};
  const png = await sharp(buffer.subarray(width*top*3), {raw})
    .png({palette:true, colours:256, dither:0.38, effort:8}).toBuffer();
  const rgb = await sharp(png).removeAlpha().raw().toBuffer();
  const colors = new Map(), pixels = [];
  for (let i = 0; i < rgb.length; i += 3) {
    const word = ((rgb[i] >> 3) << 11) | ((rgb[i+1] >> 2) << 5) | (rgb[i+2] >> 3);
    if (!colors.has(word)) colors.set(word, colors.size);
    pixels.push(colors.get(word));
  }
  if (colors.size > 256 || pixels.length !== width*(height-top)) throw new Error(name);
  const palette = Array.from(colors.keys());
  if (process.argv.includes('--preview')) {
    const decoded = palette.map(unpack);
    buffer.set(pixels.flatMap(p => decoded[p]), width*top*3);
    await sharp(buffer,{raw:{width,height,channels:3}}).png().toFile('night'+index+'.png');
  }
  return {palette,pixels};
}

function array(maps,key) {
  return maps.map(m => {
    const lines = [];
    for (let i = 0; i < m[key].length; i += 32) lines.push(m[key].slice(i,i+32).join(','));
    return '{\n'+lines.join(',\n')+'\n}';
  }).join(',\n');
}

(async () => {
  const maps = [];
  for (const name of ['city','montreal','paris']) maps.push(await indexMap(name,maps.length));
  fs.writeFileSync('src/graphics/Night.h',
    '// Generated by tools/night.js from the three city maps in Art.h.\n' +
    'alignas(4) static const uint16_t nightPalette[3][256] = {\n' + array(maps,'palette') + '\n};\n' +
    'alignas(4) static const uint8_t nightPixels[3][480*234] = {\n' + array(maps,'pixels') + '\n};\n');
})().catch(error => { console.error(error); process.exitCode = 1; });
