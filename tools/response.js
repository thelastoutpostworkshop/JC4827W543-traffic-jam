// Emergency sprites share the 20 px vehicle grid and clockwise heading index.
// The beacon mask is independent so every class can use both strobe phases.
module.exports = async function response({ start, box, label, bake, ln, cir, el, path, g, end }) {
  const ink = '081b32', white = 'ffffff', red = 'ff1938', blue = '009aff';
  const matte = 0x273549;

  function shell(length, width, radius, color) {
    const x = -length / 2, y = -width / 2;
    box(x + 0.4, y + 0.9, length, width + 0.15, radius, '030d1a', 0.64);
    box(x, y, length, width, radius, color, 1, ink, 0.6);
    ln(x + 1.9, y + 0.65, -x - 2, y + 0.65, white, 0.55, 0.75);
  }

  function ambulance() {
    shell(16.6, 8.9, 1.5, '@w');
    // A box module, white cab and turquoise reflective side stripe.
    box(-8, -4.3, 10.7, 8.6, 0.7, white);
    for (const y of [-3.82, 3.82]) ln(-7.5, y, 2, y, '00bfaf', 1.05);
    box(-4, -3, 2.1, 6, 0.25, 'f01134');
    box(-5.95, -1.1, 6, 2.2, 0.25, 'f01134');
    box(6.1, -1.8, 1.7, 3.6, 0.35, '10bfb8');
  }

  function fireEngine() {
    shell(17.3, 9, 1.2, '@r');
    box(-8, -3, 9.8, 6, 0.4, 'b30722');
    for (const y of [-2, 2]) ln(-7.2, y, 1.1, y, 'fffbe5', 1.15);
    for (let x = -6.5; x <= 1; x += 2.6) ln(x, -1.7, x, 1.7, 'e9f2fa', 0.85);
    for (const y of [-3.6, 3.6]) ln(-6.8, y, 1.4, y, 'ffbe20', 0.85);
    box(6.4, -1.6, 1.2, 3.2, 0.2, '722533');
  }

  function police() {
    shell(16.1, 8.5, 2.4, '@b');
    box(-5.9, -4, 9.5, 8, 1.2, white);
    box(-5.9, -3, 2.7, 6, 0.8, ink);
    path('M-2.8 -1.7L-0.6 -2.3L1.2 -1.7V0Q1.1 1.4 -0.7 2.4Q-2.7 1.4 -2.8 0Z', '1154b4');
    cir(-0.8, -0.25, 0.95, 'ffe187');
    for (const y of [-3.53, 3.53]) ln(-4, y, 2.3, y, '2cbaff', 0.8);
  }

  function vehicle(draw) {
    draw();
    box(3.6, -3.55, 2.6, 7.1, 0.9, ink);
    path('M4 -3L5.7 -2.8L5.7 0.5L4 -1Z', '5994be');
    for (const side of [-1, 1]) {
      cir(7, 2.5 * side, 0.8, 'fff6b9');
      box(-7.8, side * 2.45 - 0.9, 1.1, 1.8, 0.35, red);
    }
    // All three cabs share this light bar location.
    box(1.1, -3.95, 2.6, 7.9, 0.65, ink);
    box(1.45, -3.55, 1.9, 3.25, 0.4, 'dc1033');
    box(1.45, 0.3, 1.9, 3.25, 0.4, '155deb');
  }

  function beacon(side) {
    const color = side < 0 ? 'ff0629' : '009aff';
    const y = side * 2.35;
    // Keep the saturated edge of the flare visible against dark asphalt.
    el(2.4, side * 4.9, 3.55, 3.35, color, 0.28);
    el(2.4, side * 4, 2.7, 2.7, color, 0.55);
    ln(2.4, y, 2.4, side * 7.3, color, 1.15);
    ln(-1, side * 4.55, 5.8, side * 4.55, color, 1.2);
    box(0.9, y - 2.05, 3, 4.1, 0.7, color);
    box(1.6, y - 1.35, 1.6, 2.7, 0.5, white);
  }

  start(60, 640);
  for (let i = 0; i < 32; i++) {
    [ambulance, fireEngine, police].forEach((type, j) => {
      g(j * 20 + 10, i * 20 + 10, i * 11.25);
      vehicle(type);
      end();
    });
  }
  await bake('responders', 60, 640, matte);

  start(40, 640);
  for (let i = 0; i < 32; i++) {
    for (const side of [-1, 1]) {
      g(side < 0 ? 10 : 30, i * 20 + 10, i * 11.25);
      beacon(side);
      end();
    }
  }
  await bake('beacons', 40, 640, matte);

  function wreck(x, y, angle, color) {
    g(x, y, angle);
    shell(13.8, 7.7, 2.2, color);
    box(-4.1, -2.95, 8.5, 5.9, 1.4, ink);
    box(-2.8, -2.55, 5, 5.1, 0.9, color);
    for (const y of [-2.25, 2.25]) cir(-5.6, y, 0.9, 'ff563c');
    end();
  }

  start(38, 26);
  el(19, 13.6, 17.3, 10.2, ink, 0.56);
  wreck(11.1, 17.9, -29, '@y');
  wreck(26.9, 8.1, 151, '@b');
  for (const x of [2, 36]) {
    box(x - 2, 2.3, 4, 21.4, 1.3, ink);
    box(x - 1.3, 3, 2.6, 20, 0.6, 'ff7109');
    for (let i = 5; i < 22; i += 4.5) ln(x - 0.8, i - 0.6, x + 0.8, i + 0.6, white, 1.55);
  }
  path('M17.6 5.8Q19 3.4 20.4 5.8L28 18.7Q29 21 26.5 21H11.5Q9 21 10 18.7Z',
    'ff9615', ink, 2);
  path('M11 19.4L19 5.8L27 19.4Z', 'ffad22', 'ffe188', 1);
  ln(19, 10, 19, 14.4, ink, 2.25);
  cir(19, 17.1, 1.2, ink);
  await bake('incident', 38, 26, matte);

  // The right-hand slot stays clear for the renderer's live timer.
  start(132, 150);
  const names = ['Ambulance', 'Fire truck', 'Police', 'On time', 'Too late'];
  const accents = ['ff5267', 'ff9529', '4fbbff', '59f5b6', 'ff806d'];
  for (let i = 0; i < names.length; ++i) {
    const color = accents[i];
    g(0, i * 30);
    box(0.7, 0.8, 130.6, 28.4, 14.2, '@hud', 1, color, 1);
    cir(15, 15, 9, color);
    g(15, 15);
    if (i === 0) {
      box(-1.75, -5.6, 3.5, 11.2, 0.5, white);
      box(-5.6, -1.75, 11.2, 3.5, 0.5, white);
    } else if (i === 1) {
      path('M-1 -6.5Q4 -4 3 -0.5L5 -2Q7 4 1 6Q3 4 0 1Q-2 4 -1 6Q-8 4 -4 -3L-3 0Q0 -2 -1 -6.5Z', ink);
    } else if (i === 2) {
      path('M0 -6L5 -4.5V0Q4 4 0 6Q-4 4 -5 0V-4.5Z', ink);
      cir(0, -0.5, 2.1, 'ffda67');
    } else if (i === 3) {
      path('M-4 0L-1.4 3L4.6 -3', 'none', ink, 2.25);
    } else {
      path('M-3.1 -3.1L3.1 3.1M-3.1 3.1L3.1 -3.1', 'none', ink, 2.35);
    }
    end();
    label(28, 19.5, names[i], 12.2, white, 700);
    if (i<3) label(123, 19, 's', 10, 'd4e9fa', 500);
    if (i===3) {
      ln(97, 15, 103, 15, '59f5b6', 1.5);
      ln(100, 12, 100, 18, '59f5b6', 1.5);
    }
    ln(94.5, 8.5, 94.5, 21.5, '558096', 0.8);
    end();
  }
  await bake('dispatch', 132, 150);

  // Four approach directions. White tips indicate the next light, cyan
  // chevrons mark the rest of the route without obscuring red stop bars.
  start(192, 96);
  for (let i = 0; i < 4; ++i) for (let phase = 0; phase < 2; ++phase) {
    g(24+48*i, 24+48*phase, i*90);
    for (const a of [0,90,180,270]) {
      g(0,0,a);
      path('M-11 -17H-14Q-17 -17 -17 -14V-11','none',ink,4.4);
      path('M-11 -17H-14Q-17 -17 -17 -14V-11','none',phase?white:'41ebff',2.1);
      end();
    }
    for (const x of [-22,-18]) {
      const mark='M'+x+' -4l3 4 -3 4';
      path(mark,'none',ink,4.4);
      path(mark,'none',phase && x===-18?white:'41ebff',2.1);
    }
    end();
  }
  await bake('guideMarks',192,96,matte);
};
