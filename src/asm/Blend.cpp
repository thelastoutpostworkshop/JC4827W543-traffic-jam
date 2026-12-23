#include "Blend.h"

#if !defined(__XTENSA__) && !defined(__xtensa__)
extern "C" void tj_blend565(uint16_t* dst,const uint16_t* a,const uint16_t* b,
                           uint32_t count,uint32_t level) {
    constexpr uint32_t mask=0x07e0f81fu;
    for (uint32_t i=0;i<count;++i) {
        const uint32_t x=(a[i]*0x10001u)&mask;
        const uint32_t y=(b[i]*0x10001u)&mask;
        const uint32_t sum=x*(32-level)+y*level+0x02008010u;
        const uint32_t rgb=(sum>>5)&mask;
        dst[i]=uint16_t(rgb|(rgb>>16));
    }
}
#endif

#if TJ_TEST
namespace {
uint16_t reference565(uint16_t a,uint16_t b,unsigned level) {
    auto channel=[=](unsigned shift,unsigned mask) {
        const unsigned x=(a>>shift)&mask, y=(b>>shift)&mask;
        return ((x*(32-level)+y*level+16)/32)<<shift;
    };
    return uint16_t(channel(11,31)|channel(5,63)|channel(0,31));
}
}

bool blendTest() {
    constexpr unsigned sizes[]={0,1,2,3,16,31,32,33};
    constexpr uint16_t colors[]={0,0xffff,0xf800,0x07e0,0x001f,0xffdf,0x0821,0x1234};
    alignas(4) uint16_t a[40],b[40],dst[40],original[40];
    for (unsigned level=0;level<=32;++level) {
        for (unsigned pattern=0;pattern<8;++pattern) {
            const unsigned left=2+(pattern&1),right=2+((pattern>>1)&1);
            const unsigned out=2+((pattern>>2)&1);
            for (unsigned n:sizes) {
                for (unsigned i=0;i<40;++i) {
                    original[i]=a[i]=i<12 ? colors[i%8] : uint16_t(i*3947+pattern*437);
                    b[i]=i<12 ? colors[(i+pattern+1)%8] : uint16_t(i*11783+level*127);
                    dst[i]=0xa55a;
                }
                tj_blend565(dst+out,a+left,b+right,n,level);
                tj_blend565(a+left,a+left,b+right,n,level);
                for (unsigned i=0;i<40;++i) {
                    const bool written=i>=out && i<out+n;
                    const bool inPlace=i>=left && i<left+n;
                    if (!written && dst[i]!=0xa55a) return false;
                    if (!inPlace && a[i]!=original[i]) return false;
                }
                for (unsigned i=0;i<n;++i) {
                    const auto expected=reference565(original[left+i],b[right+i],level);
                    if (dst[out+i]!=expected || a[left+i]!=expected) return false;
                }
            }
        }
    }
    return true;
}
#endif
