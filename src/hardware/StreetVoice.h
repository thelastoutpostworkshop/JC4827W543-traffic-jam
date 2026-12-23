#pragma once
#include "../asm/Street.h"
#include "../engine/Intro.h"
#include "StreetClip.h"

// One 5 ms block per call. The menu soundtrack never overlaps a game cue.
struct StreetVoice {
    static constexpr int Frames=240, Step=Frames/3;
    static constexpr unsigned Count=sizeof(StreetClip::samples)-1;
    static_assert(Count==16*Intro::DurationMs && Count%Step==0);
    unsigned offset=Count;
    bool active() const { return offset<Count; }
    void start() { offset=0; }
    void render(int16_t* dst,int gain,bool release) {
        tj_street(dst,StreetClip::samples+offset,StreetClip::table,Step,gain);
        offset+=Step;
        if (release) {
            // A tap can land on a loud horn. Ramp to zero before the click.
            for (int i=0;i<Frames;++i)
                dst[2*i]=dst[2*i+1]=int16_t(dst[2*i]*(Frames-1-i)/(Frames-1));
            offset=Count;
        }
    }
};

#if TJ_TEST
inline bool introAudioTest() {
    StreetVoice voice;
    int16_t samples[StreetVoice::Frames*2];
    if (voice.active()) return false;
    voice.start();
    voice.render(samples,0,false);
    for (auto s:samples) if (s) return false;
    voice.start();
    unsigned blocks=0;
    int peak=0;
    while (voice.active()) {
        voice.render(samples,26300,false);
        if (!blocks && samples[0]) return false;
        for (int i=0;i<StreetVoice::Frames;++i) {
            const int v=samples[2*i];
            if (v!=samples[2*i+1]) return false;
            const int magnitude=v<0 ? -v : v;
            if (magnitude>peak) peak=magnitude;
        }
        ++blocks;
    }
    if (blocks!=1600 || samples[StreetVoice::Frames*2-1] || peak<16000 || peak>26300)
        return false;
    voice.start();
    voice.offset=5*16000; // Cut off an active horn.
    voice.render(samples,17900,true);
    return !voice.active() && !samples[StreetVoice::Frames*2-1];
}
#endif
