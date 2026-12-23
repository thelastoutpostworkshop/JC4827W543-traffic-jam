#include "Street.h"

#if !defined(__XTENSA__) && !defined(__xtensa__)
extern "C" void tj_street(int16_t* stereo,const uint8_t* src,const int16_t* table,
                          uint32_t count,int32_t gain) {
    for (uint32_t i=0;i<count;++i) {
        const int a=table[src[i]], b=table[src[i+1]];
        const int step=((b-a)*21845)>>16;
        for (int j=0;j<3;++j) {
            const int16_t sample=int16_t(((a+j*step)*gain)>>15);
            stereo[0]=stereo[1]=sample;
            stereo+=2;
        }
    }
}
#endif

#if TJ_TEST
namespace {
// Arithmetic shifts round toward negative infinity, including tiny falls.
int floorRatio(int n,int d) { return n>=0 ? n/d : -1-((-1-n)/d); }
}

bool streetTest() {
    constexpr unsigned sizes[]={0,1,2,79,80};
    constexpr int gains[]={0,1,360,17900,26300};
    constexpr int16_t guard=0x6bad;
    int16_t table[256];
    for (int i=0;i<256;++i) table[i]=int16_t(i*257-32768);
    table[127]=-1;
    table[128]=0;
    table[129]=1;
    alignas(4) uint8_t src[81];
    alignas(4) int16_t dst[6*80+6];
    for (unsigned pattern=0;pattern<5;++pattern) {
        // A permutation of all codes, plus full-scale jumps and small tails.
        for (unsigned i=0;i<81;++i) src[i]=uint8_t((pattern*64+i)*73);
        if (pattern==4) {
            constexpr uint8_t edge[]={0,255,0,128,129,128,127,127,128};
            for (unsigned i=0;i<81;++i) src[i]=edge[i%9];
        }
        const unsigned first=2+(pattern&1);
        for (const auto n:sizes) for (const int gain:gains) {
            for (auto& v:dst) v=guard;
            tj_street(dst+first,src,table,n,gain);
            for (unsigned i=0;i<first;++i) if (dst[i]!=guard) return false;
            for (unsigned i=first+6*n;i<6*80+6;++i) if (dst[i]!=guard) return false;
            for (unsigned i=0;i<n;++i) {
                const int a=table[src[i]], b=table[src[i+1]];
                const int delta=floorRatio((b-a)*21845,65536);
                for (int j=0;j<3;++j) {
                    const int expected=floorRatio((a+j*delta)*gain,32768);
                    const auto* pair=dst+first+6*i+2*j;
                    if (pair[0]!=expected || pair[1]!=expected) return false;
                }
            }
        }
    }
    return true;
}
#endif
