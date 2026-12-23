// ESP32-S3 Xtensa LX7, windowed ABI. a2 = out, a3 = table, a4 = angle.
#if defined(__XTENSA__) || defined(__xtensa__)
    .section .text.tj_orbit, "ax", @progbits
    .align 4
    .global tj_orbit
    .type tj_orbit, @function
tj_orbit:
    entry   a1, 32
    extui   a5, a4, 8, 8
    extui   a4, a4, 0, 8
    addx8   a3, a5, a3
    l32i    a5, a3, 0
    l32i    a6, a3, 4
    l32i    a7, a3, 8
    l32i    a8, a3, 12

    // Interpolate both components with the same fraction. For a 56 px
    // circle the largest adjacent difference is only 44 units of 1/32 px.
    sub     a7, a7, a5
    sub     a8, a8, a6
    mull    a7, a7, a4
    mull    a8, a8, a4
    movi    a9, 128
    add     a7, a7, a9
    add     a8, a8, a9
    srai    a7, a7, 8
    srai    a8, a8, 8
    add     a5, a5, a7
    add     a6, a6, a8
    s32i    a5, a2, 0
    s32i    a6, a2, 4
    retw
    .size tj_orbit, .-tj_orbit
#endif
