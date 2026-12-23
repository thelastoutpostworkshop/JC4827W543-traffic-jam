// Offline art generator. Run with Node.js and sharp from the repository root.
// All artwork is defined here in logical screen coordinates, supersampled 4x,
// then converted to native RGB565. The checked-in output builds without Node.
const fs = require('node:fs');
const sharp = require('sharp');
let state = 132;
const rand = () => {
    state = (Math.imul(state, 1664525) + 1013904223) >>> 0;
    return state / 4294967296;
  },
  pick = (a) => a[Math.floor(rand() * a.length)];
let svg = '<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1088" viewBox="0 0 480 272">';
const add = (a) => (svg += a),
  c = (a) => (a[0] === '@' ? 'url(#' + a.slice(1) + ')' : a === 'none' ? 'none' : '#' + a),
  g = (x, y, a = 0, s = 1) =>
    add('<g transform="translate(' + x + ' ' + y + ') rotate(' + a + ') scale(' + s + ')">'),
  end = () => add('</g>');
const attrs = (fill, opacity, stroke, sw) =>
  ' fill="' +
  c(fill) +
  '" opacity="' +
  opacity +
  '"' +
  (stroke
    ? ' stroke="' +
      c(stroke) +
      '" stroke-width="' +
      sw +
      '" stroke-linejoin="round" stroke-linecap="round"'
    : '');
const box = (x, y, w, h, r, f, o = 1, b, l = 1) =>
    add(
      '<rect x="' +
        x +
        '" y="' +
        y +
        '" width="' +
        w +
        '" height="' +
        h +
        '" rx="' +
        r +
        '"' +
        attrs(f, o, b, l) +
        '/>',
    ),
  el = (x, y, rx, ry, f, o = 1, b, l = 1) =>
    add(
      '<ellipse cx="' +
        x +
        '" cy="' +
        y +
        '" rx="' +
        rx +
        '" ry="' +
        ry +
        '"' +
        attrs(f, o, b, l) +
        '/>',
    ),
  cir = (x, y, r, f, o, b, l) => el(x, y, r, r, f, o, b, l),
  path = (d, f = 'none', b, l = 1, o = 1) => add('<path d="' + d + '"' + attrs(f, o, b, l) + '/>'),
  ln = (x, y, X, Y, b, w, o = 1) => path('M' + x + ' ' + y + 'L' + X + ' ' + Y, 'none', b, w, o);
function grad(id, a, b, s = false) {
  let t = s ? 'radialGradient' : 'linearGradient';
  add(
    '<' +
      t +
      ' id="' +
      id +
      '" ' +
      (s ? 'cx=".27" cy=".18" r=".85"' : 'x1=".25" y1="0" x2=".6" y2="1"') +
      '><stop stop-color="#' +
      a +
      '"/><stop offset="100%" stop-color="#' +
      b +
      '"/></' +
      t +
      '>',
  );
}
// Dark asphalt and saturated signals keep the active lanes distinct on the LCD.
add('<defs>');
for (const args of [
  ['road', '34455d', '17253a'],
  ['sea', '02babc', '0063a1'],
  ['glass', '7ddaff', '2b639c'],
  ['water', '47efeb', '018bc8'],
  ['park', '8bdb4b', '36a54e'],
  ['treeA', 'b8f446', '348020', true],
  ['treeB', '70df34', '03733e', true],
  ['treeC', '4cdb75', '036149', true],
  ['top', 'ffffff', 'b9ccde'],
  ['cream', 'ffe7b8', 'e3b777'],
  ['orange', 'ff9157', 'd54525'],
  ['cyan', '82dfe2', '5cafbe'],
  ['hud', '142842', '061321'],
  ['sun', 'fff2c0', 'fff7d9'],
  ['blue', '648ee1', '3567ce'],
  ['r', 'ff7443', 'ed202b'],
  ['y', 'ffde47', 'f18100'],
  ['w', 'ffffff', 'd9e1e7'],
  ['b', '61d5ff', '006bff'],
  ['m', '4efbd1', '00a58b'],
  ['v', 'be8cff', '743dff'],
])
  grad(...args);
