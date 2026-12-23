// Les boulevards de Paris. All coordinates use the 480 × 272 game map.
module.exports = async function paris({
  start, add, box, bake, hud, shadow, tree, ln, cir, el, path, g, end, grad,
}) {
  start(480, 272);
  const cx = 240, cy = 150, radius = 56;
  const angle = Math.atan2(84, 132) * 180 / Math.PI;
  const branches = [];
  for (const side of [-1, 1]) {
    for (const dy of [-84, 0, 84]) {
      const x = cx + side * 132, y = cy + dy;
      const rot = Math.atan2(dy, side * 132) * 180 / Math.PI;
      // Continue tangent to the radial street and ease into a horizontal edge.
      const d = `M${x} ${y}C${x + side * 32} ${y + dy * 32 / 132} ` +
        `${x + side * 58} ${y + dy / 4} ${x + side * 120} ${y + dy / 4}`;
      branches.push({ x, y, rot, d, side, dy });
    }
  }

  add('<defs>');
  grad('plaza', 'fff0c8', 'ddb286');
  grad('facade', 'fff2cd', 'dea572');
  grad('iron', '7692ae', '2a3d5c');
  grad('zinc', '89b9ca', '2f5976');
  grad('copper', '77e2ce', '167e82');
  grad('treeRose', 'ffd1db', 'ee467a', true);
  grad('treeLime', 'fff16a', '66a222', true);
  grad('gardens', 'a7da52', '41a848');
  grad('dome', '99ffe5', '147781', true);
  grad('stone', 'fffce0', 'e8b271');
  grad('recess', '362940', '94644b');
  add('<linearGradient id="asphalt" gradientUnits="userSpaceOnUse" x1="30" y1="0" x2="330" y2="272">' +
      '<stop stop-color="#354660"/><stop offset="1" stop-color="#19263b"/></linearGradient>');
  add('</defs>');
  box(0, 0, 480, 272, 0, 'dfc098');

  // Slate mansards, chamfered corner roofs, dormers and street-front cafés.
  function house(x, y, w, roof, awning = null) {
    g(x, y);
    shadow(0, 3, w, 32, 2, 0.9);
    box(0, 4, w, 31, 2, '@facade', 1, '875441', 0.8);
    box(w - 3, 18, 3, 16, 0, '804431', 0.35);
    const count = Math.floor((w - 3) / 6);
    for (let i = 0; i < count; ++i) {
      const dx = 2.5 + (w - 5) * (i + 0.5) / count;
      box(dx - 1.7, 25, 3.4, 8, 1.3, '29374b', 1, 'fff5cc', 0.7);
      ln(dx - 0.8, 26, dx - 0.8, 29, '88e0ed', 0.85);
    }
    ln(0, 25, w - 1, 25, 'a27050', 2);
    ln(0, 24, w - 1, 24, 'fff4d2', 1.6);
    if (awning) {
      box(2, 32, w - 4, 6, 1, '422529', 0.36);
      const sw = (w - 4) / (count * 2 + 1);
      for (let j = 0; j < count * 2 + 1; ++j) {
        const dx = 2 + sw * j;
        box(dx, 29, sw, 7, 0.8, j % 2 ? 'fff1c9' : awning);
        ln(dx + 0.2, 34, dx + sw, 34, '724449', 0.7, 0.64);
      }
    }
    path(`M0 23L1 4L6 0H${w - 6}L${w - 1} 4L${w} 23Z`, roof, 'ffedbe', 1);
    box(3, 3, w - 6, 12, 1.3, roof, 1, '24384e', 1.1);
    ln(4, 3, w - 4, 3, 'd8fcff', 0.9);
    for (let k = 5; k < w - 3; k += 6) {
      ln(k, 4, k, 14, '073b57', 0.55, 0.49);
      ln(k + 0.8, 4, k + 0.8, 14, 'c1e5ec', 0.5, 0.6);
    }
    for (let k = 4; k <= w - 7; k += 8) {
      path(`M${k} 22v-4l2 -2l2 2v4Z`, 'fff3d0');
      box(k + 0.7, 18.3, 2.6, 3.3, 0.5, '1e3955');
    }
    for (const dx of [6, w - 9]) {
      box(dx, 7, 4.5, 5.5, 0.6, '142b40', 0.72);
      box(dx - 0.5, 5.2, 3.6, 3.8, 0.5, 'a45940', 1, 'ffcf98', 0.8);
    }
    end();
  }
  function parasol(x, y, color) {
    for (let a = 0; a < 360; a += 90) {
      g(x, y, a);
      box(-1.8, 5.7, 3.6, 2.5, 0.6, '754037');
      end();
    }
    cir(x + 2, y + 2.5, 6, '332a41', 0.35);
    cir(x, y, 5.8, color, 1, 'fff4d9', 0.65);
    for (let a = 0; a < 360; a += 90) {
      g(x, y, a);
      path('M0 0L-2 -5Q0 -6 2 -5Z', 'fff1d9');
      end();
    }
    cir(x, y, 1.3, 'ffdb65');
  }
  function pond(x, y, rx, ry) {
    el(x + 1.5, y + 2.6, rx, ry, '663f4a', 0.4);
    el(x, y, rx, ry, '@water', 1, 'fff4cb', 2.3);
    el(x, y, rx - 1.7, ry - 1.7, 'none', 0.68, '0861a0', 0.85);
    for (const k of [0.23, 0.45, 0.72]) el(x, y, rx * k, ry * k, 'none', 0.72, 'beffff', 0.9);
    cir(x + 0.7, y + 1, 3, '246b95');
    cir(x, y, 2.8, 'fffae4');
    cir(x, y, 1.6, '50deda');
  }

  for (const x of [-6, 126, 202, 288, 391]) {
    house(x, -12, 40, '@zinc');
    house(x + 41, -10, 36, '@iron');
  }
  // The café terraces face one another across the plaza.
  house(-5, 66, 42, '@iron', 'ec3e3b');
  house(38, 69, 34, '@zinc', '267ee2');
  house(405, 170, 43, '@zinc', 'ed433b');
  house(449, 170, 36, '@iron', 'ee902b');
  for (const [x, y] of [[6, 116], [23, 116], [49, 119], [427, 220], [446, 220], [465, 220]])
    parasol(x, y, x === 49 ? '2285eb' : 'ed4643');
  house(125, 20, 36, '@iron');
  house(162, 22, 33, '@zinc');
  house(288, 24, 33, '@iron');
  house(322, 18, 35, '@copper');
  house(125, 239, 39, '@zinc');
  house(165, 246, 31, '@iron');
  house(285, 245, 36, '@copper');
  house(322, 237, 34, '@iron');
  for (const [x, y, r, t] of [
    [82, 96, 7, 'A'], [80, 109, 7, 'B'], [80, 124, 7, 'Rose'], [66, 124, 6, 'B'],
    [397, 178, 7, 'Lime'], [398, 191, 6, 'B'], [398, 204, 7, 'Rose'], [412, 219, 6, 'A'],
    [481, 214, 7, 'B'], [478, 229, 6, 'A'], [35, 128, 4.8, 'Rose'], [18, 128, 4.3, 'B'],
  ]) tree(x, y, r, t);

  // Copper-roofed opera house and the small park opposite.
  house(401, 78, 76, '@iron');
  g(440, 93);
  shadow(-17, -23, 34, 44, 2);
  box(-17, -23, 34, 43, 2, '@stone', 1, 'fffce3', 1);
  box(-15, -19, 30, 29, 2, '@copper', 1, '915335');
  for (let dx = -12; dx <= 12; dx += 4) {
    box(dx - 1.2, 10, 2.4, 10, 0.3, '92664b');
    box(dx - 2, 9, 2.2, 10, 0.3, 'fff8c8');
  }
  cir(0, -3, 13, '125d72');
  cir(0, -5, 13, '@dome', 1, 'ffe0a2', 1.5);
  for (const r of [4, 9]) el(0, -5, r, 12.6, 'none', 0.8, 'fff7ac', 0.85);
  cir(0, -6, 3.8, 'ce8716');
  cir(0, -7.5, 3.2, 'ffe077', 1, 'ffffcf', 0.6);
  path('M-18 12L0 5L18 12Z', '@stone', 'a9603d', 0.8);
  ln(-16, 12, 16, 12, 'fff7e2', 1.4);
  end();
  box(-5, 168, 89, 72, 7, '@gardens', 1, 'fff2bf', 1);
  path('M-4 180L69 231M-5 228L77 178', 'none', 'ffe1af', 4.5);
  pond(36, 204, 22, 16);
  for (const [x, y] of [[395, 120], [410, 124], [464, 123], [479, 120], [398, 86], [396, 101], [470, 69],
    [4, 177], [18, 177], [47, 178], [61, 178], [76, 177], [69, 191],
    [3, 191], [5, 218], [19, 231], [32, 230], [46, 230], [76, 213]])
    tree(x, y, 6.8, ['A', 'B', 'Rose', 'C'][x % 4]);

  // Four triangular parterres tucked between the six radial avenues.
  for (const side of [-1, 1]) {
    for (const up of [-1, 1]) {
      add(`<g transform="translate(${cx} ${cy}) scale(${side} ${up})">`);
      path('M73 18L114 18L114 52L74 27Z', '@gardens', 'fff2c9', 1.4);
      path('M80 25L109 25L109 41Z', '258447', '146744', 0.9);
      ln(92, 28, 105, 34, 'ffdf44', 2.2);
      end();
      for (let i = 0; i < 3; ++i) {
        tree(cx + side * (82 + i * 13), cy + up * 23, 5.7, ['B', 'A', 'Rose'][i]);
      }
      tree(cx + side * 109, cy + up * 37, 5.6, 'A');
    }
  }

  // A clipped lawn frames the iron silhouette above the roundabout.
  path('M164 59L199 59L199 28H282V60H319L319 112H164Z', '@gardens', 'fff3ce', 1.6);
  box(219, 28, 42, 60, 10, '@plaza', 1, 'ffefba', 1.3);
  path('M186 100L220 68H260L294 100', 'none', 'ffe2aa', 5);
  for (const side of [-1, 1]) {
    for (let i = 0; i < 4; ++i) {
      const x = cx + side * (33 + i * 13);
      tree(x, 72, i === 3 ? 7 : 6.3, ['C', 'A', 'Rose', 'B'][i]);
    }
    tree(cx + side * 32, 45, 6.8, 'Rose');
    tree(cx + side * 32, 58, 6.4, 'B');
    tree(cx + side * 55, 86, 6.4, 'Lime');
    tree(cx + side * 44, 82, 5.6, 'C');
  }
  g(cx, 78);
  el(3, 0, 20, 3.3, '5d3946', 0.32);
  path('M-17 0Q-5 -12 -1.6 -34H1.6Q5 -12 17 0H9Q0 -15 -9 0Z' +
       'M-4 -12H4L0 -27Z', '44303a', 'fff1c5', 0.9);
  for (const side of [-1, 1]) {
    add(`<g transform="scale(${side} 1)">`);
    path('M1 -31Q5 -10 15 0L10 0Q4 -11 1 -31Z', '8b4b32');
    path('M1 -30L4 -18L3 -16L7 -13L5 -10L11 -8L8 -6L14 -3L11 -1',
      'none', 'ffbe60', 1);
    path('M10 0Q8 -7 0 -8', 'none', '492c2c', 1.5);
    end();
  }
  for (const [y, w] of [[-32, 5], [-18, 12], [-10, 20], [-8.7, 20]]) {
    box(-w / 2, y, w, 1.8, 0.5, '44252b');
    ln(-w / 2, y - 0.5, w / 2, y - 0.5, 'ffe49c', 0.7);
  }
  ln(0, -32, 0, -38, '6e3027', 1.5);
  end();

  // The Tuileries garden axis and a small glass pyramid.
  box(143, 190, 194, 46, 6, '@gardens', 1, 'ffefcd', 1.3);
  box(199, 207, 83, 72, 8, '@plaza', 1, 'ffefcd', 1.3);
  for (const side of [-1, 1]) {
    for (let i = 0; i < 4; ++i)
      tree(cx + side * (33 + i * 14), 224, 6.8, ['B', 'Rose', 'A', 'B'][i]);
    tree(cx + side * 54, 209, 6.8, 'B');
    tree(cx + side * 68, 209, 6, 'Lime');
    pond(cx + side * 34, 254, 8, 14);
  }
  g(cx, 254);
  path('M-22 0L4 -13L31 1L11 11Z', '2a4567', null, 1, 0.36);
  path('M-24 -3L0 -27L23 -3L0 7Z', '@glass', 'fff8d6', 1.3);
  path('M0 7V-27L23 -3Z', '1553a3', null, 1, 0.52);
  for (const direction of [-1, 1]) {
    add(`<g transform="scale(${direction} 1)">`);
    for (let j = 1; j <= 4; ++j) {
      ln(j * 4.6, 7 - 2 * j, j * 4.6, -27 + j * 4.8, 'effdff', 0.7);
      ln(0, 7 - j * 6.8, 23 - j * 4.6, -3 - j * 4.8, 'effdff', 0.8);
    }
    end();
  }
  path('M-10 -17L-3 -24L-9 2L-16 -1Z', 'ffffff', undefined, 1, 0.25);
  ln(0, -26, 0, 7, 'ffffff', 1.2);
  end();

  for (const [x, kind] of [[2, 'A'], [14, 'C'], [60, 'B'], [72, 'Lime'], [84, 'A'],
    [397, 'C'], [410, 'A'], [422, 'A'], [471, 'Rose']]) tree(x, 272, 6.2, kind);

  // Layer the road network from the pavement inwards so the curbs follow
  // the union of the streets. Flare the spoke mouths into the outer circle.
  for (const [extra, fill] of [[8, 'bd9574'], [6.8, 'f5d6aa'], [2.5, 'fff5ce'],
                               [1.4, '14253c'], [0, '@asphalt']]) {
    cir(cx, cy, radius, 'none', 1, fill, 22 + extra);
    for (const x of [108, 372]) ln(x, -10, x, 282, fill, 26 + extra);
    for (const { x, y, d, rot } of branches) {
      const a = rot * Math.PI / 180, dx = Math.cos(a), dy = Math.sin(a);
      // Coordinates stay in world space to keep the asphalt gradient continuous.
      const p = (r, s) => `${cx + dx * r - dy * s} ${cy + dy * r + dx * s}`;
      ln(cx + dx * 57, cy + dy * 57, x, y, fill, 26 + extra);
      path(d, 'none', fill, 26 + extra);
      path(`M${p(58, -18)}Q${p(66, -13)} ${p(77, -13)}L${p(77, 13)}Q${p(66, 13)} ${p(58, 18)}Z`,
        fill, extra ? fill : undefined, extra);
    }
  }
  for (const { x, y, d, rot, side, dy } of branches) {
    add(`<path d="${d}" stroke="#fce4a7" stroke-width=".9" opacity=".62" ` +
      `stroke-dasharray="0 29${' 5 6'.repeat(10)}" fill="none"/>`);
    g(cx, cy, rot);
    for (let i = 75; i + 4 < Math.hypot(x - cx, y - cy) - 27; i += 10)
      ln(i, 0, i + 4, 0, 'fce4a7', 0.9, 0.62);
    for (const offset of [-10, -6, -2])
      path(`M68 ${offset - 1.5}l3 1.5l-3 1.5Z`, 'fffbe5', undefined, 0, 0.87);
    end();
    for (let i = -54; i < -26; i += 10) ln(x, y + i, x, y + i + 4, 'fce4a7', 0.9, 0.62);
    if (y === 234) ln(x, 264, x, 268, 'fce4a7', 0.9, 0.62);
    for (const a of [90, -90, rot, rot + 180]) {
      // The outer crossings lie roughly one fifth along each Bézier.
      if (a === rot) g(x + side * 20, y + dy * 0.125, Math.atan2(dy * 0.156, side * 32) * 180 / Math.PI);
      else g(x + 22.9 * Math.cos(a * Math.PI / 180), y + 22.9 * Math.sin(a * Math.PI / 180), a);
      for (let k = -10; k <= 11; k += 3.5) box(-1.9, k - 1, 3.8, 1.9, 0.3, 'f4f9ff', 0.73);
      ln(3.6, -1.2, 3.6, -11.8, 'ffffff', 1.1, 0.7);
      end();
    }
  }
  for (const a of [angle / 2, -angle / 2, 180 - angle / 2, 180 + angle / 2, 65, 115, 245, 295]) {
    g(cx, cy, a);
    path('M53 -1L56 -5L59 -1H57V4H55V-1Z', 'fff0bd', undefined, 0, 0.73);
    end();
  }

  // The star-patterned island leaves a clear, high contrast rim for cars.
  g(cx, cy);
  cir(0, 0, 44.6, '132436');
  cir(0, 0, 43.4, '@plaza', 1, 'fffae1', 1.4);
  cir(0, 0, 40.5, 'none', 1, 'b58555', 0.8);
  for (let a = 0; a < 360; a += 45) {
    g(0, 0, a);
    path('M31 -9L38 -13Q43 0 38 13L31 9Q34 0 31 -9Z', '@gardens', 'fffadc', 1);
    path('M35 -6Q37 0 35 6', 'none', '26843f', 3);
    for (const dy of [-4, 0, 4]) cir(36, dy, 1.35, dy === 0 ? 'fff273' : 'ff4260');
    end();
  }
  cir(0, 0, 30.8, '@plaza', 1, 'fff7dd', 1.2);
  cir(0, 0, 28.8, 'none', 1, 'c48d60', 0.8);

  // Arc de Triomphe. A projecting stone cornice throws the frieze into
  // shadow. Side faces, recessed carvings and the flag frame the opening.
  path('M-21 19H17L25 -12L32 -6L29 16L12 28H-12Z', '5a3346', undefined, 1, 0.4);
  box(-24, 17, 46, 4.5, 1, 'ab765b', 1, 'fffadd', 0.8);
  box(-23, 16, 45, 3, 0.5, 'fce1ac');
  box(-21, -16, 42, 33, 0.7, '@recess');
  path('M19 -17L25 -21V13L19 17Z', 'a26747', '82573e', 0.7);
  path('M-20 17V-16H19V17H7V2A8 8 0 0 0 -9 2V17Z', '@stone', '885736', 0.85);
  path('M-10 14V2A9 9 0 0 1 8 2V14', 'none', 'fffbe6', 1.7);
  for (const x of [-15, 13]) {
    box(x - 4, -7, 8, 6, 0.3, 'b78961', 1, 'fff4c7', 0.8);
    path(`M${x - 2.5} -4l2 -1l2 2l1 -1`, 'none', 'f8d899', 1.4);
    box(x - 3.4, 0, 6.8, 12, 0.3, 'ca905d');
    path(`M${x - 2} 10l1 -5l-2 -2l2 -1l1 2l2 -2l1 1l-2 3l2 4Z`, 'ffecb3', '926749', 0.6);
    cir(x, 2, 1.6, 'fff6c1');
    box(x - 5.5, 12, 11, 4, 0.3, '@stone', 1, 'fff9de', 0.75);
    ln(x - 5, 13.5, x + 5, 13.5, 'a0653c', 0.7);
  }
  path('M-21 -17L-16 -22H25L19 -17Z', 'fffbe2', '8e5c43', 0.65);
  path('M19 -17L25 -22V-16L19 -11Z', 'b98c61', '9f704e', 0.55);
  box(-22, -18, 42, 7, 0.4, '@stone', 1, 'ac7950', 0.7);
  box(-21, -12, 40, 3, 0, '955633');
  for (let x = -19; x <= 18; x += 4) {
    box(x, -16.7, 2.8, 3.7, 0.3, 'dea763', 1, 'fffacc', 0.65);
    cir(x, -10.5, 0.85, 'ffce83');
  }
  ln(-22, -8.6, 20, -8.6, 'fff1be', 1.6);
  ln(-22, -18, 20, -18, 'fff9dd', 1.4);
  box(-6.1, -1.5, 10.2, 10.7, 0.6, 'fff6dd');
  box(-6.1, -1.5, 3.4, 10.7, 0, '246aff');
  box(0.7, -1.5, 3.4, 10.7, 0, 'f63240');
  ln(-7, -1.8, 5, -1.8, 'fdd991', 0.8);
  end();
  hud('Paris');
  await bake('paris', 480, 272);
};
