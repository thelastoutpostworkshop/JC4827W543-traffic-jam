// Paris keeps the cross streets vertical. Only the boulevard lamps rotate.
module.exports = async function parisSignals({ start, add, bake, g, end, path, cir, ln }) {
  const slope = Math.atan2(84, 132) * 180 / Math.PI;
  const matte = 0x273549, ink = '081b32', white = 'ffffff', cyan = '41ebff';

  start(150, 60);
  add('<defs><clipPath id="lampTile"><rect x="-15" y="-15" width="30" height="30"/></clipPath></defs>');
  for (let row = 0; row < 2; row++) {
    for (let phase = 0; phase < 5; phase++) {
      g(15 + 30 * phase, 15 + 30 * row);
      add('<g clip-path="url(#lampTile)">');
      for (const vertical of [false, true]) {
        const open = phase !== 4 && (phase & 1) === Number(vertical);
        const color = !open ? 'ff372b' : phase >= 2 ? 'ffb500' : '00ff87';
        const angle = vertical ? 0 : 90 + (row ? -slope : slope);
        for (const side of [0, 180]) {
          g(0, 0, side + angle);
          // Slightly shorter bars leave space at the acute corners.
          ln(-4.5, -12, 4.5, -12, color, 7.5, 0.14);
          ln(-4.8, -12.4, 4.8, -12.4, '050f25', 5.1);
          ln(-4.5, -12.6, 4.5, -12.6, color, 3.55);
          ln(-4.5, -13.1, 4.5, -13.1, white, 0.55, 0.24);
          if (open) {
            const chevron = 'M-2.7 -4L0 -6.8L2.7 -4';
            path(chevron, 'none', color, 4.4, 0.14);
            path(chevron, 'none', color, 1.95);
          } else if (phase !== 4) {
            for (const x of [-3.5, 0, 3.5]) cir(x, -12.5, 0.9, 'fff1dd', 0.52);
          }
          end();
        }
      }
      add('</g>');
      end();
    }
  }
  await bake('parisSignals', 150, 60, matte);

  // Match the diagonal approach order ESE, ENE, WNW, WSW. The brackets
  // stay square to the screen, beyond the two inbound chevrons.
  start(192, 96);
  for (const [i, angle] of [slope, -slope, 180 + slope, 180 - slope].entries()) {
    for (let phase = 0; phase < 2; phase++) {
      g(24 + 48 * i, 24 + 48 * phase);
      for (const corner of [0, 90, 180, 270]) {
        g(0, 0, corner);
        const bracket = 'M-15 -21H-18Q-21 -21 -21 -18V-15';
        path(bracket, 'none', ink, 4.4);
        path(bracket, 'none', phase ? white : cyan, 2.1);
        end();
      }
      g(0, 0, angle);
      for (const x of [-22.5, -18.5]) {
        const arrow = `M${x} -3.5l3 3.5 -3 3.5`;
        path(arrow, 'none', ink, 4.4);
        path(arrow, 'none', phase && x === -18.5 ? white : cyan, 2.1);
      }
      end();
      end();
    }
  }
  await bake('parisGuides', 192, 96, matte);

  start(20, 16);
  path('M8.7 1.8Q10 -0.2 11.3 1.8L18.5 13.4Q19.2 15 17.5 15H2.5Q0.8 15 1.5 13.4Z',
    'ffd21e', ink, 1.9);
  path('M2.7 13.7L10 2L17.3 13.7Z', 'ffca0b', 'fff190', 1);
  ln(10, 6, 10, 9, ink, 2.15);
  cir(10, 11.8, 1.18, ink);
  await bake('parisCrash', 20, 16, matte);
};
