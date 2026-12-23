// ESP32-S3 Xtensa LX7, windowed ABI.
// a2 = stereo output, a3 = codes, a4 = PCM table, a5 = count, a6 = gain.
#if defined(__XTENSA__) || defined(__xtensa__)
    .section .text.tj_street, "ax", @progbits
    .align 4
    .global tj_street
    .type tj_street, @function
tj_street:
    entry   a1, 32
    beqz    a5, .Lstreet_done
    l8ui    a8, a3, 0
    movi    a7, 0x55
    addx2   a8, a8, a4
    slli    a9, a7, 8
    l16si   a8, a8, 0
    or      a7, a7, a9          // 0x5555 = floor(65536/3)
    loopnez a5, .Lstreet_done
    l8ui    a9, a3, 1
    mull    a10, a8, a6         // current sample times Q15 gain
    addx2   a9, a9, a4
    l16si   a9, a9, 0
    srai    a11, a10, 15
    sub     a12, a9, a8
    mull    a12, a12, a7
    s16i    a11, a2, 0
    srai    a12, a12, 16        // signed step between output frames
    mull    a12, a12, a6
    s16i    a11, a2, 2
    add     a10, a10, a12       // keep precision until each frame is ready
    add     a11, a10, a12
    srai    a10, a10, 15
    srai    a11, a11, 15
    s16i    a10, a2, 4
    s16i    a10, a2, 6
    s16i    a11, a2, 8
    s16i    a11, a2, 10
    mov     a8, a9              // reuse the next sample on the next pass
    addi    a3, a3, 1
    addi    a2, a2, 12
.Lstreet_done:
    retw
    .size tj_street, .-tj_street
#endif
