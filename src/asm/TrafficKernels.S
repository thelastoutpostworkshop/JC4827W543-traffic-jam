// ESP32-S3 Xtensa LX7, windowed ABI. Ordinary .text sections use flash by default.

    .section .text.tj_step, "ax", @progbits
    .align 4
    .global tj_step
    .type tj_step, @function
tj_step:
    entry   a1, 32
    movi    a8, 0
    movi    a9, -1
    srli    a9, a9, 1
    addi    a9, a9, -8          // INT32_MAX - acceleration
    loopnez a3, .Ltj_step_end
    l32i    a4, a2, 0           // pos
    l32i    a5, a2, 4           // speed
    l32i    a6, a2, 8           // limit
    l32i    a7, a2, 12          // cruise
    min     a5, a5, a9          // Accelerate without signed overflow.
    addi    a5, a5, 8
    max     a6, a6, a4          // A limit behind the car leaves zero space.
    sub     a6, a6, a4          // Unsigned gap can span the entire signed range.
    min     a5, a5, a7
    max     a5, a5, a8
    minu    a5, a5, a6
    add     a4, a4, a5
    s32i    a5, a2, 4
    s32i    a4, a2, 0
    addi    a2, a2, 16
.Ltj_step_end:
    retw
    .size tj_step, .-tj_step

    .section .text.tj_reserve, "ax", @progbits
    .align 4
    .global tj_reserve
    .type tj_reserve, @function
tj_reserve:
    entry   a1, 32
    beqz    a5, .Ltj_denied
    blti    a4, 1, .Ltj_denied
    l32i    a6, a2, 0
    and     a7, a6, a3
    bnez    a7, .Ltj_denied
    or      a6, a6, a3
    s32i    a6, a2, 0
    movi    a2, 1
    retw
.Ltj_denied:
    movi    a2, 0
    retw
    .size tj_reserve, .-tj_reserve

    .section .text.tj_copy, "ax", @progbits
    .align 4
    .global tj_copy
    .type tj_copy, @function
tj_copy:
    entry   a1, 32
    beqz    a4, .Ltj_copy_done
    xor     a5, a2, a3
    bbsi    a5, 1, .Ltj_copy_pixels  // Differing offsets cannot align together.
    bbci    a2, 1, .Ltj_copy_words
    l16ui   a5, a3, 0                // Peel one pixel to align both rows.
    addi    a3, a3, 2
    s16i    a5, a2, 0
    addi    a2, a2, 2
    addi    a4, a4, -1
.Ltj_copy_words:
    srli    a5, a4, 3
    loopnez a5, .Ltj_copy_bulk_end
    l32i    a6, a3, 0
    l32i    a7, a3, 4
    l32i    a8, a3, 8
    l32i    a9, a3, 12
    s32i    a6, a2, 0
    s32i    a7, a2, 4
    s32i    a8, a2, 8
    s32i    a9, a2, 12
    addi    a3, a3, 16
    addi    a2, a2, 16
.Ltj_copy_bulk_end:
    extui   a5, a4, 1, 2            // Zero to three remaining pixel pairs.
    loopnez a5, .Ltj_copy_pairs_end
    l32i    a6, a3, 0
    addi    a3, a3, 4
    s32i    a6, a2, 0
    addi    a2, a2, 4
.Ltj_copy_pairs_end:
    extui   a4, a4, 0, 1
.Ltj_copy_pixels:
    loopnez a4, .Ltj_copy_done
    l16ui   a5, a3, 0
    addi    a3, a3, 2
    s16i    a5, a2, 0
    addi    a2, a2, 2
.Ltj_copy_done:
    retw
    .size tj_copy, .-tj_copy

    .section .text.tj_sprite, "ax", @progbits
    .align 4
    .global tj_sprite
    .type tj_sprite, @function
tj_sprite:
    entry   a1, 32
    // At the usual 20-pixel width the atlas is word aligned. Load two
    // RGB565 pairs at once and skip transparent pairs before extracting.
    // The destination can still start at an odd pixel. Cropped rows with
    // unaligned sources use the scalar loop, as do the final 0..3 pixels.
    bbsi    a3, 1, .Ltj_sprite_pixels
    srli    a5, a4, 2
    loopnez a5, .Ltj_sprite_groups_end
    l32i    a6, a3, 0
    l32i    a7, a3, 4
    beqz    a6, .Ltj_sprite_2
    extui   a8, a6, 0, 16
    extui   a9, a6, 16, 16
    beqz    a8, .Ltj_sprite_1
    s16i    a8, a2, 0
.Ltj_sprite_1:
    beqz    a9, .Ltj_sprite_2
    s16i    a9, a2, 2
.Ltj_sprite_2:
    beqz    a7, .Ltj_sprite_next
    extui   a8, a7, 0, 16
    extui   a9, a7, 16, 16
    beqz    a8, .Ltj_sprite_3
    s16i    a8, a2, 4
.Ltj_sprite_3:
    beqz    a9, .Ltj_sprite_next
    s16i    a9, a2, 6
.Ltj_sprite_next:
    addi    a3, a3, 8
    addi    a2, a2, 8
.Ltj_sprite_groups_end:
    extui   a4, a4, 0, 2
.Ltj_sprite_pixels:
    loopnez a4, .Ltj_sprite_done
    l16ui   a5, a3, 0
    addi    a3, a3, 2
    beqz    a5, .Ltj_sprite_skip
    s16i    a5, a2, 0
.Ltj_sprite_skip:
    addi    a2, a2, 2
.Ltj_sprite_done:
    retw
    .size tj_sprite, .-tj_sprite

    // Only the test benchmark references this original scalar loop. Keep it
    // in a separate section for the play linker's --gc-sections pass.
    .section .text.tj_sprite_scalar, "ax", @progbits
    .align 4
    .global tj_sprite_scalar
    .type tj_sprite_scalar, @function
tj_sprite_scalar:
    entry   a1, 32
    loopnez a4, .Ltj_scalar_done
    l16ui   a5, a3, 0
    addi    a3, a3, 2
    beqz    a5, .Ltj_scalar_skip
    s16i    a5, a2, 0
.Ltj_scalar_skip:
    addi    a2, a2, 2
.Ltj_scalar_done:
    retw
    .size tj_sprite_scalar, .-tj_sprite_scalar

    // Mix one 48 kHz block into the two identical I2S slots. One full
    // revolution spans 2^32, so the high byte indexes the Q15 sine table.
    // a2 buffer, a3 frames, a4 sine table, a5 phase, a6 step, a7 gain ramp.
    .section .text.tj_siren, "ax", @progbits
    .align 4
    .global tj_siren
    .type tj_siren, @function
tj_siren:
    entry   a1, 32
    l32i    a8, a7, 0
    l32i    a9, a7, 4
    movi    a14, -1
    slli    a13, a14, 15        // -32768
    sub     a14, a14, a13       //  32767
    loopnez a3, .Ltj_siren_end
    extui   a10, a5, 24, 8
    addx2   a10, a10, a4
    l16si   a11, a10, 0
    srai    a10, a8, 16
    l16si   a12, a2, 0
    mull    a11, a11, a10
    add     a5, a5, a6
    add     a8, a8, a9
    srai    a11, a11, 15
    add     a12, a12, a11
    min     a12, a12, a14
    max     a12, a12, a13
    s16i    a12, a2, 0
    s16i    a12, a2, 2
    addi    a2, a2, 4
.Ltj_siren_end:
    mov     a2, a5
    retw
    .size tj_siren, .-tj_siren
