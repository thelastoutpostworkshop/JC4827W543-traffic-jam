#include "Renderer.h"
#include "Atmosphere.h"
#include "About.h"
#include "Guide.h"
#include "../asm/Blend.h"
#include "CityIntro.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

namespace Renderer {
namespace {
#include "Art.h"
constexpr int Width = 480, Height = 272;
uint16_t *image = nullptr, *map = nullptr;
alignas(4) uint16_t shade[Width];
struct Marker {
    int16_t x, y;
    uint16_t id;
    uint8_t heading, lamps;
};
Marker previous[128];
int oldCount = 0;
bool restoreAll = true;
DirtyMap changed{};
void mark(int x, int y, int w, int h) {
    const int x1=max(0,x)/16, y1=max(0,y)/16;
    const int x2=min(Width,x+w), y2=min(Height,y+h);
    if (x2<=0 || y2<=0 || x>=Width || y>=Height) return;
    const uint32_t mask=((1u<<((x2+15)/16))-1) & ~((1u<<x1)-1);
    for (int row=y1; row*16<y2; ++row) changed.rows[row] |= mask;
}

void blit(int x, int y, int w, int h, const uint16_t* src, int stride,
          bool masked = true, int top = 0) {
    if (x+w<=0 || x>=Width || y+h<=top || y>=Height) return;
    if (x < 0) { src -= x; w += x; x = 0; }
    if (y < top) {
        if (y+h <= top) return;
        src += (top-y)*stride; h -= top-y; y = top;
    }
    if (w > Width-x) w = Width-x;
    if (h > Height-y) h = Height-y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < h; ++i) {
        auto* row = image + (y+i)*Width + x;
        if (masked) tj_sprite(row, src+i*stride, w);
        else tj_copy(row, src+i*stride, w);
    }
}

void text(int x, int y, const char* s, bool accent=false) {
    for (; *s; ++s) {
        const int index = *s == ':' ? 10 : *s == '%' ? 11 : *s == '-' ? 12 : *s - '0';
        if (index >= 0 && index < 13)
            blit(x, y, 9, 18, digits+index*9+(accent ? 117*18 : 0), 117);
        x += index == 10 ? 5 : 9;
    }
}
void number(int x, int y, int value, bool accent=false) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", value);
    text(x-int(strlen(buf))*9/2, y, buf, accent);
}

// Only the title footer changes when a record arrives. The intro animates
// above it, so static records need no extra drawing or transfers per frame.
void cardRecords(const Screen& s) {
    static int shown[CityCount]{};
    constexpr int y=236;
    for (int i=0;i<CityCount;++i) {
        const int score=s.records[i];
        if (!changed.full && score==shown[i]) continue;
        shown[i]=score;
        const int left=17+i*152, right=left+132;
        if (!changed.full) {
            blit(left+8,y,124,20,titleScreen+y*Width+left+8,Width,false);
            mark(left+8,y,124,20);
        }
        const int medal=score>0 ? rating(score,City(i))+1 : 0;
        blit(left+8,y,20,20,recordMedals+medal*20,80);
        if (!medal) {
            text(right-10,y+1,"-");
            continue;
        }

        // Above six digits the medal alone labels the score. Even a
        // ten-digit integer fits when the separators are omitted.
        if (score>=1000000) {
            for (int k=0;k<20;++k) {
                auto* line=image+(y+k)*Width+left;
                tj_copy(line+29,titleScreen+(y+k)*Width+left+70,39);
            }
        }
        int x=right, remaining=score;
        for (int n=1;remaining;++n) {
            x-=10;
            blit(x,y,10,20,recordDigits+10*(remaining%10),104);
            remaining/=10;
            if (remaining && n%3==0 && score<1000000000) {
                x-=4;
                blit(x,y,4,20,recordDigits+100,104);
            }
        }
    }
}

