// Reconstruct the LCD from only the dirty tiles the device would transfer.
// Compare every RGB565 word with the composited frame, including frames
// after menu switches, badge changes, removed cars and a paused clock.
#include "../../src/graphics/Renderer.h"
#include "../../src/graphics/Transfer.h"
#include <string.h>
#include "../../src/engine/Weather.h"
#include "../../src/hardware/StreetVoice.h"

extern "C" void tj_copy(uint16_t* dst, const uint16_t* src, uint32_t n) {
    memcpy(dst,src,n*2);
}
extern "C" void tj_sprite(uint16_t* dst, const uint16_t* src, uint32_t n) {
    for (uint32_t i=0;i<n;++i) if (src[i]) dst[i]=src[i];
}

namespace {
uint16_t lcd[480*272],packed[480*272];
Transfer tx;
int errors=0, frames=0;
bool exportFrames=false;
// Exercise both limits independently of the current artwork. Alternating
// tiles use all 255 descriptors. Solid rows use one full screen of pixels.
bool transferLimits() {
    uint32_t rows[Transfer::Height/16]{};
    for (int i=0;i<480*272;++i) lcd[i]=uint16_t(i*37);
    tx.pack(packed,lcd,rows);
    if (tx.count) return false;
    for (auto& row:rows) row=0x55555555u;
    tx.pack(packed,lcd,rows);
    if (tx.count!=Transfer::Capacity) return false;
    const uint16_t* next=packed;
    for (int i=0;i<tx.count;++i) {
        const auto& w=tx.windows[i];
        if (w.x!=32*(i%15) || w.y!=16*(i/15) || w.w!=16 || w.h!=16) return false;
        for (int k=0;k<16;++k,next+=16)
            if (memcmp(next,lcd+480*(w.y+k)+w.x,16*sizeof(*lcd))) return false;
    }
    for (auto& row:rows) row=UINT32_MAX;
    tx.pack(packed,lcd,rows);
    const auto& all=tx.windows[0];
    const bool ok=tx.count==1 && !all.x && !all.y && all.w==480 &&
                  all.h==272 && !memcmp(packed,lcd,sizeof(lcd));
    memset(lcd,0,sizeof(lcd));
    return ok;
}
void draw(const Screen& s,const char* name=nullptr,int j=-1,int age=43000) {
    const auto* img=Renderer::paint(s,j,s.stamp+age);
    const auto& changes=Renderer::damage();
    ++frames;
    tx.pack(packed,img,changes.full ? nullptr : changes.rows);
    const uint16_t* src=packed;
    for (int j=0;j<tx.count;++j) {
        const auto& w=tx.windows[j];
        for (int k=0;k<w.h;++k) {
            memcpy(lcd+(w.y+k)*480+w.x,src,w.w*2);
            src+=w.w;
        }
    }
    for (int y=0;y<272;++y) for (int x=0;x<480;++x) {
        const int i=y*480+x;
        if (lcd[i]!=img[i]) {
            if (++errors<=10) fprintf(stderr,"Missed %d,%d frame=%d mode=%d tick=%u\n",
                                      x,y,frames,int(s.mode),s.frame.tick);
            lcd[i]=img[i];
        }
    }
    if (name && exportFrames) {
        FILE* fp=fopen(name,"wb");
        if (!fp || fwrite(img,2,480*272,fp)!=480*272) ++errors;
        if (fp) fclose(fp);
    }
}
// Updating a single record on an already visible title must change that
// card's score strip, leaving the other cards and the artwork untouched.
constexpr int ScoreTop=231,ScoreBottom=261;
void setRecord(Screen& s,int city,int score) {
    static uint16_t before[480*272];
    memcpy(before,lcd,sizeof(lcd));
    s.records[city]=score;
    draw(s);
    const int left=17+152*city;
    bool updated=false;
    for (int y=0;y<272;++y) for (int x=0;x<480;++x) {
        const int i=y*480+x;
        if (lcd[i]==before[i]) continue;
        if (y<ScoreTop || y>=ScoreBottom || x<left || x>=left+142) {
            fprintf(stderr,"Record crossed card bounds at %d,%d city=%d score=%d\n",x,y,city,score);
            ++errors;
            return;
        }
        updated=true;
    }
    if (!updated) {
        fprintf(stderr,"Record did not refresh city=%d score=%d\n",city,score);
        ++errors;
    }
}

void verifyRecords(Screen& s) {
    constexpr int scores[CityCount]={16027,11106,25717};
    draw(s);
    static uint16_t empty[480*272],single[480*272];
    memcpy(empty,lcd,sizeof(lcd));
    for (int city=0;city<CityCount;++city) {
        setRecord(s,city,7);
        memcpy(single,lcd,sizeof(lcd));
        setRecord(s,city,INT32_MAX);
        setRecord(s,city,7);
        if (memcmp(lcd,single,sizeof(lcd))) ++errors;
        setRecord(s,city,0);
        if (memcmp(lcd,empty,sizeof(lcd))) ++errors;
    }
    for (int city=0;city<CityCount;++city) setRecord(s,city,scores[city]);
    draw(s,"title.bin");
    if (tx.count) ++errors;
}

// Use the firmware mixer and renderer for the whole startup sequence.
// Raw exports can be muxed with ffmpeg without recording a physical display.
void verifyIntro(Screen& s) {
    if (!streetTest() || !introAudioTest()) ++errors;
    if (exportFrames) {
        FILE* raw=fopen("intro.pcm","wb");
        if (!raw) { ++errors; return; }
        StreetVoice voice;
        voice.start();
        int16_t samples[StreetVoice::Frames*2];
        while (voice.active()) {
            voice.render(samples,26300,false);
            if (fwrite(samples,sizeof(samples),1,raw)!=1) ++errors;
        }
        fclose(raw);
    }
    static uint16_t idle[480*272];
    memcpy(idle,lcd,sizeof(idle));
    s.intro.toggle(s.stamp);
    FILE* video=exportFrames ? fopen("intro.rgb565","wb") : nullptr;
    if (exportFrames && !video) ++errors;
    bool moved[3]{};
    for (unsigned frame=0;frame<240;++frame) {
        draw(s,nullptr,-1,frame*1000000u/30);
        if (Renderer::damage().full) ++errors;
        if (memcmp(lcd+480*ScoreTop,idle+480*ScoreTop,
                   (ScoreBottom-ScoreTop)*480*sizeof(*lcd))) {
            if (++errors<=10) fprintf(stderr,"Intro disturbed records at frame %u\n",frame);
        }
        if (video && fwrite(lcd,sizeof(lcd),1,video)!=1) ++errors;
        for (int c=0;c<3;++c) for (int y=69;y<181 && !moved[c];++y) {
            const int i=y*480+18+c*152;
            moved[c]=memcmp(lcd+i,idle+i,140*2)!=0;
        }
    }
    if (video) fclose(video);
    draw(s,nullptr,-1,8000000);
    if (!moved[0] || !moved[1] || !moved[2] || memcmp(lcd,idle,sizeof(lcd))) ++errors;
    draw(s,nullptr,-1,9000000);
    if (tx.count) ++errors;
    s.intro.toggle(s.stamp+9000000);
    draw(s,nullptr,-1,9600000);
    s.intro.enabled=false;
    s.mode=Mode::About;
    draw(s,"about.bin");
    if (!Renderer::damage().full || !memcmp(lcd,idle,sizeof(lcd))) ++errors;
    draw(s);
    if (tx.count) ++errors;
    s.mode=Mode::Title;
    draw(s);
    if (memcmp(lcd,idle,sizeof(lcd))) ++errors;
}
}