add('</defs>');
const defs = svg.substring(svg.indexOf('<defs>'));
const navy = '10283e',
  white = 'ffffff',
  ink = '13314a';
const xs = [77, 218, 359],
  ys = [66, 150, 234];
box(-20, -20, 540, 340, 0, '@road');
const ranges = [
  [-64, 77],
  [77, 218],
  [218, 359],
  [359, 500],
];
for (const [a, b] of ranges)
  for (const y of ys) {
    for (let x = a + 28; x < b - 25; x += 11) ln(x, y, x + 5, y, 'fff9dc', 0.8, 0.54);
  }
for (const x of xs)
  for (const y of [-18, ...ys]) {
    for (let j = y + 27; j < y + 61; j += 10) ln(x, j, x, j + 4, 'fff9dc', 0.8, 0.54);
  }
function sidewalk(x, y, w, h) {
  box(x - 2, y - 2, w + 4, h + 4, 10, '182536', 0.43);
  box(x - 1, y - 1, w + 2, h + 2, 9, '849092');
  box(x, y, w, h, 8, 'd3ccb7', 1, 'fff5df', 0.9);
  box(x + 3.7, y + 3.7, w - 7.4, h - 7.4, 5.4, 'b8ae97');
}
for (const [l, r] of ranges) for (const t of [-18, ...ys]) sidewalk(l + 15, t + 15, r - l - 30, 54);
for (const x of xs)
  for (const y of ys)
    for (let a = 0; a < 360; a += 90) {
      g(x, y, a);
      for (let j = -10; j < 12; j += 3.5) box(j - 1, 16, 1.9, 4, 0.3, 'ebf6ff', 0.75);
      ln(1.6, 22, 11.8, 22, white, 1, 0.66);
      end();
    }