// Match cars once per tick. The latest pair of snapshots stays immutable.
Frame last;
Marker from[128];
uint32_t tickStamp;
void interpolate(const Frame& f, uint32_t stamp) {
    if (stamp == tickStamp) return;
    // The engine compacts survivors in their original order, then appends
    // arrivals. A single cursor matches every old ID at most once.
    int cursor=0;
    for (int i=0; i<f.count; ++i) {
        const auto &car = f.cars[i];
        from[i] = {car.x,car.y,car.id,car.heading,0};
        if (last.tick+1 != f.tick) continue;
        while (cursor<last.count && last.cars[cursor].id!=car.id) ++cursor;
        if (cursor<last.count) {
            const auto &other=last.cars[cursor++];
            from[i] = {other.x,other.y,other.id,other.heading,0};
        }
    }
    last = f;
    tickStamp = stamp;
}

// Recompose and invalidate only the two exposed river channels. Bound the
// wake and hull together so the boat disappears underneath each bridge.
void water(uint32_t tick, bool full, City districtId) {
    static int previousY=-100;
    static uint32_t phase=0;
    const int y=272-int((tick/2)%316);
    const uint32_t wave=tick/5;
    const bool port=districtId==City::Montreal;
    for (int section=0;section<2;++section) {
        const int top=port ? (section?194:38) : (section?169:85);
        const int bottom=port ? (section?272:106) : top+46;
        const int left=port ? 424 : 414;
        if (previousY!=y || phase!=wave || full) mark(left,top,Width-left,bottom-top);
        if (!restoreAll) blit(left,top,Width-left,bottom-top,map+top*Width+left,Width,false);
        for (int k=0;k<7;++k) {
            const int xx=left+2+(k*41+int(wave%60))%(Width-left-6);
            const int yy=top+3+(k*11)%(bottom-top-6);
            image[yy*Width+xx]=0x3d58;
            image[yy*Width+xx+1]=0x65fa;
            image[yy*Width+xx+2]=0x3537;
        }
        const int start=max(top,y), stop=min(bottom,y+44);
        if (start<stop) blit(440,start,18,stop-start,ferry+(start-y)*18,18);
    }
    const bool newWave=phase!=wave || full;
    previousY=y;
    phase=wave;
    if (port) {
        // Roadworks flash at the closed ends of the two outer bridges.
        for (int cy=66;cy<=234;cy+=168) {
            if (newWave) mark(394,cy-14,10,28);
            blit(394,cy-14,10,28,map+(cy-14)*Width+394,Width,false);
            if (wave%4<2) for(int k=-10;k<=10;k+=10) {
                auto* light=image+(cy+k)*Width+398;
                light[-1]=light[1]=light[-Width]=light[Width]=0xff20;
                light[0]=0xffff;
            }
        }
        return;
    }
    if (newWave) mark(278,100,17,17);
    // A glint rotates around the Midtown fountain.
    constexpr int glint[][2]={{7,0},{5,5},{0,7},{-5,5},{-7,0},{-5,-5},{0,-7},{5,-5}};
    blit(278,100,17,17,map+100*Width+278,Width,false);
    const auto& p=glint[wave%8];
    image[(108+p[1])*Width+286+p[0]]=0xffff;
}

