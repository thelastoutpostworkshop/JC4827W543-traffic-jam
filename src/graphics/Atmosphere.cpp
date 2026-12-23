#include "Atmosphere.h"
#include "../asm/Blend.h"
#include "../asm/Kernels.h"
#include "../asm/Orbit.h"
#include <esp_heap_caps.h>

namespace Atmosphere {
namespace {
#include "Night.h"
constexpr int Width=480,Height=272,Pixels=Width*Height,Top=38,Rows=Height/16;
static_assert(sizeof(nightPixels)==CityCount*Width*(Height-Top));
static_assert(sizeof(nightPalette)==CityCount*256*sizeof(uint16_t));

// Ordered by Weather::lightKey(). Only one city's skies are resident.
const uint16_t* colors[5];
uint16_t* store;
int levels[Rows],cursor;

struct Spot { int8_t x,y,strength; };
struct Beam {
    Bounds box;
    int n;
    Spot bulbs[4],points[256];
};
Beam* lights;
int mag(int n) { return n<0 ? -n : n; }
int clamp(int n,int top) { return n<0 ? 0 : n>top ? top : n; }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((clamp(r,31)<<11)|(clamp(g,63)<<5)|clamp(b,31));
}

// Project each pixel back into car coordinates once, at startup. The two
// forward cones widen as they dim. A shorter pair trails the brake lamps.
void buildBeams() {
    for (int h=0;h<32;++h) {
        Beam& b=lights[h];
        b.n=0;
        const auto p=orbitTable[8*h];
        int left=-10,right=9,top=-10,bottom=9;
        for (int k=0;k<4;++k) {
            const int x=k<2 ? 7 : -7,y=k%2 ? 2 : -2;
            auto round=[](int v) { return int8_t((v+(v<0 ? -896 : 896))/1792); };
            b.bulbs[k]={round(x*p.x-y*p.y),round(y*p.x+x*p.y),0};
        }
        for (int y=-21;y<=21;++y) for (int x=-21;x<=21;++x) {
            const int u=(p.x*x+p.y*y)/224, v=mag((p.x*y-p.y*x)/224);
            const bool front=u>0;
            const int d=mag(u)-56;
            if (d<0 || d>=(front ? 104 : 44)) continue;
            const int width=front ? 13+d/4 : 14;
            const int edge=width-mag(v-17);
            if (edge<=0) continue;
            const int strength=front ? (edge*(104-d)*19/width+52)/104 :
                                      (edge*(44-d)*15/width+22)/44;
            if (!strength || b.n>=256) continue;
            b.points[b.n++]={int8_t(x),int8_t(y),int8_t(front ? strength : -strength)};
            if (x<left) left=x;
            if (y<top) top=y;
            if (x>right) right=x;
            if (y>bottom) bottom=y;
        }
        b.box={int8_t(left),int8_t(top),int8_t(right-left+1),int8_t(bottom-top+1)};
    }
}

// Protect the text, pause glyph and status chips. The little gaps between
// them show the same changing sky as the rest of the map.
bool hud(int x,int y) {
    const int dy=mag(y-20);
    if (dy>15) return false;
    constexpr int centers[]={22,118,170,416,458};
    for (int center : centers) {
        const int dx=x-center;
        if (dx*dx+dy*dy<=225) return true;
    }
    return (x>=22 && x<=118) || (x>=170 && x<=416);
}

uint16_t golden(uint16_t day,uint16_t night,int y) {
    // Warm sun on the rooftops and street lighting starting to show
    // through long plum shadows, with a cooler foreground.
    const int r=day>>11,g=day>>5&63,b=day&31;
    const int gold=(Height-y)*4/Height;
    const int glow=(night>>11)>r+4 ? 8 : 0;
    const auto warm=rgb((r*23+g+16)/32+gold+3,(g*21+16)/32+2,(b*17+16)/32+5);
    return glow ? mix(warm,night,glow) : warm;
}
uint16_t wet(uint16_t color,bool dark,bool asphalt,int x,int y) {
    const int r=color>>11,g=color>>5&63,b=color&31;
    // Cool cloud cover, with long blue highlights broken by ripples on
    // asphalt. The texture is fixed to the ground as vehicles move.
    const int texture=((x/5)*73+y*157+(x*y>>6))&31;
    const int shine=asphalt ? (texture>=28 ? 2 : 1) : 0;
    if (dark) return rgb(r+shine/2,g+shine*2+1,b+shine+2);
    return rgb((r*20+16)/32+shine,(g*23+16)/32+shine*2+1,(b*26+16)/32+shine+4);
}
}