function shadow(x, y, w, h, r, s = 1) {
  for (let j = 1; j <= 5; j++)
    box(x + j * 0.8 * s, y + j * 1.1 * s, w + 0.7, h + 0.7, r, '1c324c', 0.09);
  box(x + 0.8, y + 1.5, w, h, r, '112d4b', 0.2);
}
function tree(x, y, r = 6, t = pick(['A', 'A', 'B', 'C'])) {
  el(x + 2.6, y + 4.5, r * 1.02, r * 0.87, '163a40', 0.2);
  el(x + 1.6, y + 3, r * 0.99, r * 0.95, '154438', 0.25);
  cir(x + 0.3, y + 1, r, '205e46');
  cir(x, y, r, '@tree' + t);
  el(x - r * 0.33, y - r * 0.54, r * 0.4, r * 0.2, 'f1ffb7', 0.2);
}
function panel(x, y, w, h) {
  box(x + 0.5, y + 1.1, w, h, 0.7, '385676', 0.49);
  box(x, y, w, h, 0.7, '205794', 1, 'e3f6fb', 0.45);
  for (let x1 = x + w / 3; x1 < x + w - 0.9; x1 += w / 3) ln(x1, y, x1, y + h, 'c6dde3', 0.4);
  ln(x, y + h * 0.5, x + w, y + h * 0.5, 'b5d9ea', 0.4);
  path(
    'M' + x + ' ' + y + 'h' + w + 'l-' + w * 0.5 + ' ' + h + 'h-' + w * 0.5 + 'z',
    white,
    undefined,
    0,
    0.15,
  );
}
function hvac(x, y, w, h) {
  box(x + 1.2, y + 1.7, w, h, 1, '33536a', 0.4);
  box(x, y, w, h, 1, 'e1e4de', 1, white, 0.5);
  cir(x + w / 2, y + h / 2, Math.min(w, h) * 0.36, '899fa9');
  cir(x + w / 2, y + h / 2, Math.min(w, h) * 0.21, '677f8d');
}
function building(x, y, w, h, style = 'top', kind = 0, n = 7, r = 3.3) {
  shadow(x, y, w, h + n, r, 1.4);
  box(x, y + 2, w, h + n - 2, r, '264872');
  box(x, y + 1, w - 1, h + n - 2, r, '507d94');
  for (let k = 0; k < n - 1; k += 3.4) {
    box(x + 1, y + h + k - 1, w - 2, 1.8, 0.5, '17345a');
    for (let j = x + 3; j < x + w - 3; j += 5.3) box(j, y + h + k - 1, 1.2, 1.8, 0, 'b4d3d5');
  }
  box(x, y + 0.9, w, h, r, '8e9f9d');
  box(x, y, w, h, r, '@' + style, 1, 'fff9eb', 1.05);
  box(x + 2.1, y + 2.1, w - 4.2, h - 4.2, Math.max(1, r - 1.6), 'none', 0.29, '7e8583', 0.7);
  if (kind === 0) {
    hvac(x + 5, y + 5, 6, 6);
    hvac(x + 5, y + 12.2, 6, 6);
    if (w > 26) panel(x + w - 16, y + h - 12, 11, 7);
  }
  if (kind === 1) {
    panel(x + 5, y + 5, w - 10, h - 10);
  }
  if (kind === 2) {
    box(x + 4, y + 4, w - 8, h - 8, 3, '@park');
    for (let a = 0; a < 3; a++) tree(x + w - 9 - a * 6, y + 8, 3.3, 'B');
    box(x + 7, y + h - 10, w - 15, 4, 1.7, 'fbf3cd');
  }
  if (kind === 3) {
    box(x + 4, y + 4, w - 8, h - 8, 4, '@water', 1, white, 1.5);
    ln(x + 8, y + 7, x + w - 9, y + 7, 'b2f9ea', 1);
    ln(x + 6, y + 9, x + 6, y + h - 8, 'fff3dc', 1.3);
  }
  if (kind === 4) {
    box(x + 5, y + 4, w - 10, h - 8, 1.8, '@glass');
    for (let j = x + 10; j < x + w - 6; j += 6) ln(j, y + 4, j, y + h - 4, 'daf1eb', 0.65);
    ln(x + 5, y + h / 2, x + w - 5, y + h / 2, 'daf1eb', 0.65);
  }
}
function park(x, y) {
  g(x, y);
  box(0, 0, 103, 46, 6, '@park');
  path('M1 18Q17 31 42 21T102 27', 'none', 'f9e5b6', 5);
  path('M21 2Q47 19 26 45M67 1Q51 21 79 45', 'none', 'f6e6c6', 4);
  cir(52, 22, 17, 'f4e9c4');
  cir(52, 23, 13, '799d93');
  cir(52, 22, 13, '@water', 1, 'ffffef', 1.5);
  cir(52, 22, 9, 'none', 0.67, 'd4ffff', 0.8);
  cir(52, 22, 6, 'none', 0.55, white, 1);
  el(53, 23, 3.8, 3, '308ba6', 0.6);
  cir(52, 21, 3.8, 'fffce7');
  cir(52, 20, 2.4, '9ce8f1');
  cir(51, 19, 1.5, white);
  for (let [x, y] of [
    [11, 34],
    [73, 13],
    [81, 31],
    [20, 11],
  ]) {
    box(x, y + 1, 7, 2.3, 0.5, '916c3b');
    box(x, y, 7, 1.9, 0.5, 'e9a654');
  }
  for (let [x, y, r] of [
    [7, 10, 5],
    [15, 7, 6],
    [6, 33, 5],
    [19, 36, 4],
    [35, 9, 5],
    [91, 8, 7],
    [81, 7, 4],
    [95, 17, 4],
    [92, 37, 6],
    [70, 35, 5],
    [34, 37, 4],
  ])
    tree(x, y, r);
  end();
}
for (let x of [-64, 77, 218, 359]) {
  for (const y of [6, 254]) {
    building(x + 21, y, 38, 30, pick(['top', 'cream', 'orange']), pick([0, 1, 2, 4]));
    building(x + 64, y + 1, 29, 30, 'top', 0);
    building(x + 95, y, 24, 29, 'cream', pick([0, 4]));
    for (let i of [24, 57, 87, 111]) tree(x + i, y === 6 ? 41 : 256, 4 + rand() * 2);
  }
}
building(-13, 87, 37, 32, 'top', 4);
building(29, 88, 27, 32, 'orange', 0);
tree(18, 122);
tree(55, 123);
tree(27, 94, 5, 'B');
building(99, 87, 40, 31, 'top', 4, 8);
building(145, 87, 46, 19, 'cream', 1, 4);
box(143, 116, 48, 12, 3, '67ab42');
tree(149, 121, 5);
tree(157, 122, 4);
tree(171, 121, 5);
for (const x of [180, 188]) {
  cir(x + 1, 123, 3.6, '597779', 0.45);
  cir(x, 121, 3.6, 'f77d56', 1, 'fffbdf', 0.7);
  cir(x, 121, 1, 'ffce94');
}
tree(102, 124, 5);
tree(134, 123, 6);
tree(195, 93, 5);
park(237, 85);
box(-10, 169, 65, 45, 6, '@park');
building(-12, 173, 54, 25, 'top', 3, 6, 6);
tree(46, 199, 6);
tree(53, 210, 5);
tree(26, 206, 5);
tree(48, 176, 5);
box(96, 169, 103, 46, 6, '@park');
function tennis(x, y) {
  shadow(x, y, 59, 35, 3, 0.55);
  box(x, y, 59, 35, 3, '047b70');
  box(x + 4, y + 4, 51, 27, 1, '117bbb', 1, 'fffceb', 0.9);
  for (let dy of [7, 28]) ln(x + 4, y + dy, x + 55, y + dy, white, 0.65);
  for (let dx of [14, 45]) ln(x + dx, y + 7, x + dx, y + 28, white, 0.65);
  ln(x + 14, y + 17.5, x + 45, y + 17.5, white, 0.65);
  ln(x + 30, y + 2, x + 30, y + 33, '1f5c72', 1.8);
  ln(x + 29, y + 2, x + 29, y + 33, white, 1.2);
}
tennis(101, 174);
path('M168 170V214M168 193H198', 'none', 'f7e1b4', 4);
for (let x of [176, 190]) for (let y of [177, 204]) tree(x, y, 6);
tree(188, 184, 4);
tree(163, 199, 4.2);
building(240, 172, 28, 31, 'orange', 0, 7);
building(272, 172, 33, 33, 'top', 2, 5);
building(309, 170, 27, 32, 'top', 4, 8);
tree(240, 198, 5, 'B');
tree(269, 206, 6);
tree(310, 207, 4.5);
tree(337, 179, 6);

