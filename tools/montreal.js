// A Montréal-inspired autumn waterfront. The two bridge work sites start
// beyond the last zebra crossing, outside the turn paths at x = 359.
module.exports = async function montreal({
  start, add, box, bake, hud, shadow, tree, ln, cir, el, path, g, end, grad,
}) {
  start(480, 272);
  add('<defs>');
  grad('river', '239eb8', '094588');
  grad('stone', 'f7dcad', 'be886b');
  grad('slate', '4e7794', '303b58');
  grad('copper', '71d7b4', '137670');
  grad('treeGold', 'ffed66', 'e67410', true);
  grad('treeRed', 'ffad35', 'b72b27', true);
  grad('dome', 'b1fbff', '18769d', true);
  grad('lawn', 'a3ce63', '408c55');
  // Clip the same city-wide gradient onto each deck so the pavement
  // remains continuous through the riverside intersections.
  add('<clipPath id="works"><rect width="38" height="27" x="-1" y="-13.5"/></clipPath>');
  add('<clipPath id="span"><rect width="107" height="27" x="373" y="136.5"/></clipPath>');
  add('</defs>');

  // Shared lane pitch and stop bars. Keep the pavement as dark as Midtown.
  const rows = [66, 150, 234];
  const columns = [77, 218, 359];
  box(0, 0, 480, 272, 0, '@road');
  for (const x of [-64, ...columns]) {
    for (const y of [-18, ...rows]) {
      for (let i = 27; i < 61; i += 10) ln(x, y + i, x, y + i + 4, 'ffcd72', 0.85, 0.72);
      for (let i = 27; i < 115; i += 11) ln(x + i, y, x + i + 5, y, 'ffcd72', 0.85, 0.72);
      if (x >= 359) continue;
      box(x + 13, y + 13, 115, 58, 10, '112034', 0.65);
      box(x + 15, y + 15, 111, 54, 8, 'd5bfa9', 1, 'fff0da', 1);
      box(x + 18.5, y + 18.5, 104, 47, 5.5, 'b49780');
    }
  }
  for (const x of columns) {
    for (const y of rows) {
      for (let angle = 0; angle < 360; angle += 90) {
        g(x, y, angle);
        for (let j = -10; j <= 11; j += 3.5) box(j - 1, 16, 1.9, 4, 0.3, 'ebf6ff', 0.75);
        ln(1.6, 22, 11.8, 22, 'ffffff', 1, 0.66);
        end();
      }
    }
  }

  // Skylights, copper mansards, and dormer windows in the old town.
  function house(x, y, w, roof, wall) {
    g(x, y);
    shadow(0, 1, w, 33, 2, 0.8);
    box(0, 3, w, 31, 1.7, wall, 1, '633e43', 0.7);
    box(0, 25, w, 2.5, 0, '583241', 0.4);
    for (let dx = 3; dx < w - 3; dx += 6) {
      box(dx, 27, 3.1, 5.2, 1, '243755', 1, 'ffdaae', 0.6);
      ln(dx + 0.6, 28, dx + 0.6, 29.3, '97c7e0', 0.75);
    }
    box(-0.8, 0, w + 1.6, 25, 1.7, roof, 1, 'feedc2', 0.8);
    box(2, 3, w - 4, 15, 1, '082643', 0.35);
    box(2, 2, w - 4, 14, 1.3, roof, 1, 'f7ead1', 0.55);
    ln(3, 4, w - 3, 4, 'd2e9ff', 0.6, 0.62);
    for (let i = 4; i <= w - 6; i += 8) {
      box(i, 18, 4.4, 5.3, 0.8, 'fff4de');
      box(i + 0.7, 19, 3, 3, 0.3, '234665');
      ln(i + 1, 18, i + 3.5, 18, 'ffffff', 1.2);
    }
    box(6, 7, 4, 5, 1, '794c46');
    box(5, 6, 4, 4, 0.7, '8c5341', 1, 'fbd3ad', 0.85);
    end();
  }
  const roofs = ['@copper', '@slate', '@orange', '@slate'];
  const walls = ['@stone', 'bb624b', 'edb16a', 'ecd0b9'];
  for (const x of [-64, 77, 218]) {
    for (const y of [6, 254]) {
      for (let i = 0; i < 4; ++i) {
        const k = (i + x + 64 + y) % 4;
        house(x + 22 + i * 25, y, 23, roofs[k], walls[k]);
        tree(x + 25 + i * 25, y === 6 ? 42 : 256, 5, ['Gold', 'Red', 'B', 'Gold'][k]);
      }
    }
  }
  house(-8, 87, 32, '@slate', 'cb6949');
  house(27, 87, 29, '@copper', '@stone');
  for (let i = 0; i < 4; ++i) house(99 + i * 25, 172, 23, roofs[i], walls[i]);
  for (const [x, y] of [[28, 121], [53, 124], [103, 207], [183, 209], [194, 175]]) {
    tree(x, y, 5.8, 'Red');
    tree(x - 10, y + 1, 4.6, 'Gold');
  }

  // Bonsecours Market and its central dome.
  house(105, 88, 85, '@slate', '@stone');
  shadow(135, 89, 25, 38, 2);
  box(135, 88, 25, 39, 2, '@stone', 1, 'fff4e3');
  for (let i = 138; i <= 156; i += 4) box(i, 116, 2, 10, 0.5, 'fff3d3');
  box(134, 88, 27, 27, 1.7, '@copper', 1, 'fcdfb3', 0.85);
  cir(148, 103, 12, '15536c');
  cir(147.5, 100, 12, '@dome', 1, 'fff7dc', 1.2);
  el(147.5, 100, 6.8, 12, 'none', 0.85, 'fff5cd', 0.75);
  ln(136, 100, 159, 100, 'fff5cd', 0.8);
  cir(147.5, 99, 3.8, 'c27631', 1, 'fff7dd');
  cir(147, 98, 2.3, 'ffe49e');
  for (const x of [102, 192]) {
    tree(x, 120, 6.6, 'Gold');
    tree(x + 1, 128, 4, 'B');
    tree(x, 96, 5.5, 'Red');
  }

  // The Biosphère's geodesic shell in a wooded park.
  box(237, 85, 103, 46, 5, '@lawn');
  path('M237 108H340M264 86Q282 104 264 130M306 85Q298 102 317 130', 'none', 'ffdcab', 4.2);
  cir(291, 111, 21, '133446', 0.4);
  cir(289, 108, 21.5, 'ffeecc');
  g(288, 105);
  cir(0, 0, 20, '@dome', 1, 'fbffff', 1.6);
  for (let i = 0; i < 3; ++i) {
    g(0, 0, i * 60);
    for (const dy of [-14, -7, 0, 7, 14]) {
      const dx = Math.sqrt(400 - dy * dy);
      path(`M${-dx} ${dy} Q0 ${dy * 1.52} ${dx} ${dy}`, 'none', 'f0ffff', 0.85, 0.85);
    }
    end();
  }
  el(-7, -11, 6, 2.9, 'ffffff', 0.38);
  end();
  for (const [x, y, r, colour] of [
    [245, 99, 6, 'Red'], [255, 94, 7, 'Gold'], [245, 121, 5, 'B'],
    [259, 122, 6, 'Red'], [325, 94, 7, 'Red'], [333, 101, 5, 'Gold'],
    [318, 116, 4, 'B'], [330, 120, 6, 'Gold'],
  ]) tree(x, y, r, colour);

  // Outdoor rink at the foot of the old town.
  box(237, 169, 103, 46, 5, '@lawn');
  for (let i = 0; i < 3; ++i) {
    tree(330, 178 + 14 * i, 6, ['Gold', 'B', 'Red'][i]);
    tree(246, 178 + 14 * i, 6, ['Red', 'Gold', 'B'][i]);
  }
  shadow(256, 173, 64, 37, 9);
  box(256, 173, 64, 37, 9, 'd6f8ff', 1, '265080', 1.8);
  box(257, 174, 62, 35, 8, 'none', 1, 'ffffff', 1.2);
  for (const x of [277, 299]) ln(x, 175, x, 208, '377fba', 1.1);
  ln(288, 175, 288, 208, 'df5454', 1.1);
  cir(288, 191.5, 5.5, 'none', 1, '4990d4', 0.9);
  for (const x of [268, 308]) {
    for (const y of [183, 200]) {
      cir(x, y, 4.3, 'none', 1, 'e47676', 0.75);
      cir(x, y, 1, 'c34040');
    }
  }
  for (const x of [260, 314]) box(x, 188, 2, 7, 0.6, 'ef6849');

  box(-6, 169, 63, 46, 5, '@lawn');
  path('M0 178Q27 170 45 193Q37 201 54 213M26 182L13 214', 'none', 'ffdfbb', 5);
  for (const [x, y, r, colour] of [
    [6, 195, 8, 'Gold'], [21, 197, 6, 'Red'], [38, 178, 7, 'Red'],
    [49, 181, 5, 'B'], [36, 207, 7, 'Gold'], [5, 208, 5, 'B'],
  ]) tree(x, y, r, colour);

  // Leave the open river at x >= 424 clear for the animated boats.
  box(374, 0, 106, 272, 0, '@river');
  for (let i = 0; i < 135; ++i) {
    const x = 384 + (i * 43) % 96;
    const y = (i * 61 + i * i) % 273;
    ln(x, y, x + 2 + (i % 9), y + 0.4, 'abf7ff', 0.8, 0.15 + (i % 8) / 40);
  }
  box(375, 0, 18, 272, 0, '003855', 0.4);
  box(374, 0, 13, 272, 0, 'daae86');
  for (let y = 0; y < 272; y += 4) ln(374, y, 387, y, '875246', 0.75, 0.5);
  box(385, 0, 2, 272, 0, 'fbeed6');
  for (const y of [42, 93, 107, 120, 180, 193, 206, 260]) {
    tree(381, y, 5.8, ['Gold', 'Red', 'B'][y % 3]);
  }

  // Short, visibly unfinished decks with striped barricades on both lanes.
  for (const y of [66, 234]) {
    g(374, y);
    shadow(2, -16, 36, 32, 0);
    box(0, -16, 37, 32, 1, 'd1b08c');
    add('<g clip-path="url(#works)">');
    box(-374, -y, 480, 272, 0, '@road');
    end();
    for (const j of [-14, 14]) ln(8, j, 36, j, 'fae5c7', 1.1);
    box(21, -13, 7, 26, 1, '102133');
    box(22, -12, 5, 24, 0.5, 'fffcf3');
    for (const j of [-12, -6, 0, 6]) {
      path(`M22 ${j + 3}l5 -3v3l-5 3Z`, 'ff5f00');
    }
    for (const j of [-10, 0, 10]) {
      cir(24.5, j, 2.1, '653923');
      cir(24.5, j, 1.5, 'ffd52b');
      cir(24.3, j - 0.4, 0.7, 'ffffd8');
    }
    for (const j of [-8, 0, 8]) {
      box(12, j - 2.5, 5, 5, 0.9, 'ff6412');
      cir(14.5, j, 1.5, 'ffffff');
      cir(14.5, j, 0.8, 'ff6306');
    }
    for (const j of [-9, 9]) {
      box(31, j - 4, 8, 8, 1, '705550', 1, 'ffbe54', 0.8);
      ln(32, j - 3, 38, j + 3, 'efaf62', 0.8);
      ln(32, j + 3, 38, j - 3, 'efaf62', 0.8);
    }
    end();
  }
  // Centre span. Keep all structural detail outside both traffic lanes.
  shadow(374, 134, 110, 32, 0);
  box(374, 134, 110, 32, 0, 'f9d8ae');
  add('<g clip-path="url(#span)">');
  box(0, 0, 480, 272, 0, '@road');
  end();
  for (let j = -10; j <= 11; j += 3.5) box(375, 149 + j, 4, 1.9, 0.3, 'ebf6ff', 0.75);
  ln(381, 138.2, 381, 148.4, 'ffffff', 1, 0.66);
  for (let x = 386; x < 480; x += 11) ln(x, 150, x + 5, 150, 'ffcd72', 0.9, 0.8);
  for (const dir of [-1, 1]) {
    add(`<g transform="translate(0 150) scale(1 ${dir})">`);
    box(382, 15, 108, 3, 0, 'bd4433');
    ln(382, 14.4, 482, 14.4, 'fff7de', 1.5);
    for (const x of [419, 469]) {
      box(x - 5, 17, 10, 7, 0.8, '325068');
      for (let dx = -24; dx <= 24; dx += 8) {
        if (!dx) continue;
        ln(x, 36 - (24 - Math.abs(dx)) / 2, x + dx, 17, '163d57', 2.2, 0.45);
        ln(x, 37 - (24 - Math.abs(dx)) / 2, x + dx, 16.7, 'f9fcfa', 1.1);
      }
      box(x - 2.5, 15, 5, 24, 0.6, '@orange', 1, '903e36', 0.6);
      ln(x - 1.5, 16, x - 1.5, 38, 'ffd29f', 0.8);
      box(x - 2.1, 36, 4.2, 2.3, 0, 'fff5cd');
    }
    end();
  }
  hud('Montréal');
  await bake('montreal', 480, 272);
};
