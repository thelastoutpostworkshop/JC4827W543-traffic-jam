// From the sketch root: node tools/movie.js traffic-jam.mp4
// Requires Node.js, a C++17 compiler (CXX, default c++) and ffmpeg with x264.
// Source files and firmware stay untouched. Encoding uses ~480 MB of scratch disk.
'use strict';
const fs=require('node:fs');
const path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=path.resolve(__dirname,'..');
const output=path.resolve(process.argv[2] || 'traffic-jam.mp4');
const compiler=process.env.CXX || 'c++';
const zig=/^zig(\.exe)?$/i.test(path.basename(compiler));
if (fs.existsSync(output)) throw Error('Choose a new MP4 filename');
const work=fs.mkdtempSync(path.join(path.dirname(output),'.movie-cache-'));

function run(program,args,cwd) {
  const p=spawnSync(program,args,{cwd,windowsHide:true,stdio:'inherit'});
  if (p.error) throw p.error;
  if (p.status!==0) throw Error(program+' exited with status '+p.status);
}

try {
  // Build the desktop mixer from the same note tables, PCM generators and
  // cue arbitration as the sketch. Leave FreeRTOS and the I2S driver out.
  const board=fs.readFileSync(path.join(root,'src/hardware/Board.cpp'),'utf8');
  function part(begin,end) {
    const start=board.indexOf(begin), stop=board.indexOf(end,start);
    if (start<0 || stop<=start) throw Error('Cannot extract '+begin+' from Board.cpp');
    return board.slice(start,stop);
  }
  const voices=part('constexpr int SampleRate','i2s_chan_handle_t speaker')+
               part('void renderBlock(', 'void playSounds(');
  fs.writeFileSync(path.join(work,'movie-voices.h'),voices);
  const exe=path.join(work,process.platform==='win32' ? 'capture.exe' : 'capture');
  const sources=[
    'tools/simulate.cpp','src/engine/Game.cpp','src/engine/Routes.cpp','src/engine/Paris.cpp',
    'src/asm/Turn.cpp','src/asm/Orbit.cpp','src/asm/Blend.cpp','src/asm/Street.cpp',
    'src/graphics/Renderer.cpp','src/graphics/Atmosphere.cpp','src/graphics/CityIntro.cpp'
  ];
  run(compiler,[...(zig ? ['c++'] : []),'-std=c++17','-O2','-DTJ_TEST=1','-DTJ_MOVIE=1',
    '-Itools/desktop','-I'+work,...sources,'-o',exe],root);
  run(exe,[],work);
  const frames=fs.statSync(path.join(work,'video.raw')).size/(480*272*2);
  const samples=fs.statSync(path.join(work,'audio.pcm')).size/4;
  if (!Number.isInteger(frames) || !frames || samples!==1600*frames)
    throw Error('Expected exactly 1600 stereo samples per frame');

  run('ffmpeg',['-v','error','-n',
    '-f','rawvideo','-pixel_format','rgb565le','-video_size','480x272','-framerate','30','-i','video.raw',
    '-f','s16le','-ar','48000','-ac','2','-i','audio.pcm',
    '-vf','scale=960:544:flags=neighbor,format=yuv420p',
    '-c:v','libx264','-preset','fast','-crf','13',
    '-c:a','aac','-b:a','192k','-movflags','+faststart',output],work);
  console.log(frames+' frames, '+samples+' stereo samples, '+frames/30+' seconds');
} finally {
  // Remove only the private files produced by this invocation.
  for (const f of ['video.raw','audio.pcm','movie-voices.h','capture','capture.exe','capture.pdb']) {
    const filename=path.join(work,f);
    if (fs.existsSync(filename)) fs.unlinkSync(filename);
  }
  if (!fs.readdirSync(work).length) fs.rmdirSync(work);
}