// Streak positions are a function of the round clock. Reconstructing the
// old footprints makes clearing a shower independent of frame rate.
void rain(uint32_t tick,int strength,bool erase,bool dirty) {
    const int count=(strength*52+31)/32;
    for (int i=0;i<count;++i) {
        const uint32_t seed=uint32_t(i+1)*0x9e3779b9u;
        const int speed=6+int(seed>>30);
        const int distance=((seed>>12)+tick*speed)%258;
        const int x=int(((seed>>5)+480-distance/3)%480);
        const int y=distance+27;
        if (y<38 || y>=Height) continue;
        const int len=speed;
        if (dirty) mark(x,y,4,len);
        if (erase) {
            blit(x,y,4,len,map+y*Width+x,Width,false);
            continue;
        }
        const int peak=(13+(seed&7))*min(8,strength)/8;
        for (int k=0;k<len && y+k<Height;++k) {
            const int col=x+(len-1-k)/3;
            if (col>=Width) continue;
            auto& pixel=image[(y+k)*Width+col];
            pixel=Atmosphere::mix(pixel,0xc75f,(peak*(k+2))/(len+1));
        }
    }
    // Broken rings of scattered drops on the pavement and river.
    for (int i=0;i<strength/3;++i) {
        const uint32_t t=tick+7*i;
        const int phase=t%12;
        if (phase>=5) continue;
        const uint32_t key=(t/12+91*i)*0x87d2385du;
        const int x=5+(key>>16)%470,y=41+(key&65535)%228;
        if (dirty) mark(x-4,y-1,9,3);
        if (erase) {
            blit(x-4,y-1,9,3,map+(y-1)*Width+x-4,Width,false);
            continue;
        }
        auto glint=[=](int dx,int dy) {
            auto& p=image[(y+dy)*Width+x+dx];
            p=Atmosphere::mix(p,0x977f,14-2*phase);
        };
        glint(-phase,0);
        glint(phase,0);
        if (phase>=2) { glint(-1,-1); glint(1,1); glint(0,1); }
    }
}

void wetLight(int cx,int cy,int phase,int slant,int rain) {
    // A short reflection of each signal on the street, brightest at the
    // stop line. Keep these inside the footprint restored on the next frame.
    for (int axis=0;axis<2;++axis) for (int dir=-1;dir<=1;dir+=2) {
        const int dx=axis ? 0 : slant ? 27 : 32;
        const int dy=axis ? 32 : slant*17;
        const uint16_t color=phase==axis ? 0x07f5 : phase==axis+2 ? 0xfd41 : 0xf903;
        for (int u=15;u<23;++u) for (int v=-5;v<=5;++v) {
            const int x=cx+((dir*dx*u-dy*v+16)>>5);
            const int y=cy+((dir*dy*u+dx*v+16)>>5);
            const int ripple=((x+3*y)&3)==0 ? 5 : 2;
            const int power=(23-u)*ripple*rain/80;
            auto& pixel=image[y*Width+x];
            pixel=Atmosphere::mix(pixel,color,power);
        }
    }
}

Atmosphere::Bounds bounds(const Marker& car,bool lit) {
    return lit ? Atmosphere::footprint(car.heading) : Atmosphere::Bounds{-10,-10,20,20};
}
void markCar(const Marker& car,bool lit) {
    const auto b=bounds(car,lit);
    mark(car.x+b.x,car.y+b.y,b.w,b.h);
}
void restore(const Marker& car,bool lit) {
    const auto b=bounds(car,lit);
    const int x=car.x+b.x,y=car.y+b.y;
    const int left=max(0,x),top=max(0,y);
    if (left<Width && top<Height && x+b.w>0 && y+b.h>0)
        blit(left,top,x+b.w-left,y+b.h-top,map+top*Width+left,Width,false);
}
} // namespace

bool begin() {
    static_assert(sizeof(city)==sizeof(paris) && sizeof(city)==sizeof(montreal) && sizeof(city)==sizeof(titleScreen));
    static_assert(sizeof(city)==Width*Height*sizeof(uint16_t));
    static_assert(sizeof(cars)==160*640*sizeof(uint16_t));
    static_assert(sizeof(responders)==60*640*sizeof(uint16_t));
    static_assert(sizeof(guideMarks)==192*96*sizeof(uint16_t));
    static_assert(sizeof(beacons)==40*640*sizeof(uint16_t));
    static_assert(sizeof(indicators)==40*640*sizeof(uint16_t));
    static_assert(sizeof(brakes)==20*640*sizeof(uint16_t));
    image = static_cast<uint16_t*>(heap_caps_malloc(sizeof(city),MALLOC_CAP_SPIRAM));
    map = static_cast<uint16_t*>(heap_caps_malloc(sizeof(city),MALLOC_CAP_SPIRAM));
    if (!map || !image || !Atmosphere::begin()) return false;
    for (auto& pixel:shade) pixel=0x0064; // navy tint behind modal panels
    Atmosphere::load(City::Midtown,city,map);
    return true;
}

