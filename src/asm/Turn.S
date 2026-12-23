// ESP32-S3 Xtensa LX7, windowed ABI. a2 = output, a3 = samples, a4 = phase.
    .section .text.tj_turn, "ax", @progbits
    .align 4
    .global tj_turn
    .type tj_turn, @function
tj_turn:
    entry   a1, 32
    movi    a5, 1024
    minu    a4, a4, a5
    srli    a6, a4, 6
    extui   a4, a4, 0, 6
    addx8   a3, a6, a3
    l32i    a5, a3, 0
    l32i    a6, a3, 4
    beqz    a4, .Ltj_turn_store     // Exact knot, including the last sample.
    l32i    a7, a3, 8
    l32i    a8, a3, 12

    // Split each endpoint into 64*q + r before subtracting. This preserves
    // the high bits even when the signed endpoints span the full int32 range.
    // result = start + (q1-q0)*f + floor(((r1-r0)*f + 32) / 64)
    srai    a9, a5, 6
    srai    a10, a6, 6
    srai    a11, a7, 6
    srai    a12, a8, 6
    sub     a11, a11, a9
    sub     a12, a12, a10
    mull    a11, a11, a4
    mull    a12, a12, a4
    extui   a9, a5, 0, 6
    extui   a10, a6, 0, 6
    extui   a7, a7, 0, 6
    extui   a8, a8, 0, 6
    sub     a7, a7, a9
    sub     a8, a8, a10
    mull    a7, a7, a4
    mull    a8, a8, a4
    add     a5, a5, a11
    add     a6, a6, a12
    addi    a7, a7, 32
    addi    a8, a8, 32
    srai    a7, a7, 6
    srai    a8, a8, 6
    add     a5, a5, a7
    add     a6, a6, a8
.Ltj_turn_store:
    s32i    a5, a2, 0
    s32i    a6, a2, 4
    retw
    .size tj_turn, .-tj_turn