box(378, -8, 121, 310, 0, '@sea');
box(375, -8, 10, 294, 0, '1c677a', 0.4);
box(373, -8, 7, 294, 0, 'eae2cf');
ln(379, 0, 379, 272, white, 0.8, 0.9);
for (let n = 0; n < 100; n++) {
  let x = 382 + rand() * 105,
    y = rand() * 272;
  ln(x, y, x + rand() * 8, y + 0.1, 'b5f3fa', rand() * 0.9, rand() * 0.4);
}
for (let y of [0, 85, 168, 250]) {
  box(378, y, 32, 51, 5, 'd0af8e');
  box(377, y - 1, 31, 50, 4, 'f1e1c2');
  box(381, y + 2, 23, 44, 3, '5bbd50');
  for (let j = 0; j < 3; j++) tree(395, y + 8 + j * 15, 6.8, j === 1 ? 'B' : 'A');
}
for (let y of ys) {
  shadow(374, y - 16, 122, 33, 0, 1.1);
  box(374, y - 16, 125, 32, 0, 'e8dac1');
  box(370, y - 13.5, 124, 27, 0, '@road');
  for (let j = y - 16; j <= y + 16; j += 32) {
    ln(382, j, 485, j, '74939b', 2.1);
    ln(382, j - 1, 485, j - 1, 'ffffed', 1.6);
    for (let i = 392; i < 480; i += 13) box(i, j - 2, 3, 4, 0.3, 'b4b7a8');
  }
  for (let i = 386; i < 480; i += 11) ln(i, y, i + 5, y, 'fff6de', 0.85, 0.65);
}
function boat(x, y, a, s = 1) {
  g(x, y, a, s);
  path('M-2 4Q-3 21 -10 31L0 20L9 30Q4 15 3 4Z', 'e7ffff', undefined, 0, 0.33);
  path('M0 -13Q8 -6 5 10H-4Q-7 -8 0 -13Z', '17537a', undefined, 0, 0.5);
  path('M0 -15Q6 -10 4 8Q0 10 -4 8Q-6 -10 0 -15Z', 'fcfbf1');
  box(-3, -7, 6, 12, 2, '35719b');
  box(-2.9, -4, 5.8, 8, 1, 'e2e8db');
  box(-3, 5, 6, 2, 0.4, 'edad70');
  end();
}
// The ferry and its wake move behind the bridge decks in Renderer.cpp.
function car(x, y, d, t) {
  g(x, y, d);
  if (t === 'bus' || t === 'van') {
    // Short city shuttles and parcel trucks fit the 19 px traffic spacing.
    const bus = t === 'bus';
    const paint = bus ? '1edbc9' : 'ff8643';
    box(-8.4, -3.5, 17.5, 9, 1.9, '020c1b', 0.58);
    box(-8.5, -4.2, 17, 8.4, 1.35, paint, 1, navy, 0.55);
    box(4.1, -3.5, 2.7, 7, 0.8, '112738');
    box(4.6, -3, 1.6, 3.2, 0.5, '6083a8');
    if (bus) {
      for (const y of [-3.3, 2.05])
        for (let i=0; i<4; ++i) box(i*2.9-7.4,y,2.15,1.3,0.2,'142b41');
      box(-7.3,-1.6,10.6,3.2,0.65,'e5f8f3');
      for (const x of [-6.4,-1.2]) box(x,-1.15,2.8,2.3,0.4,'83a8b1');
    } else {
      box(-8,-3.6,10.9,7.2,0.65,'fff8eb');
      box(-7.8,2.1,10.3,1.15,0.1,'d5d4cd');
      path('M-5 -1.7H-1L1 0L-1 1.7H-5L-3 0Z',paint);
    }
    for (const y of [-2.1,2.1]) {
      box(7,y-0.8,0.95,1.6,0.3,'fff6cf');
      box(-8,y-0.8,1,1.6,0.3,'ee3042');
    }
    end();
    return;
  }
  box(-7.4, -3.2, 16, 8.7, 2.5, '020c1b', 0.44);
  box(-7.8, -3.5, 15.8, 8, 2.3, '172634', 0.57);
  box(-7.6, -4, 15, 7.8, 2.4, '@' + t, 1, navy, 0.45);
  box(-4.8, -3.15, 9.8, 6, 1.7, '1d384a');
  path('M2 -3L4 -2.6L4.3 1L2.5 -0.2Z', '87b4cc', undefined, 0, 0.7);
  box(-3.4, -2.68, 5.8, 5.1, 1.05, '@' + t);
  ln(-5.5, -3.3, 5.1, -3.3, white, 0.55, 0.4);
  if (t === 'y') {
    for (const y of [-3.55, 2.75])
      for (let i=0; i<4; ++i) box(-4+i*2, y, 1, 0.85, 0.05, '2f2c1c');
    box(-1.5, -1.8, 1.9, 3.4, 0.6, 'b27d19');
    box(-1.6, -2, 1.6, 3.1, 0.5, 'fff7ca');
  }
  for (let s of [-1, 1]) {
    box(6.1, s * 2.1 - 0.8, 0.9, 1.5, 0.35, 'fff6cf');
    box(-7, s * 2.2 - 0.74, 0.8, 1.4, 0.33, 'ff574d');
  }
  end();
}

