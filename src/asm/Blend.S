// ESP32-S3 Xtensa LX7, windowed ABI.
// a2 = destination, a3/a4 = sources, a5 = pixel count, a6 = level (0..32).
#if defined(__XTENSA__) || defined(__xtensa__)
    .section .text.tj_blend565, "ax", @progbits
    .align 4
    .global tj_blend565
    .type tj_blend565, @function
tj_blend565:
    entry   a1, 32
    movi    a7, 32
    sub     a7, a7, a6
    // 0x07e0f81f places G, R and B at bits 21, 11 and 0 respectively.
    // Each field has five spare bits for multiplication and rounding.
    movi    a9, 0x7e1
    slli    a8, a9, 16
    sub     a8, a8, a9
    movi    a9, 0x401
    slli    a9, a9, 15
    addi    a9, a9, 16          // 0x02008010 adds half a step per field
    or      a10, a2, a3
    or      a10, a10, a4
    bbsi    a10, 1, .Lblend_pixels

    // Blend pairs with one load per source and one store. The first
    // product carries R0 B0 G1, the second R1 B1 G0. Swapping the halves
    // back after masking reconstructs both pixels in their original order.
    srli    a14, a5, 1
    ssai    16
    loopnez a14, .Lblend_pairs_end
    l32i    a10, a3, 0
    l32i    a11, a4, 0
    src     a12, a10, a10
    src     a13, a11, a11
    and     a10, a10, a8
    and     a11, a11, a8
    mull    a10, a10, a7
    mull    a11, a11, a6
    and     a12, a12, a8
    and     a13, a13, a8
    mull    a12, a12, a7
    mull    a13, a13, a6
    add     a10, a10, a11
    add     a10, a10, a9
    add     a12, a12, a13
    add     a12, a12, a9
    srli    a10, a10, 5
    srli    a12, a12, 5
    and     a10, a10, a8
    and     a12, a12, a8
    src     a12, a12, a12
    or      a10, a10, a12
    addi    a3, a3, 4
    addi    a4, a4, 4
    s32i    a10, a2, 0
    addi    a2, a2, 4
.Lblend_pairs_end:
    extui   a5, a5, 0, 1

    // A final odd pixel or any row with a halfword offset.
.Lblend_pixels:
    loopnez a5, .Lblend_end
    l16ui   a10, a3, 0
    l16ui   a11, a4, 0
    slli    a12, a10, 16
    slli    a13, a11, 16
    or      a10, a10, a12
    or      a11, a11, a13
    and     a10, a10, a8
    and     a11, a11, a8
    mull    a10, a10, a7
    mull    a11, a11, a6
    addi    a3, a3, 2
    addi    a4, a4, 2
    add     a10, a10, a11
    add     a10, a10, a9
    srli    a10, a10, 5
    and     a10, a10, a8
    extui   a11, a10, 16, 11
    or      a10, a10, a11
    s16i    a10, a2, 0
    addi    a2, a2, 2
.Lblend_end:
    retw
    .size tj_blend565, .-tj_blend565
#endif
