// Native-size menu artwork for paint.js. CityIntro adds the moving layers.
module.exports = async function menus({ start, add, box, centered, label, button, bake }) {
  const mint = '65f6c7', pale = 'c6e0f4', navy = '10273f';
  function path(d, fill, stroke, width = 1, opacity = 1) {
    add(`<path d="${d}" fill="${fill ? '#' + fill : 'none'}" opacity="${opacity}"` +
        (stroke ? ` stroke="#${stroke}" stroke-width="${width}" stroke-linecap="round" stroke-linejoin="round"` : '') + '/>');
  }
  function dot(x, y, r, color, opacity = 1) {
    add(`<circle cx="${x}" cy="${y}" r="${r}" fill="#${color}" opacity="${opacity}"/>`);
  }
  function gradient(id, top, bottom) {
    add(`<defs><linearGradient id="${id}" x2="0" y2="1"><stop stop-color="#${top}"/>` +
        `<stop offset="1" stop-color="#${bottom}"/></linearGradient></defs>`);
  }
  function skyline(heights, floor, color) {
    const w = Math.ceil(216 / heights.length);
    heights.forEach((height, i) => {
      box(i * w, floor - height, w + 0.1, height, 0, color);
      if (i % 3 === 0) box(i * w + 2, floor - height - 3, w / 2, 4, 0, color);
    });
  }
  function tower(x, y, w, h, front, side, glass) {
    box(x, y, w, h, 0, front);
    box(x + w * 0.68, y, w * 0.32, h, 0, side);
    for (let a = x + 1.5; a < x + w * 0.65; a += 3)
      box(a, y + 2, 1.6, h - 2, 0, glass);
  }
  function water(top, dark, light) {
    box(0, top, 216, 112 - top, 0, dark);
    box(0, top, 216, 1.6, 0, light);
    for (let i = 0; i < 37; i++)
      box((i * 59) % 216, top + 3 + ((i * 11) % 13), 2 + i % 9, 1, 0.5, light, 0.57);
  }
  function trees(x0, y, count, shades) {
    for (let i = 0; i < count; ++i) {
      const x = x0 + 6 * i, r = 3.6 + (i % 3) * 0.65;
      dot(x, y - r / 2, r, shades[1]);
      dot(x - 1, y - r * 0.9, 0.77 * r, shades[i % shades.length]);
    }
  }
  function midtown() {
    gradient('eastSky', '009fed', 'b0f8ed');
    box(0, 0, 216, 100, 0, '@eastSky');
    dot(154, 31, 25, 'fffac5', 0.22);
    dot(154, 31, 19, 'ffec99');
    path('M-3 29H46Q43 24 36 25Q32 16 24 18Q17 18 15 24Q1 20-3 29M115 21H145Q142 17 137 18Q132 10 126 16Q119 15 115 21', 'ffffff', null, 1, 0.86);
    skyline([37, 35, 27, 44, 25, 42, 35, 21, 37, 17, 22, 34, 24, 41, 28, 48, 38, 24, 32, 29, 21, 44, 27, 36, 37, 24, 44], 84, '608fc4');
    tower(10, 45, 15, 38, 'b5f0ff', '1764a7', '3989ba');
    tower(32, 34, 21, 49, '72cde9', '1d579b', '3284c2');
    path('M32 34L44 28L53 34Z', '1d579b');
    // Stepped limestone crown and the radio mast on Fifth Avenue.
    path('M80 30V4', null, '254a79', 1.4);
    tower(77, 17, 6, 19, 'fdf1b3', '274880', 'f8c455');
    tower(74, 26, 12, 18, 'fff4cd', '2c5895', '718daa');
    tower(71, 34, 18, 50, 'f6dfa8', '2c5895', '45618d');
    tower(68, 46, 24, 38, 'ffeec6', '203f72', '3a649d');
    tower(102, 51, 18, 33, 'caefff', '20528d', '3387b3');
    tower(131, 44, 16, 40, 'def8ff', '20528d', '4385bb');
    path('M131 44Q132 34 139 27Q146 34 147 44L139 40Z', 'feffef');
    path('M139 28V20M134 40L139 36L144 40M136 35L139 32L142 35', null, '4d71a5', 1.3);
    tower(159, 55, 18, 29, 'edb688', '704b63', 'b85f52');
    tower(186, 32, 17, 52, '4aabdc', '204679', '29659e');
    skyline([17, 10, 18, 12, 9, 16, 21, 11, 12, 21, 15, 28, 18, 17, 15, 21, 31, 14], 85, '163967');
    for (let i = 0; i < 36; ++i) box(i * 6 + 1, 77 - (i * 7) % 5, 3, 4, 0, 'ffebbd', i % 4 ? 0.65 : 0.2);
    trees(1, 84, 37, ['69cc4c', '057d6a', '9dd942']);
    water(85, '007fc1', '62efed');
    // The foreground highway frames a yellow cab and its roof sign.
    box(0, 101, 216, 12, 0, '2c4461');
    box(0, 100, 216, 2, 0, 'a7d4db');
    for (let x = 4; x < 216; x += 19) box(x, 109, 10, 1, 0, 'edf8ff', 0.72);
    add('<g transform="translate(132 88)">');
    box(11, -1, 8, 4, 1, 'ffbd19', 1, '654422');
    path('M0 10L6 8L11 2H23L31 8L39 10L41 16H0Z', 'ffc611', 'b16d00');
    path('M7 9L12 3H16V9ZM18 3H22L29 9H18Z', '163d5f');
    box(0, 13, 40, 2, 1, 'ee8411');
    box(37, 10, 4, 2, 1, 'fffce0');
    for (const x of [8, 32]) {
      dot(x, 16, 3.9, '0c2036');
      dot(x, 16, 1.8, '9bbad0');
    }
    add('</g>');
  }
  function montreal() {
    gradient('royalSky', 'ff8263', 'ffe58f');
    box(0, 0, 216, 100, 0, '@royalSky');
    dot(48, 36, 28, 'ffe5a3', 0.3);
    dot(48, 36, 22, 'fff1b0');
    path('M0 46Q34 42 55 49Q73 51 99 39Q128 25 149 39Q176 49 216 44V79H0Z', 'b55c77');
    path('M122 35V19M117 24H127', null, '783e62', 2.2);
    path('M0 56Q21 48 40 54Q77 70 116 45Q152 30 185 58L216 41V78H0Z', '784876');
    skyline([21, 30, 15, 18, 13, 20, 25, 23, 14, 31, 24, 28, 35, 22, 17, 18, 23, 26, 20, 15, 14, 23], 82, '694269');
    tower(84, 35, 17, 44, 'ffbb82', '62365d', 'b14f51');
    tower(71, 46, 11, 33, 'ffa578', '773a56', 'c36559');
    // Olympic Stadium and the inclined tower.
    add('<g transform="translate(-38 0)">');
    path('M172 60L188 13L195 12L189 61Z', 'fff2d0');
    path('M185 59L195 12L198 15L191 62Z', 'c85955');
    path('M188 16L146 55M188 16L156 55M188 16L166 55', null, 'ffead3', 1.1);
    path('M133 64Q157 39 198 59L183 68H138Z', 'ffeecf');
    path('M144 61Q162 48 190 59L180 64Z', 'c45153');
    add('</g>');
    trees(0, 80, 37, ['eb4d30', '904042', 'ff982d']);
    water(81, '21699b', 'ffac75');
    // Cantilever bridge over the St. Lawrence, with the approach under repair.
    for (const x of [37, 158]) {
      box(x - 5, 77, 10, 21, 1, '173854');
      box(x - 5, 79, 3, 18, 1, '7087a2');
    }
    const truss = [[-5, 62], [37, 42], [80, 64], [115, 64], [158, 42], [202, 63], [222, 63]];
    for (let i = 1; i < truss.length; ++i) {
      const [x0, y0] = truss[i - 1], [x1, y1] = truss[i], n = Math.ceil((x1 - x0) / 12);
      for (let j = 0; j < n; ++j) {
        const x = x0 + (x1 - x0) * j / n, y = y0 + (y1 - y0) * j / n;
        path(`M${x} 74V${y}L${x + (x1 - x0) / n} 74`, null, '163854', 1.85);
      }
      path(`M${x0} ${y0}L${x1} ${y1}`, null, '183753', 3.4);
    }
    box(0, 73, 216, 6, 0, '102d49');
    box(0, 73, 216, 1.4, 0, '68a1ab');
    for (let x = 1; x < 216; x += 8) dot(x, 76, 0.8, 'ffba59');
    box(0, 102, 216, 12, 0, '2c4461');
    box(0, 101, 216, 2, 0, 'e7a797');
    add('<g transform="translate(15 0)">');
    for (const x of [38, 61]) {
      box(x - 2, 89, 4, 19, 1, '344162');
      dot(x, 88, 3.5, 'ff6600', 0.95);
      dot(x, 88, 1.9, 'ffeb42');
    }
    box(31, 92, 37, 9, 1.5, 'ff5511');
    for (let x = 32; x < 64; x += 9)
      path(`M${x} 101l4-9h4l-4 9Z`, 'fff4d9');
    for (let x of [21, 79]) {
      path(`M${x-5} 108l4-15h2l4 15Z`, 'ff6114');
      box(x-3, 100, 6, 3, 0, 'fff4d9');
      box(x-7, 107, 14, 2, 1, '162e48');
    }
    add('</g>');
  }

  function paris() {
    add('<defs><linearGradient id="dusk" x2="0" y2="1">' +
        '<stop stop-color="#4335ad"/><stop offset=".57" stop-color="#ef74ab"/>' +
        '<stop offset="1" stop-color="#ffd38c"/></linearGradient></defs>');
    box(0, 0, 142, 76, 0, '@dusk');
    for (const [x, y] of [[43, 10], [68, 18], [11, 36], [54, 29], [100, 14], [129, 11], [111, 29]]) {
      path(`M${x} ${y-2}v4m-1.4-2h2.8`, null, 'fff6e6', 1.2);
    }
    path('M29 9A13 13 0 1 0 42 26A13 13 0 0 1 29 9Z', 'fff6ce');
    path('M0 53Q23 46 52 52T93 56Q126 36 142 47V78H0Z', 'b45e94');
    // Slate mansard roofs and illuminated apartments along the Seine.
    for (let i = 0; i < 10; i++) {
      const x = i * 15, y = 54 + (i * 5) % 9;
      box(x, y, 15, 22, 0, i % 2 ? '83416e' : '613567');
      box(x + 10, y - 9, 2.5, 6, 0, '442852');
      path(`M${x} ${y}l2-6h11l2 6Z`, '442852');
      for (let j = 0; j < 3; j++)
        for (let k = 0; k < 3; k++)
          box(x + 2 + j*4, y + 2 + k*5, 2, 3, 0, (i+j+k)%3 ? 'ffcf85' : '432557');
    }
    // Lattice legs, arched opening and the two observation decks.
    const iron = '302353', light = 'ffd486';
    add('<g transform="translate(82 0)">');
    path('M0 6V17', null, iron, 1.6);
    box(-2.5, 12, 5, 5, 0.8, iron);
    path('M-2 16H2Q4 49 25 76H15Q0 50-15 76H-25Q-4 49-2 16Z', iron);
    path('M0 29L3 44H-3ZM-4 49H4L8 57H-8Z', 'ff9e97');
    for (const s of [-1,1]) {
      add(`<g transform="scale(${s} 1)">`);
      path('M1 17L5 42L5 47L11 56L11 60L20 73M5 49L10 49L7 52L12 52L9 55', null, light, 0.9);
      add('</g>');
    }
    for (const [y,w] of [[44,19],[57,32]]) {
      box(-w/2, y, w, 4, 0.7, iron);
      box(1-w/2, y+1, w-2, 1.1, 0, light);
    }
    dot(0, 6, 1.4, 'fff6ce');
    add('</g>');
    trees(0, 76, 25, ['bb426e', '3e2b62', '7e3d79']);
    water(76, '29397b', 'f395cd');
    for (const x of [3, 53, 103]) {
      path(`M${x} 90V75h50v15h-4c-4-15-38-15-42 0Z`, '1a2149');
      path(`M${x + 3} 89c4-15 40-15 44 0`, null, 'ffa367', 1);
    }
    box(0, 72, 142, 4, 0, '1a2149');
    box(0, 72, 142, 1.5, 0, light);
    for (let x = 4; x < 142; x += 25) {
      box(x - 0.7, 65, 1.4, 7, 0, '1a2149');
      dot(x, 65, 3.6, light, 0.26);
      dot(x, 65, 1.7, 'fff9b7');
    }
    box(0, 101, 142, 11, 0, '302e56');
    box(0, 100, 142, 2, 0, 'f6a5be');
    for (let x = 2; x < 142; x += 18) box(x, 108, 9, 1, 0, 'ffffff', 0.75);
    // French roundabout sign.
    box(33, 92, 3, 17, 0, 'adcad8');
    dot(34.5, 83, 16, 'ffffff');
    dot(34.5, 83, 14.4, '005fda');
    for (const angle of [0, 120, 240]) {
      add(`<g transform="translate(34.5 83) rotate(${angle})">`);
      path('M7-4Q4-10-3-7M-1-10L-4-7L0-5', null, 'ffffff', 2.1);
      add('</g>');
    }
  }

  start(480, 272);
  gradient('back', '112f4d', '040e1f');
  box(0, 0, 480, 272, 0, '@back');
  const road = 'M-20 -40L70 27Q115 61 125 109L164 293M500 -73L451 -30Q227 130 254 294';
  path(road, null, '2a5674', 50, 0.35);
  path(road, null, '0b213a', 46, 0.87);
  add(`<path d="${road}" fill="none" stroke="#477590" stroke-dasharray="10 9" stroke-width="2" opacity=".48"/>`);
  box(13, 22, 48, 24, 12, '041427', 1, '587a92');
  for (const [i, color] of ['ff4c40', 'ffb816', '00f392'].entries()) {
    dot(23 + 14 * i, 34, 6.5, color, 0.15);
    dot(23 + 14 * i, 34, 5, color);
    dot(22 + 14 * i, 32.5, 1.5, 'ffffff', 0.54);
  }
  add('<text x="68" y="44" font-family="Segoe UI,Arial,sans-serif" font-weight="800" font-size="26" letter-spacing="-1" fill="white">Traffic <tspan fill="#65f6c7">Jam</tspan></text>');
  // Title controls have a larger invisible hit area above the cards.
  function helpButton(x,y,w) {
    box(x, y, w, 37, 18.5, '143f54', 1, '5790a4');
    dot(x+16, y+18.5, 9, '80e7ff');
    centered(x+16, y+23.5, '?', 14, navy, 800);
    label(x+29, y+24, 'Help', 15, 'ffffff', 700);
  }
  helpButton(204,16,71);
  box(283, 16, 81, 37, 18.5, '163852', 1, '537993');
  path('M298 28L308 34.5L298 41Z', mint);
  label(315, 40, 'Intro', 16, 'ffffff', 700);
  box(375, 16, 89, 37, 18.5, mint);
  dot(393, 34.5, 9.1, navy);
  dot(393, 30.5, 1.25, mint);
  path('M393 34v5', null, mint, 2.3);
  label(407, 40, 'About', 16, navy, 700);

  const cards = [
    ['Midtown', 'NYC rush hour', midtown, 38, '50dffa'],
    ['Montréal', 'Bridge detour', montreal, 25, 'ffaf57'],
    ['Paris', 'Roundabout', paris, 0, 'ff9ecb'],
  ];
  add('<defs><clipPath id="card"><rect width="142" height="194" rx="15"/></clipPath></defs>');
  for (const [i, [name, challenge, draw, crop, accent]] of cards.entries()) {
    add(`<g transform="translate(${17 + i*152} 69)">`);
    box(0, 4, 142, 194, 15, '02091a', 0.46);
    add('<g clip-path="url(#card)">');
    box(0, 0, 142, 185, 0, '183650');
    add(`<g transform="translate(${-crop} 0)">`);
    draw();
    add('</g>');
    box(0, 112, 142, 2, 0, accent);
    box(0, 161, 142, 33, 0, '0c1c31');
    box(0, 161, 142, 1, 0, '36516c');
    add('</g>');
    box(0, 0, 142, 194, 15, 'none', 0.84, '6689a6', 1);
    label(10, 136, name, 19.5, 'ffffff', 750);
    label(11, 153, challenge, 13, pale, 500);
    label(32, 183, 'Best', 14, 'e6f3ff', 650);
    dot(117, 138, 15.5, mint);
    path('M111 138H123M118 133L123 138L118 143', null, navy, 2.6);
    add('</g>');
  }
  await bake('titleScreen', 480, 272);

  // Title records use a separate, larger set of numbers on a navy matte.
  start(104, 20);
  for (let i=0;i<10;++i) centered(5+i*10,16,String(i),16.5,mint,750);
  centered(102,16,',',15,mint,750);
  await bake('recordDigits',104,20);

  // Empty, bronze, silver and gold. The ribbons match the results screen.
  start(80,20);
  const medals = [
    ['8195ab','465f78'], ['ffb884','ae5f30'],
    ['ecf6ff','87a4c7'], ['ffe074','df8d17']
  ];
  for (const [i,[face,edge]] of medals.entries()) {
    add(`<g transform="translate(${i*20} 0)">`);
    path('M2 1H8L13 9H7Z',i ? '3e99da' : edge);
    path('M18 1H12L7 9H13Z',i ? '75c8ff' : face);
    dot(10,12.5,7.1,edge);
    dot(10,12,6.1,face);
    path('M10 7.4L11.5 10.4L15 10.9L12.4 13.2L13 16.5L10 14.9L7 16.5L7.6 13.2L5 10.9L8.5 10.4Z',edge);
    add('</g>');
  }
  await bake('recordMedals',80,20);

  // Center both panels, with a shared 352 px width and large touch targets.
  function panel(h) {
    start(352, h);
    box(1, 1, 350, h - 2, 19, '@hud', 1, '7297ac', 1.5);
  }
  panel(210);
  for (const x of [24, 33]) box(x, 21, 5, 19, 2, mint);
  label(49, 39, 'Paused', 23, 'ffffff', 700);
  helpButton(258,11,73);
  label(23, 61, 'Slide the volume bar left or right', 13, pale, 500);
  // The ten meter segments and level number are overlaid by Renderer.cpp.
  box(16, 70, 58, 36, 14, '2b4a66');
  path('M23 85H26L31 81V95L26 91H23Z', pale);
  path('M34 86L38 90M38 86L34 90', null, pale, 1.5);
  centered(55, 93, 'Off', 13);
  box(80, 70, 42, 36, 14, '2b4a66');
  path('M95 88H107', null, mint, 2.6);
  for (let i = 0; i < 10; ++i) box(129 + 12 * i, 80, 9, 16, 2, '395d78');
  box(288, 70, 46, 36, 14, '2b4a66');
  path('M305 88H317M311 82V94', null, mint, 2.6);
  label(24, 129, 'Score', 14, pale);
  label(190, 129, 'Best', 14, pale);
  box(175,114,1,19,0,'3c627b');
  button(16, 146, 96, 45, 'Cities');
  button(120, 146, 96, 45, 'Restart');
  button(228, 146, 108, 45, 'Resume', true);
  await bake('pausePanel', 352, 210);

  panel(230);
  label(22, 34, 'Round results', 22);
  box(19, 46, 314, 1, 0, '396480');
  for (const [i, pair] of [['Trips', 'Time'], ['Score', 'Flow'], ['Best', 'Worst wait (s)']].entries()) {
    centered(67 + 109 * i, 63, pair[0], 13, pale, 600);
    centered(67 + 109 * i, 104, pair[1], 13, pale, 600);
    if (i < 2) box(121 + 109 * i, 54, 1, 70, 0, '29516e');
  }
  box(20, 132, 312, 26, 12, '143c53');
  label(35, 150, 'On time', 13, '7affe0');
  centered(123, 150, '/', 13, pale);
  label(184, 150, 'Bonus', 13, '7affe0');
  button(16, 165, 153, 46, 'Cities');
  button(183, 165, 153, 46, 'Try again', true);
  await bake('endPanel', 352, 230);

  // Replace only the headline for a personal best.
  start(203, 31);
  box(0,0,203,31,8,'113d4a');
  path('M18 5L21 11L28 12L23 17L24 24L18 21L12 24L13 17L8 12L15 11Z','ffd052');
  label(36,23,'New best score!',20,mint,750);
  await bake('personalBest',203,31);

  start(112, 96);
  for (const [i, color] of ['ffa56e', 'd1edff', 'ffd052'].entries()) {
    add(`<g transform="translate(0 ${32 * i})">`);
    box(1, 1, 110, 30, 15, '223b52', 1, color);
    path('M20 7L23 13L30 14L25 19L26 25L20 22L14 25L15 19L10 14L17 13Z', color);
    centered(66, 21, ['Bronze', 'Silver', 'Gold'][i], 14, color, 700);
    add('</g>');
  }
  await bake('ratingBadges', 112, 96);
};
