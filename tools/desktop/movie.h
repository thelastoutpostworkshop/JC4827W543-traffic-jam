// Included by simulate.cpp for the release preview. Run node tools/movie.js.
// Every scene is drawn at normal speed. Skip simulation ticks only at cuts.
#include "../../src/graphics/Renderer.h"
#include "../../src/hardware/Board.h"
#include "../../src/hardware/StreetVoice.h"
#include <math.h>
#include <string.h>

extern "C" void tj_copy(uint16_t* dst,const uint16_t* src,uint32_t n) {
    memcpy(dst,src,n*sizeof(*src));
}
extern "C" void tj_sprite(uint16_t* dst,const uint16_t* src,uint32_t n) {
    for (uint32_t i=0;i<n;++i) if (src[i]) dst[i]=src[i];
}
extern "C" uint32_t tj_siren(int16_t* stereo,uint32_t frames,const int16_t* table,
                             uint32_t phase,uint32_t step,const int32_t* gain) {
    for (uint32_t i=0;i<frames;++i) {
        const int level=(gain[0]+gain[1]*int(i))>>16;
        const int v=stereo[2*i]+((table[phase>>24]*level)>>15);
        stereo[2*i]=stereo[2*i+1]=int16_t(v<-32768 ? -32768 : v>32767 ? 32767 : v);
        phase+=step;
    }
    return phase;
}

namespace Board {
#include "movie-voices.h"

struct Mixer {
    StreetVoice street;
    SirenVoice siren;
    RainVoice rain;
    uint32_t pending=0;
    const Sound* sound=nullptr;
    int block=0;
    void cue(unsigned id) { pending|=1u<<id; }

    void tick(FILE* audio,const Screen& s,bool cut) {
        const auto& r=s.frame.response;
        const bool driving=s.mode==Mode::Running;
        const int wet=driving ? Weather::at(s.frame.tick).rain : 0;
        const int peak=Amplitude[s.volume];
        for (int b=0;b<10;++b) {
            int16_t pcm[Block*2]{};
            if (!sound && pending) {
                const auto id=takeCue(pending);
                if (id) sound=&Sounds[id-1];
                block=0;
            }
            const bool cuePlaying=sound;
            if (street.active()) street.render(pcm,peak,false);
            else if (sound) {
                renderBlock(pcm,*sound,block/sound->blocksPerNote,
                            (block%sound->blocksPerNote)*Block,peak);
                const int next=(++block)/sound->blocksPerNote;
                if (next>=3 || !sound->pitch[next]) sound=nullptr;
            }
            siren.mix(pcm,driving?r.kind:0,r.proximity,peak,cuePlaying);
            rain.mix(pcm,wet,peak,cuePlaying,siren.gain!=0);
            // Smooth a cut through an active horn, engine or rain sample.
            if (cut && b==9) for (int i=0;i<Block;++i)
                pcm[i*2]=pcm[i*2+1]=int16_t(pcm[i*2]*(Block-1-i)/(Block-1));
            if (fwrite(pcm,sizeof(pcm),1,audio)!=1) exit(2);
        }
    }
};
} // namespace Board

namespace {
struct Movie {
    FILE* video;
    FILE* audio;
    Screen screen{};
    Board::Mixer mix;
    int ticks=0;

    void draw(int light,uint32_t age) {
        const auto* image=Renderer::paint(screen,light,screen.stamp+age);
        if (fwrite(image,sizeof(uint16_t),480*272,video)!=480*272) exit(2);
    }
    void emit(int light=-1,bool cut=false) {
        // Three 30 Hz frames span two 20 Hz traffic ticks.
        screen.stamp=ticks*50000u;
        if (ticks%2) draw(light,16667);
        else { draw(light,0); draw(light,33333); }
        mix.tick(audio,screen,cut);
        ++ticks;
    }
    void hold(Mode mode,int duration,int cue=1) {
        screen.mode=mode;
        if (cue) mix.cue(cue);
        for (int i=0;i<duration;++i) emit();
    }
    void opening() {
        screen.volume=Board::MaxVolume;
        screen.intro.toggle(0);
        mix.street.start();
        hold(Mode::Title,Intro::DurationMs/50,0);
        screen.intro.enabled=false;
        hold(Mode::Guide,40);
        screen.guideFlipped=true;
        hold(Mode::Guide,40);
        screen.guidePage=1;
        hold(Mode::Guide,60);
        screen.guidePage=2;
        hold(Mode::Guide,60);
        screen.guideSeen=true;
    }
    void city(City id,int start,int stop) {
        Session g;
        Driver driver;
        auto& s=screen;
        auto& f=s.frame;
        s.city=id;
        g.reset(4827543,id);
        g.snapshot(f);
        mix={};
        if (!start) hold(Mode::Ready,20);
        s.mode=Mode::Running;
        int light=-1,until=0;
        for (int t=0;t<7200 && !f.over;++t) {
            const auto previous=f.response;
            const bool warning=f.countdown;
            const int request=driver.choose(Policy::Adaptive,f,id);
            const bool tapped=request>=0 && g.tap(request);
            g.step();
            if (!g.valid()) { fprintf(stderr,"Invalid city %d tick %d\n",int(id),t); exit(3); }
            g.snapshot(f);
            if (t<start*20 || t>=stop*20) continue;
            const auto& r=f.response;
            if (r.calls>previous.calls) { mix.cue(7); mix.cue(4); }
            if (r.result && r.result!=previous.result) mix.cue(r.result==1?5:6);
            if (previous.block>=0 && r.block<0) mix.cue(8);
            if (tapped) { light=request; until=t+3; mix.cue(1); }
            if (f.countdown && !warning) mix.cue(2);
            emit(t<until ? light : -1,t+1==stop*20);
        }
        if (!f.over || f.tick<unsigned(stop*20)) {
            fprintf(stderr,"Unexpected round duration in city %d\n",int(id));
            exit(3);
        }
        s.newBest=f.score>s.best();
        if (s.newBest) s.records[int(id)]=f.score;
        printf("City %d, ticks %u, trips %u, score %d, calls %u, on time %u\n",
               int(id),f.tick,f.trips,f.score,f.response.calls,f.response.rescues);
        mix={};
    }
};
} // namespace

int main() {
    if (!Renderer::begin()) return 1;
    for (int i=0;i<256;++i)
        Board::sine256[i]=int16_t(32767.f*sinf(i*(6.28318531f/256)));
    Movie movie{};
    movie.video=fopen("video.raw","wb");
    movie.audio=fopen("audio.pcm","wb");
    if (!movie.video || !movie.audio) return 2;
    movie.opening();
    movie.city(City::Midtown,0,14);
    movie.city(City::Montreal,42,52);
    movie.city(City::Paris,23,34);
    movie.hold(Mode::Finished,70,3);
    movie.hold(Mode::Title,40,0);
    if (fclose(movie.video) || fclose(movie.audio)) return 2;
    return 0;
}
