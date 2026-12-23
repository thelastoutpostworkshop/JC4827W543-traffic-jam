// Usage: node tools/check-replay.js < serial.txt
// A capture can start halfway through one run and end halfway through another.
'use strict';
const fs = require('node:fs');
const build = '1.0.0';
const checks = new Set([
  'guide-first', 'guide-practice', 'guide-next', 'guide-back', 'guide-done',
  'guide-once', 'guide-help', 'guide-skip', 'guide-paused',
  'card-records', 'records-back',
  'street-kernel', 'intro-audio', 'intro-clock', 'intro-replay',
  'about', 'about-back', 'intro-stop', 'intro-skip',
  'blend', 'weather', 'rain-audio', 'twilight', 'night-rain', 'weather-pause',
  'weather-resume', 'day-rain', 'weather-retry',
  'orbit', 'paris-routes', 'paris-selected', 'paris-drive', 'paris-calls', 'paris-repeat',
  'paris-best', 'paris-island', 'paris-lights', 'paris-dispatch', 'paris-live',
  'siren-kernel', 'effects', 'incident-routes', 'response', 'midtown-calls', 'port-calls',
  'dispatch-live', 'dispatch-pause', 'dispatch-resume', 'dispatch-reset',
  'stale-tap', 'mtl-selected', 'mtl-drive', 'mtl-retry', 'mtl-repeat', 'city-return', 'mtl-best', 'detour',
  'live-city', 'mtl-played', 'title', 'choose', 'medals', 'cycles', 'driver', 'balance', 'deterministic', 'memory', 'assembly', 'turn-kernel', 'routes', 'traffic', 'turn-clearance', 'rush', 'green-wave',
  'gridlock', 'mapping', 'outside', 'hold-and-retap', 'clearance', 'opposing-green',
  'all-nine', 'paused', 'sound-level', 'volume-drag', 'audio-range', 'resume', 'visible-turns', 'invariants',
  'restart', 'peak-start', 'peak-run',
]);

function verify(text) {
  let active, complete = 0;
  for (const line of text.split(/\r?\n/)) {
    const fields = Object.fromEntries([...line.matchAll(/(\w+)=([\w.-]+)/g)].map(m => [m[1], m[2]]));
    if (/task_wdt:|Guru Meditation|panic'ed|abort\(\)|^ERROR |^CASE .* FAIL\b/.test(line)) {
      throw new Error(line);
    }
    if (line.startsWith('BEGIN ')) {
      if (active) throw new Error('Run interrupted before END');
      if (fields.build !== build || fields.suite !== '14' || !fields.run || fields.seed !== '4827543')
        throw new Error('Unexpected replay header: ' + line);
      active = { id: fields.run, missing: new Set(checks) };
    } else if (active && line.startsWith('CASE ')) {
      const name = line.split(/\s+/)[2];
      if (fields.run !== active.id || !line.includes(' PASS ') || !active.missing.delete(name))
        throw new Error('Unexpected or duplicate result: ' + line);
    } else if (active && line.startsWith('END ')) {
      if (fields.run !== active.id || fields.build !== build || active.missing.size ||
          fields.failed !== '0' || ['expected', 'cases', 'passed'].some(k => +fields[k] !== checks.size)) {
        throw new Error('Invalid result for run ' + active.id + ', missing ' + [...active.missing]);
      }
      ++complete;
      active = null;
    }
  }
  if (!complete) throw new Error('No complete ' + build + ' run. Capture 60 seconds.');
  return complete;
}

if (require.main === module) {
  try {
    const runs = verify(fs.readFileSync(process.argv[2] || 0, 'utf8'));
    console.log(`${build} passed ${checks.size} checks in each of ${runs} complete runs.`);
  } catch (err) {
    console.error(err.message);
    process.exitCode = 1;
  }
}
module.exports = { verify };