// Local +X points toward the hood. With screen Y increasing downward,
// the driver's left is -Y before rotating both atlases by the same angle.
function indicator(x, y, heading, side) {
  g(x, y, heading);
  for (const lampX of [6.6, -6.65]) {
    cir(lampX, side * 2.85, 1.48, 'ffab00');
    cir(lampX, side * 2.85, 0.88, 'fff9a2');
  }
  end();
}

function brakeLights(x, y, heading) {
  g(x, y, heading);
  for (const side of [-1, 1]) {
    cir(-6.8, side * 2.45, 1.48, 'ff0718');
    cir(-6.8, side * 2.45, 0.68, 'ff9385');
  }
  end();
}

const mint = '00ff87',
  coral = 'ff372b';
function signal(x, y, v) {
  g(x, y, v & 1 ? 90 : 0);
  for (let a of [0, 90, 180, 270]) {
    g(0, 0, a);
    const color = a % 180 === 0 || v === 4 ? coral : v >= 2 ? 'ffb500' : mint;
    for (let i = 1; i < 6; i++) ln(-6, -11.9, 6, -11.9, color, i * 1.75, 0.052);
    ln(-6.8, -12, 6.8, -12, '0c1827', 5.8);
    ln(-6.4, -12.5, 6.4, -12.5, '050f25', 5.1);
    ln(-6.3, -12.6, 6.3, -12.6, color, 3.55);
    ln(-6.3, -13.1, 6.3, -13.1, white, 0.55, 0.24);
    if (a % 180 !== 0 && v !== 4) {
      path('M-2.7 -4L0 -6.8L2.7 -4', 'none', color, 4.4, 0.14);
      path('M-2.7 -4L0 -6.8L2.7 -4', 'none', color, 1.95);
    } else if (v !== 4) {
      for (const x of [-4.5, 0, 4.5]) cir(x, -12.5, 0.9, 'fff1dd', 0.52);
    }
    end();
  }
  end();
}