const DirtyMap& damage() { return changed; }

const uint16_t* paint(const Screen& s, int highlight, uint32_t now) {
    const Frame &f = s.frame;
    const auto sky=Weather::at(f.tick);
    static Weather prevSky{};
    static uint32_t prevTick=0;
    const bool lit=sky.headlights()!=0,wasLit=prevSky.headlights()!=0;
    const bool lightingChanged=sky.headlights()!=prevSky.headlights() || sky.rain!=prevSky.rain;
    static int lastMode=-1, lastHighlight=-1, lastLevel=-1, lastCountdown=0;
    static uint8_t lamps[9]{}, oldQueues[12]{}, guides[9]{};
    static int oldBlock=-1, oldStatus=-1;
    const auto& call=f.response;
    const int status=call.kind ? call.kind*100+call.seconds : call.result;
    const int site=call.block;
    static bool oldOverload=false;
    static int oldFlow=-1;
    static uint32_t oldTrips=0, oldSeconds=0;
    changed = {};
    changed.full = lastMode != int(s.mode);
    if (s.mode==Mode::Title || s.mode==Mode::About || s.mode==Mode::Guide) {
        static bool wasPlaying=false;
        lastMode=int(s.mode);
        restoreAll=true;
        oldCount=0;
        if (s.mode==Mode::Guide) {
            static uint8_t page=0;
            static bool flipped=false;
            wasPlaying=false;
            // A complete transfer gates input on the newly visible page.
            if (changed.full || page!=s.guidePage || flipped!=s.guideFlipped) {
                page=s.guidePage;
                flipped=s.guideFlipped;
                Guide::draw(image,page,flipped);
                changed.full=true;
            }
            return image;
        }
        if (s.mode==Mode::About) {
            if (changed.full) About::draw(image);
            wasPlaying=false;
            return image;
        }
        if (changed.full) tj_copy(image,titleScreen,Width*Height);
        cardRecords(s);
        const unsigned ms=s.intro.elapsed(now);
        const bool playing=ms<Intro::DurationMs;
        if (playing || (wasPlaying && !changed.full))
            CityIntro::paint(image,titleScreen,ms,changed.rows);
        if (changed.full || playing!=wasPlaying) {
            // Replace the play triangle with a stop square for the duration.
            for (int y=26;y<=42;++y) {
                const int i=y*Width;
                if (playing) {
                    for (int x=296;x<=310;++x)
                        image[i+x]=(x>=297 && x<=307 && y>=29 && y<=39) ?
                            0x67b8 : titleScreen[i+312];
                } else tj_copy(image+i+296,titleScreen+i+296,15);
            }
            mark(296,26,15,17);
        }
        wasPlaying=playing;
        return image;
    }
    const bool radial=s.city==City::Paris;
    static City loaded=City::Midtown;
    if (s.city!=loaded) {
        loaded=s.city;
        Atmosphere::load(loaded,radial ? paris : loaded==City::Montreal ? montreal : city,map);
        oldBlock=lastHighlight=-1;
        memset(guides,0,sizeof(guides));
        memset(oldQueues,0,sizeof(oldQueues));
        restoreAll=changed.full=true;
        oldCount=0;
        last.tick=0;
    }
    if (!changed.full && s.mode!=Mode::Running && lastLevel==s.volume &&
        lastHighlight==highlight && f.tick==last.tick) return image;
    const uint32_t strips=Atmosphere::update(sky.lightKey(),changed.full,map);
    if (strips==0x1ffff) restoreAll=changed.full=true;
    else for (unsigned y=0;y<17;++y) if (strips&(1u<<y)) {
        const int start=Width*16*y;
        if (!restoreAll) tj_copy(image+start,map+start,Width*16);
        changed.rows[y]=(1u<<30)-1;
    }
    if (status!=oldStatus || sky.lightKey()!=prevSky.lightKey()) mark(0,0,145,38);
    oldStatus=status;
    if (lastLevel!=s.volume && s.mode==Mode::Paused) mark(VolumeBar::Left-5,107,157,24);
    if (lastCountdown!=f.countdown || (f.countdown && f.overloaded!=oldOverload))
        mark(140,170,200,32);
    oldOverload=f.overloaded;
    if (oldTrips!=f.trips || oldFlow!=f.flow || oldSeconds!=f.tick/20)
        mark(180,10,220,20);
    oldTrips=f.trips;
    oldFlow=f.flow;
    oldSeconds=f.tick/20;
    const bool eraseWarning=lastCountdown>0;
    lastCountdown=f.countdown;
    lastMode=int(s.mode);
    lastLevel=s.volume;
    if (restoreAll) tj_copy(image,map,Width*Height);
    else {
        if (prevSky.rain) rain(prevTick,prevSky.rain,true,prevTick!=f.tick);
        for (int i=0; i<oldCount; ++i) restore(previous[i],wasLit);
        tj_copy(image,map,38*Width);
        // Avoid a full PSRAM restore on every tap and every warning frame.
        if (eraseWarning) blit(140,170,200,32,map+170*Width+140,Width,false);
        if (lastHighlight>=0) {
            const auto p=junctionCenter(lastHighlight,s.city);
            const int x=p.x-9, y=p.y-16;
            blit(x,y,19,33,map+y*Width+x,Width,false);
        }
    }
    // Erase only the previous marker footprints before restoring signals.
    auto siteMarker=[&](int block,bool erase) {
        const int w=radial ? 20 : 38,h=radial ? 16 : 26;
        const int x=radial ? (block<3 ? 43 : 417) : 129+141*(block%2);
        const int y=radial ? max(38,142+103*(block%3-1)+(block<3 ? 6 : -6)) : 53+84*(block/2);
        if (erase) blit(x,y,w,h,map+y*Width+x,Width,false);
        else blit(x,y,w,h,radial ? parisCrash : incident,w);
        if (site!=oldBlock) mark(x,y,w,h);
    };
    if (oldBlock>=0 && site!=oldBlock) siteMarker(oldBlock,true);
    if (site>=0) siteMarker(site,false);
    oldBlock=site;
    uint8_t nextGuide[9]={};
    for (int i=0;i<call.remaining;++i)
        nextGuide[call.lights[i]]=1+call.directions[i]+(!i && (f.tick/6)%2 ? 4 : 0);
    for (int j=0;j<lightCount(s.city);++j) {
        const auto p=junctionCenter(j,s.city);
        const int x=p.x-24,y=p.y-24;
        if (guides[j]!=nextGuide[j]) mark(x,y,48,48);
        if (guides[j] || sky.rain || prevSky.rain)
            blit(x,y,48,48,map+y*Width+x,Width,false);
        guides[j]=nextGuide[j];
    }
    // Badges sit beside entrances, off the roadway. Clear their previous
    // footprints before composing cars in case a queue has drained.
    constexpr int gridX[12] = {14,14,14,52,193,334,465,465,465,102,243,384};
    constexpr int gridY[12] = {88,172,256,46,46,46,44,128,212,260,260,260};
    constexpr int parisX[12]={14,14,14,465,465,465,80,134,345,400,14,465};
    constexpr int parisY[12]={70,172,229,70,128,229,51,261,51,261,51,51};
    const int* bx=radial ? parisX : gridX;
    const int* by=radial ? parisY : gridY;
    for (int i=0; i<12; ++i) {
        const int x=bx[i]-13, y=by[i]-10;
        if (oldQueues[i]) blit(x,y,26,20,map+y*Width+x,Width,false);
        if (oldQueues[i]!=f.hidden[i]) mark(x,y,26,20);
        oldQueues[i]=f.hidden[i];
    }
    // Restore water after removing old badges so a draining queue cannot erase the wake.
    if (!radial) water(f.tick,changed.full,s.city);
    if (sky.rain) rain(f.tick,sky.rain,false,prevTick!=f.tick);
    for (int i=f.count; i<oldCount; ++i)
        markCar(previous[i],wasLit);
    interpolate(f,s.stamp);
    const uint32_t age = now-s.stamp;
    const int t = s.mode==Mode::Running && age<50000 ? int(age) : 50000;
    for (int i=0; i<f.count; ++i) {
        const auto &car=f.cars[i];
        int x = (from[i].x*(50000-t) + car.x*t + 25000) / 50000;
        int y = (from[i].y*(50000-t) + car.y*t + 25000) / 50000;
        // Use the nearest sampled orientation halfway between physics ticks.
        const uint8_t heading = t<25000 ? from[i].heading : car.heading;
        const bool blink = f.tick && ((f.tick/7+car.id)%2==0);
        const bool active=call.kind && car.id==call.vehicle;
        const uint8_t flash=active ? (f.tick/5)%2+1 : 0;
        const uint8_t lamps = (flash<<3) | (car.braking ? 4 : 0) |
                              (blink && car.indicator ? (car.indicator<0 ? 1 : 2) : 0);
        Marker &old=previous[i];
        if (i>=oldCount || x!=old.x || y!=old.y || car.id!=old.id ||
            heading!=old.heading || lamps!=old.lamps || lightingChanged) {
            if (i<oldCount) markCar(old,wasLit);
            markCar({int16_t(x),int16_t(y),car.id,heading,lamps},lit);
        }
        old = {int16_t(x),int16_t(y),car.id,heading,lamps};
        if (lit) Atmosphere::beams(image,x,y,heading,car.braking,sky);
    }
    restoreAll = s.mode!=Mode::Running;
    for (int j=0; j<lightCount(s.city); ++j) {
        const auto p=junctionCenter(j,s.city);
        const int cx=p.x,cy=p.y;
        const bool diagonal=radial && j%3!=1;
        const int slope=j==2 || j==3;
        const auto* sheet=diagonal ? parisSignals+slope*150*30 : signals;
        if(lamps[j]!=f.signals[j] || j==highlight || j==lastHighlight)
            mark(cx-16,cy-16,32,33);
        if ((sky.rain || prevSky.rain) &&
            (sky.rain!=prevSky.rain || lamps[j]!=f.signals[j]))
            mark(cx-24,cy-24,48,48);
        lamps[j]=f.signals[j];
        if (sky.rain)
            wetLight(cx,cy,f.signals[j],diagonal ? (slope ? -1 : 1) : 0,sky.rain);
        blit(cx-15,cy-15,30,30,map+(cy-15)*Width+cx-15,Width,false);
        blit(cx-15,cy-15,30,30,sheet+30*f.signals[j],150);
        if (guides[j]) {
            const int tile=guides[j]-1+(diagonal ? slope : 0);
            blit(cx-24,cy-24,48,48,(diagonal ? parisGuides : guideMarks)+48*(tile%4)+192*48*(tile/4),192);
        }
        if (j==highlight) {
            for (int x=-9;x<=9;++x)
                for (int side=-1;side<=1;side+=2) image[(cy+side*16)*Width+cx+x]=0xffff;
        }
    }
    lastHighlight=highlight;
    // Compose vehicle bodies after the beams so a following car lights the
    // roadway without painting through the car or the traffic light ahead.
    for (int i=0; i<f.count; ++i) {
        const auto& car=f.cars[i];
        const auto& point=previous[i];
        const int x=point.x,y=point.y;
        const uint8_t heading=point.heading, lamps=point.lamps, flash=lamps>>3;
        if (x<=-10 || x>=Width+10 || y<=28 || y>=Height+10) continue;
        if (car.color>=8) {
            blit(x-10,y-10,20,20,responders+heading*60*20+(car.color-8)*20,60,true,38);
            if (flash) blit(x-10,y-10,20,20,beacons+heading*40*20+(flash-1)*20,40,true,38);
        } else blit(x-10,y-10,20,20,cars+heading*160*20+car.color*20,160,true,38);
        if (lit) Atmosphere::lamps(image,x,y,heading,sky.headlights());
        if (lamps&4) blit(x-10,y-10,20,20,brakes+heading*20*20,20,true,38);
        if (lamps&3) {
            const auto* lights = indicators+heading*40*20+((lamps&2) ? 20 : 0);
            blit(x-10,y-10,20,20,lights,40,true,38);
        }
    }
    oldCount=f.count;
    prevSky=sky;
    prevTick=f.tick;
    if (!status) Atmosphere::badge(image,sky);
    if (status) {
        const int tile=call.kind ? call.kind-1 : call.result+2;
        blit(4,5,132,30,dispatch+tile*30*132,132);
        if (call.kind) number(115,11,call.seconds);
        else if (call.result==1) number(120,11,Response::Bonus,true);
        else number(118,11,0);
    }
    char tmp[16];
    snprintf(tmp,sizeof(tmp),"%02u:%02u",unsigned((f.tick/1200)%100),unsigned((f.tick/20)%60));
    text(185,11,tmp);
    number(291,11,int(f.trips));
    if (f.flow<0) strcpy(tmp,"-");
    else snprintf(tmp,sizeof(tmp),"%d%%",f.flow);
    text(375-int(strlen(tmp))*9/2,11,tmp,true);
    if (s.mode==Mode::Running) {
        for (int i=0; i<12; ++i) {
            if (!f.hidden[i]) continue;
            blit(bx[i]-13,by[i]-10,26,20,backlog,26);
            number(bx[i],by[i]-9,f.hidden[i]);
        }
    }
    if (s.mode==Mode::Paused || s.mode==Mode::Finished) {
        // Lower contrast behind the panel. Each pass starts with a clean map.
        for (int y=0;y<Height;++y) {
            auto* row=image+y*Width;
            tj_blend565(row,row,shade,Width,17);
        }
    }
    if (s.mode==Mode::Ready) {
        blit(127,radial ? 223 : 169,226,32,hint,226);
    } else if (s.mode==Mode::Paused) {
        blit(64,31,352,210,pausePanel,352);
        number(184,145,f.score,true);
        number(344,145,s.best(),true);
        number(VolumeBar::Number,110,s.volume,true);
        for (int i=0;i<s.volume;++i) {
            const int x=VolumeBar::Left+VolumeBar::Step*i+1;
            for (int y=0;y<16;++y) {
                const int inset=(y==0 || y==15) ? 1 : 0;
                for (int dx=inset;dx<9-inset;++dx)
                    image[(VolumeBar::Top+y)*Width+x+dx]=0x67b8;
            }
        }
        // A bright thumb makes the drag target visible at either endpoint.
        const int thumb=VolumeBar::Left+VolumeBar::Step*s.volume;
        for (int y=-11;y<=11;++y) {
            const int n=(y==-11 || y==11) ? 1 : (y==-10 || y==10) ? 2 : 3;
            for (int dx=-n;dx<=n;++dx) image[(119+y)*Width+thumb+dx]=0xffff;
        }
    } else if (s.mode==Mode::Finished) {
        blit(64,21,352,230,endPanel,352);
        if (s.newBest) blit(79,30,203,31,personalBest,203);
        blit(283,29,112,32,ratingBadges+rating(f.score,s.city)*112*32,112);
        number(131,87,int(f.trips),true);
        number(240,87,f.score,true);
        number(349,87,s.best(),true);
        snprintf(tmp,sizeof(tmp),"%02u:%02u",unsigned((f.tick/1200)%100),unsigned((f.tick/20)%60));
        text(111,129,tmp);
        snprintf(tmp,sizeof(tmp),"%u%%",unsigned(f.roundFlow));
        text(240-int(strlen(tmp))*9/2,129,tmp);
        number(349,129,f.longestWait);
        number(167,157,call.rescues,true);
        number(207,157,call.calls);
        number(343,157,call.rescues*Response::Bonus,true);
    } else if (f.countdown>0) {
        blit(140,170,200,32,f.overloaded ? overload : warning,200);
        number(251,177,f.countdown);
    }
    return image;
}
} // namespace Renderer