bool begin() {
    store=static_cast<uint16_t*>(heap_caps_malloc(4*Pixels*2,MALLOC_CAP_SPIRAM));
    lights=static_cast<Beam*>(heap_caps_malloc(32*sizeof(Beam),MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!store || !lights) return false;
    buildBeams();
    return true;
}

void load(City city,const uint16_t* day,uint16_t* map) {
    auto* rain=store;
    auto* dusk=rain+Pixels;
    auto* night=dusk+Pixels;
    auto* storm=night+Pixels;
    colors[0]=rain; colors[1]=day; colors[2]=dusk; colors[3]=night; colors[4]=storm;
    const auto* index=nightPixels[int(city)];
    const auto* palette=nightPalette[int(city)];
    // Reflect illuminated windows and streetlamps on the pavement below.
    // Track the last bright source on each column during the initial scan.
    struct Source { uint16_t lamp; uint8_t distance; };
    static Source glow[Width];
    for (auto& s:glow) s.distance=24;
    for (int i=0;i<Pixels;++i) {
        const uint16_t d=day[i];
        const int y=i/Width,x=i%Width;
        if (y<Top && hud(x,y)) {
            rain[i]=dusk[i]=night[i]=storm[i]=d;
            continue;
        }
        const int r=d>>11,g=d>>5&63,b=d&31;
        const bool asphalt=r<10 && b>r && b<16 && g>=2*r && g<2*r+10;
        const uint16_t n=y<Top ? rgb(r/4,g/4+2,b/3+4) : palette[index[i-Top*Width]];
        night[i]=n;
        dusk[i]=golden(d,n,y);
        rain[i]=wet(d,false,asphalt,x,y);
        storm[i]=wet(n,true,asphalt,x,y);
        auto& light=glow[x];
        if (y>=Top && ((n>>5)&63)>=34 && ((n>>11)>=18 || (n&31)>=25)) {
            light.lamp=n;
            light.distance=0;
        } else if (light.distance<24) {
            ++light.distance;
            if (asphalt) {
                const int ripple=8+(((x/3)*41+y*17)&15);
                storm[i]=mix(storm[i],light.lamp,ripple*(24-light.distance)/36);
            }
        }
    }
    tj_copy(map,day,Pixels);
    for (int& key:levels) key=0;
    cursor=0;
}

uint32_t update(int key,bool finish,uint16_t* map) {
    // Spread each 1/32 fade step over up to five presentation frames. A map
    // switch, pause or large time jump resolves all strips immediately.
    const int lo=(key+32)/32, level=(key+32)%32;
    const int limit=finish || mag(levels[cursor]-key)>1 ? Rows : 4;
    uint32_t dirty=0;
    int done=0;
    for (int k=0;k<Rows && done<limit;++k) {
        const int row=cursor;
        cursor=(cursor+5)%Rows;
        if (levels[row]==key) continue;
        const int n=Width*16,at=row*n;
        if (!level) tj_copy(map+at,colors[lo]+at,n);
        else tj_blend565(map+at,colors[lo]+at,colors[lo+1]+at,n,level);
        levels[row]=key;
        dirty|=1u<<row;
        ++done;
    }
    return dirty;
}

Bounds footprint(int h) { return lights[h].box; }
void beams(uint16_t* image,int x,int y,int h,bool brake,Weather w) {
    const Beam& b=lights[h];
    const int light=w.headlights();
    for (int i=0;i<b.n;++i) {
        const Spot p=b.points[i];
        const int ax=x+p.x,ay=y+p.y;
        if (unsigned(ax)>=Width || ay<Top || ay>=Height) continue;
        const bool front=p.strength>0;
        int power=mag(p.strength)*light;
        if (!front && !brake) power/=3;
        if (w.rain && ((ax+ay*3)&3)==0) power+=w.rain*3;
        auto& pixel=image[ax+ay*Width];
        pixel=mix(pixel,front ? 0xffb9 : 0xf904,(power+16)/32);
    }
}
void lamps(uint16_t* image,int x,int y,int h,int intensity) {
    for (int k=0;k<4;++k) {
        const auto point=lights[h].bulbs[k];
        const int ax=x+point.x,ay=y+point.y;
        if (unsigned(ax)>=Width || ay<Top || ay>=Height) continue;
        auto& pixel=image[ax+ay*Width];
        pixel=mix(pixel,k<2 ? 0xfffe : 0xf963,intensity);
    }
}

// A compact weather symbol occupies the spare end of the district chip.
// Dispatch banners replace the entire chip while a call is in progress.
void badge(uint16_t* image,Weather w) {
    auto dot=[&](int x,int y,uint16_t c) { image[(20+y)*Width+116+x]=c; };
    const bool dark=w.night>=16;
    if (w.rain) {
        for (int y=-6;y<=2;++y) for (int x=-7;x<=7;++x) {
            const int row=(y+1)*(y+1);
            if (x*x+(y+2)*(y+2)<=17 || (mag(x)-4)*(mag(x)-4)+row<=9)
                dot(x,y,y<0 ? 0xe79f : 0xb69e);
        }
        for (int x=-4;x<=4;x+=4) {
            dot(x,4,0x477f);
            dot(x-1,5,0x477f);
            dot(x-1,6,0x477f);
        }
        return;
    }
    const uint16_t tint=dark ? 0xffda : w.sunset>=16 ? 0xfc87 : 0xfe07;
    for (int y=-7;y<=7;++y) for (int x=-7;x<=7;++x) {
        const int d=x*x+y*y;
        if (dark) {
            if ((x+1)*(x+1)+y*y<=37 && (x-2)*(x-2)+(y+3)*(y+3)>30) dot(x,y,tint);
        } else if (d<=15 || (d>=30 && d<=49 && (!x || !y || mag(x)==mag(y)))) dot(x,y,tint);
    }
    if (dark) { dot(4,-5,0xffff); dot(6,-2,0xad9c); }
}
} // namespace Atmosphere