function label(x, y, t, size, color = 'ffffff', weight = 650) {
  add(
    '<text x="' +
      x +
      '" y="' +
      y +
      '" font-size="' +
      size +
      '" font-family="Segoe UI,Arial,sans-serif" font-weight="' +
      weight +
      '" fill="#' +
      color +
      '">' +
      t +
      '</text>',
  );
}
function chip(x, y, w, h, r) {
  shadow(x, y, w, h, r, 0.55);
  box(x, y, w, h, r, '@hud', 0.975, white, 0.45);
}
function hud(name) {
  chip(7, 6, 126, 29, 14.5);
  g(24, 20);
  path('M0 8Q-7 1 -7 -2A7 7 0 1 1 7 -2Q7 1 0 8Z', '5ff5c9');
  cir(0, -2, 2.8, ink);
  end();
  label(38, 25.3, name, 15, white, 700);
  chip(155, 6, 276, 29, 14.5);
  g(173, 20.5);
  cir(0, 0, 6.9, 'none', 1, '9cd8ff', 1.5);
  path('M0 -4V0L3 2', 'none', '9cd8ff', 1.6);
  end();

  for (let x of [237, 323]) ln(x, 14, x, 27, 'a9bad1', 0.7, 0.42);
  g(260, 20);
  path('M-9 3V0L-6 -1L-3 -5H3L6 -1L9 0V3Z', 'ffcc68', 'ffcc68', 1.5);
  for (let x of [-5, 5]) cir(x, 3, 2.1, 'ffcf71', 1, navy, 1);
  end();

  g(341, 20.4);
  path('M-5 3L-2 -1L1 1L6 -4', 'none', '52f5bb', 2);
  end();
  label(399, 24.4, 'flow', 11.2, 'bcd3da', 500);
  chip(443, 6, 30, 29, 14.5);
  ln(455, 16, 455, 25, white, 2.8);
  ln(461, 16, 461, 25, white, 2.8);
}
hud('Midtown');