int main(int argc,char** argv) {
    exportFrames=argc==2 && !strcmp(argv[1],"--export");
    if (!transferLimits()) {
        fprintf(stderr,"Invalid LCD window packing\n");
        return 1;
    }
    if (!Renderer::begin()) return 1;
    Screen s{};
    s.stamp=100000;
    s.mode=Mode::Title;
    verifyRecords(s);
    verifyIntro(s);
    s.mode=Mode::Guide;
    for (int page=0;page<3;++page) {
        s.guidePage=page;
        draw(s,page==0?"guide-lights.bin":page==1?"guide-rescue.bin":"guide-score.bin");
        if (!Renderer::damage().full) ++errors;
        draw(s);
        if (tx.count) ++errors;
        if (!page) {
            static uint16_t first[480*272];
            memcpy(first,lcd,sizeof(lcd));
            s.guideFlipped=true;
            draw(s,"guide-switched.bin");
            if (!memcmp(first,lcd,sizeof(lcd))) ++errors;
            s.guideFlipped=false;
            draw(s);
            if (memcmp(first,lcd,sizeof(lcd))) ++errors;
        }
    }
    for (int city=0;city<CityCount;++city) {
        s.city=City(city);
        s.records[city]=0;
        s.volume=2;
        Session g;
        const bool paris=s.city==City::Paris;
        g.reset(4827543,s.city);
        Driver driver;
        s.mode=Mode::Ready;
        g.snapshot(s.frame);
        draw(s,paris?"paris-ready.bin":city?"mtl-ready.bin":"ready.bin");
        s.mode=Mode::Running;
        unsigned shown=0;
        bool arrived=false, expired=false;
        for (int i=0;i<7200;++i) {
            const int j=driver.choose(Policy::Adaptive,s.frame,s.city);
            if (j>=0) g.tap(j);
            g.step();
            g.snapshot(s.frame);
            s.stamp+=50000;
            if (i<int(Weather::Period) || i%10==0 || s.frame.over) {
                const char* image=nullptr;
                if (i==800) image=paris?"paris-mid.bin":city?"mtl-mid.bin":"mid.bin";
                if (i==3050) image=paris?"paris-rush.bin":city?"mtl-rush.bin":"rush.bin";
                const auto& r=s.frame.response;
                if (r.kind && !(shown&(1u<<r.kind)) && r.seconds<=26) {
                    image=paris ? (r.kind==1?"paris1.bin":r.kind==2?"paris2.bin":"paris3.bin")
                         : city ? (r.kind==1?"port1.bin":r.kind==2?"port2.bin":"port3.bin")
                               : (r.kind==1?"unit1.bin":r.kind==2?"unit2.bin":"unit3.bin");
                    shown|=1u<<r.kind;
                }
                if (r.result==1 && !arrived) { image="arrived.bin"; arrived=true; }
                if (r.result==2 && !expired) { image="expired.bin"; expired=true; }
                if (i<240) draw(s,nullptr,j,11000);
                draw(s,image,j);
                // Export the same phases in each city. Re-enter the map at
                // settled endpoints to catch any residue from wet overlays.
                constexpr int times[]={400,560,760,1000,1520,2100,2360};
                for (const int tick:times) if (s.frame.tick==unsigned(tick)) {
                    char file[40];
                    snprintf(file,sizeof(file),"city%d-%ds.bin",city,tick/20);
                    draw(s,file,-1,50000);
                    if (tick==400 || tick==560 || tick==1520) continue;
                    static uint16_t reference[480*272];
                    memcpy(reference,lcd,sizeof(lcd));
                    auto title=s;
                    title.mode=Mode::Title;
                    draw(title);
                    draw(s,nullptr,-1,50000);
                    if (memcmp(reference,lcd,sizeof(lcd))) {
                        fprintf(stderr,"Overlay residue city=%d tick=%d\n",city,tick);
                        ++errors;
                    }
                }
            }
            if (i==175 || i==1024) {
                s.mode=Mode::Paused;
                s.volume=7;
                draw(s,"pause.bin");
                static uint16_t paused[480*272];
                memcpy(paused,lcd,sizeof(lcd));
                s.mode=Mode::Guide;
                s.guidePage=0;
                draw(s);
                s.mode=Mode::Paused;
                draw(s);
                if (memcmp(paused,lcd,sizeof(lcd))) ++errors;
                const uint8_t levels[]={10,9,0};
                for (auto level:levels) {
                    s.volume=level;
                    draw(s);
                }
                s.mode=Mode::Running;
            }
            if (s.frame.over) break;
        }
        if (!s.frame.over || !shown) ++errors;
        s.records[city]=s.frame.score;
        s.mode=Mode::Finished;
        s.newBest=true;
        draw(s,paris?"paris-end.bin":city?"mtl-end.bin":"end.bin");
        s.newBest=false;
        s.mode=Mode::Title;
        draw(s);
    }
    printf("frames=%d errors=%d\n",frames,errors);
    return errors?1:0;
}
