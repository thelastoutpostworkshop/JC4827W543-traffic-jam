#pragma once
#include "../asm/Kernels.h"

// Immutable once submitted to the LCD task. All windows share one
// contiguous pixel buffer. Adjacent rows of equal width can travel in
// one QSPI transaction. At most 15 disjoint runs fit in 30 tile bits.
struct Transfer {
    struct Window { uint16_t x,y,w,h; };
    static constexpr int Width=480,Height=272;
    static constexpr int Capacity=(Width/32)*(Height/16);
    Window windows[Capacity];
    int count;

    void pack(uint16_t* dst,const uint16_t* image,const uint32_t* rows) {
        count=0;
        if (!rows) {
            windows[count++]={0,0,Width,Height};
            tj_copy(dst,image,Width*Height);
            return;
        }
        for (int row=0;row<Height/16;++row) {
            uint32_t bits=rows[row]&0x3fffffffu;
            while (bits) {
                const int left=__builtin_ctz(bits);
                const int n=__builtin_ctz(~(bits>>left));
                const int x=16*left,w=16*n,y=16*row;
                if (count && windows[count-1].x==x && windows[count-1].w==w &&
                    windows[count-1].y+windows[count-1].h==y)
                    windows[count-1].h+=16;
                else windows[count++]={uint16_t(x),uint16_t(y),uint16_t(w),16};
                if (w==Width) tj_copy(dst,image+y*Width,w*16);
                else for (int k=0;k<16;++k)
                    tj_copy(dst+k*w,image+(y+k)*Width+x,w);
                dst+=16*w;
                bits&=~(((1u<<n)-1)<<left);
            }
        }
    }
};