const background = svg;
function start(w, h) {
  svg =
    '<svg xmlns="http://www.w3.org/2000/svg" width="' +
    w * 4 +
    '" height="' +
    h * 4 +
    '" viewBox="0 0 ' +
    w +
    ' ' +
    h +
    '">' +
    defs;
}
let output = '// Generated by tools/paint.js. Zero denotes transparency.\n';
async function bake(name, w, h, matte = 0x0c1c31) {
  const data = await sharp(Buffer.from(svg + '</svg>'))
    .resize(w, h)
    .ensureAlpha()
    .raw()
    .toBuffer();
  output += 'alignas(4) static const uint16_t ' + name + '[] = {\n';
  let pixels = [];
  for (let i = 0; i < data.length; i += 4) {
    let a = data[i + 3] / 255;
    let [r, g, b] = [0, 1, 2].map((j) =>
      Math.round(data[i + j] * a + ((matte >> (16 - 8 * j)) & 255) * (1 - a)),
    );
    let v = a < 0.22 ? 0 : ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
    pixels.push(v.toString());
    if (pixels.length === 24) {
      output += pixels.join(',') + ',\n';
      pixels = [];
    }
  }
  output += pixels.join(',') + '\n};\n';
}
function centered(x, y, t, size, color = 'ffffff', weight = 650) {
  add(
    '<text text-anchor="middle" x="' +
      x +
      '" y="' +
      y +
      '" font-size="' +
      size +
      '" font-family="Segoe UI,Arial,sans-serif" font-weight="' +
      weight +
      '" fill="#' +
      color +
      '">' +
      t +
      '</text>',
  );
}
function button(x, y, w, h, t, primary = false) {
  box(x, y, w, h, h / 2, primary ? '68f2c6' : '244562');
  centered(x + w / 2, y + h / 2 + 4.7, t, 14, primary ? '14354a' : white, 700);
}
(async () => {
  svg = background;
  await bake('city', 480, 272);
  await require('./montreal')({start,add,box,bake,hud,shadow,tree,ln,cir,el,path,g,end,grad});
  await require('./paris')({start,add,box,bake,hud,shadow,tree,ln,cir,el,path,g,end,grad});
  await require('./paris-signals')({start,add,bake,g,end,path,cir,ln});
  const headings = 32;
  start(18, 44);
  boat(9, 14, 0, 0.91);
  await bake('ferry', 18, 44, 0x1687a9);
  const paints = ['w', 'b', 'y', 'r', 'm', 'v', 'bus', 'van'];
  start(20 * paints.length, 20 * headings);
  for (let i = 0; i < headings; i++)
    paints.forEach((paint, j) => car(j * 20 + 10, i * 20 + 10, (360 * i) / headings, paint));
  await bake('cars', 20 * paints.length, 20 * headings, 0x273549);
  start(40, 20 * headings);
  for (let i = 0; i < headings; i++) {
    indicator(10, i * 20 + 10, (360 * i) / headings, -1);
    indicator(30, i * 20 + 10, (360 * i) / headings, 1);
  }
  await bake('indicators', 40, 20 * headings, 0xd37e00);
  start(20, 20 * headings);
  for (let i = 0; i < headings; i++)
    brakeLights(10, i * 20 + 10, (360 * i) / headings);
  await bake('brakes', 20, 20 * headings, 0xac0018);
  start(5 * 30, 30);
  for (let i = 0; i < 5; i++) signal(i * 30 + 15, 15, i);
  await bake('signals', 150, 30, 0x273549);
  start(13 * 9, 36);
  for (let j = 0; j < 2; j++)
    for (let i = 0; i < 13; i++)
      centered(
        i * 9 + 4.5,
        14 + j * 18,
        '0123456789:%-'[i],
        i === 11 ? 10 : 13.7,
        j ? '69ffd2' : white,
        700,
      );
  await bake('digits', 117, 36);
  start(226, 32);
  chip(1, 1, 224, 29, 14.5);
  centered(113, 20, 'Tap a junction to start', 14, '79ffd6');
  await bake('hint', 226, 32);
  start(200, 32);
  box(0, 0, 200, 32, 16, 'c5211d');
  label(15, 21, 'Gridlock in', 14);
  label(132, 21, 'seconds', 14);
  await bake('warning', 200, 32);
  start(200, 32);
  box(0, 0, 200, 32, 16, 'b0390e');
  label(12, 21, 'Overload in', 14);
  label(132, 21, 'seconds', 14);
  await bake('overload', 200, 32);
  start(26, 20);
  box(1, 1, 24, 18, 8, '12233b', 1, 'ffc457', 1.8);
  await bake('backlog', 26, 20);
  await require('./response')({start,box,label,bake,ln,cir,el,path,g,end});
  await require('./menus')({start,add,box,centered,label,button,bake});
  fs.mkdirSync('src/graphics', { recursive: true });
  fs.writeFileSync('src/graphics/Art.h', output);
})().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
