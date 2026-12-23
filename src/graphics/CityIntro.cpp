#include "CityIntro.h"
#include "Atmosphere.h"
#include "../asm/Kernels.h"
#include <initializer_list>

namespace CityIntro {
namespace {
#include "IntroArt.h"
constexpr int Width=480;
constexpr int Midtown=18, Montreal=170, Paris=322, CardWidth=140;

struct Canvas {
    uint16_t* image;
    const uint16_t* base;
    uint32_t* rows;

    // Restore narrow bands, not the full 480-by-272 background. Include
    // the previous positions even when the clock advanced by a large step.
    void restore(int x,int y,int w,int h) const {
        const uint32_t mask=(1u<<((x+w+15)/16))-(1u<<(x/16));
        for (int k=y/16;k<=(y+h-1)/16;++k) rows[k]|=mask;
        for (int i=y*Width+x;i<(y+h)*Width+x;i+=Width)
            tj_copy(image+i,base+i,w);
    }

    // Soft edges on the moving artwork survive both the water and asphalt.
    template<int H,int W>
    void layer(int start,int x,int y,const uint32_t (&sprite)[H][W],int gain=32) const {
        const int left=x<start ? start-x : 0;
        const int right=x+W>start+CardWidth ? start+CardWidth-x : W;
        if (left>=right || !gain) return;
        for (int k=0;k<H;++k) {
            auto* line=image+(y+k)*Width+x;
            for (int j=left;j<right;++j) {
                const uint32_t color=sprite[k][j];
                if (color) line[j]=Atmosphere::mix(line[j],uint16_t(color),((color>>16)*gain+16)>>5);
            }
        }
    }

    void glow(int x,int y,int power,bool star=false) const {
        if (!power) return;
        for (int dy=-6;dy<=6;++dy) for (int dx=-6;dx<=6;++dx) {
            const int d=dx*dx+dy*dy;
            if (d>=36) continue;
            int intensity=(36-d)*(36-d)/65;
            if (star && (!dx || !dy)) intensity=32-d;
            else if (d<=2) intensity=32;
            auto& p=image[(y+dy)*Width+x+dx];
            p=Atmosphere::mix(p,star ? 0xfffe : d<=5 ? 0xfffc : 0xfcc1,(intensity*power+16)>>5);
        }
    }
};

// Attack, hold, release, all in milliseconds. Keep this independent of
// the simulation tick so no game clock has to run on the menu.
int pulse(int t,int start,int attack,int hold,int release) {
    t-=start;
    if (t<=0) return 0;
    if (t<attack) return 32*t/attack;
    t-=attack+hold;
    return t<=0 ? 32 : t<release ? 32*(release-t)/release : 0;
}

void midtown(Canvas c,int t) {
    c.restore(Midtown,142,CardWidth,37);
    if (t<120 || t>=7730) return;
    // Erase the parked cab in menus.js. The lanes repeat every 19 px.
    for (int i=154*Width+109;i<178*Width+109;i+=Width)
        tj_copy(c.image+i,c.base+i-3*19,46);
    if (t<1000) {
        const int dt=t-120;
        c.layer(Midtown,109+dt*dt/14000,154,cab);
    }
    if (t>=550 && t<4110) {
        // The second cab rolls up, brakes, sounds its horn, then departs.
        int x=65;
        if (t<1710) {
            const int dt=1710-t;
            x-=dt*(dt+1160)/29200;
        } else if (t>2510) {
            const int dt=t-2510;
            x+=dt<600 ? dt*dt/16400 : 22+(dt-600)*73/1000;
        }
        c.layer(Midtown,x,154,cab);
        for (const int onset:{1600,1850,2130,2370}) {
            const int level=pulse(t,onset,45,60,105);
            if (level) c.layer(Midtown,x+35,146-level/8,horn,level);
        }
    }
    if (t>=4580) {
        const int dt=7730-t;
        const int distance=dt<900 ? dt*dt/35500 : 23+(dt-900)*51/1000;
        c.layer(Midtown,109-distance,154,cab);
    }
}

void montreal(Canvas c,int t) {
    c.restore(Montreal,116,CardWidth,27);
    c.restore(191,151,36,13);
    // Cross the deck above the work zone. The two quick calls come from
    // the sedan. The lower, longer pair follows the lorry across the river.
    if (t<2250) {
        const int x=151+t*72/1000;
        c.layer(Montreal,x,133,sedan);
        const int level=pulse(t,560,40,50,110)+pulse(t,800,40,50,110);
        if (level) c.layer(Montreal,x+12,120-level/8,horn,level);
    }
    if (t>=2850 && t<6300) {
        const int x=143+(t-2850)*49/1000;
        c.layer(Montreal,x,130,lorry);
        const int level=pulse(t,4150,60,200,120)+pulse(t,4800,60,280,120);
        if (level) c.layer(Montreal,x+20,120-level/8,horn,level);
    }
    if (t>=4300 && t<6850)
        c.layer(Montreal,151+(t-4300)*63/1000,133,sedan);
    if (t<7700) {
        c.glow(197,157,pulse(t%1000,0,80,110,240));
        c.glow(220,157,pulse(t%1000,500,80,110,240));
    }
}

void paris(Canvas c,int t) {
    c.restore(380,69,46,74);
    c.restore(Paris,156,CardWidth,23);
    for (const int start:{450,4350}) {
        const int dt=t-start;
        if (dt>=0 && dt<3000) c.layer(Paris,462-dt*66/1000,156,hatch);
    }
    // A succession of four-point glints travels up the Eiffel Tower.
    constexpr int lights[][2]={{387,136},{415,126},{398,114},{405,96},{403,75}};
    if (t>=750 && t<7350) {
        const int phase=(t-750)%2200;
        const auto& p=lights[phase/440];
        c.glow(p[0],p[1],pulse(phase%440,0,115,20,290),true);
    }
}

void arrows(Canvas c,int t) {
    for (int card=0;card<3;++card) {
        const int x=134+card*152;
        c.restore(x-10,211,21,14);
        const int shift=(3*pulse(t,850+card*2650,230,100,360)+16)>>5;
        if (shift) for (int i=211*Width+x-10;i<225*Width+x-10;i+=Width)
            tj_copy(c.image+i,c.base+i-shift,21);
    }
}
} // namespace

void paint(uint16_t* image,const uint16_t* base,unsigned ms,uint32_t* rows) {
    const Canvas c{image,base,rows};
    const int t=ms<8000 ? int(ms) : 8000;
    midtown(c,t);
    montreal(c,t);
    paris(c,t);
    arrows(c,t);
}
} // namespace CityIntro
