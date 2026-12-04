.syntax unified
.thumb
.section .text

#ifdef TARGET_A6100
/* ILCE-6100 FW 1.00 viewUnified2.so (base 0x15116000) */
#define CS_ACTION_TBH_VA   0x156e7bb2
#define CS_OPEN_RESUME_VA  0x156e72f9
#define CS_GET_STATE_VA    0x1526ec55
#define CS_EXIT_RESUME_VA  0x156e6605
#define CS_S2M_HI_VA       0x156e537d
#define CS_S2M_TBB_VA      0x156e52d6
#define CS_BOOT_RESUME_VA  0x156e6939
#define CS_BOOT_FAIL_VA    0x156e6957
#define CS_IS_INH_VA       0x156e68f7
#else
#define CS_ACTION_TBH_VA   0x15bb659a
#define CS_OPEN_RESUME_VA  0x15bb5ce1
#define CS_GET_STATE_VA    0x1573e2f5
#define CS_EXIT_RESUME_VA  0x15bb4ff1
#define CS_S2M_HI_VA       0x15bb3d6b
#define CS_S2M_TBB_VA      0x15bb3cc2
#define CS_BOOT_RESUME_VA  0x15bb5325
#define CS_BOOT_FAIL_VA    0x15bb5343
#define CS_IS_INH_VA       0x15bb52e3
#endif

/* 1. Trampoline for ViewCreativeStyle::Action @ viewUnified2.so+0x5d058c (ref 0x15bb658c).
 * Original 12 bytes: b0b5 0446 00af 1329 63d8 dfe8
 *   push {r4,r5,r7,lr}; mov r4,r0; add r7,sp,#0; cmp r1,#0x13; bhi +0x5d065e; tbh [pc, r1, lsl #1]
 * The tbh halfword table starts at +0x5d059a (past the 12-byte hook patch!).
 */
.balign 4
.global live_orig_cs_action
.hidden live_orig_cs_action
.thumb_func
live_orig_cs_action:
    push {r4, r5, r7, lr}
    mov r4, r0
    add r7, sp, #0
    cmp r1, #0x13
    bhi .L_cs_action_ret
    ldr r3, .L_cs_action_tbh
    ldrh r2, [r3, r1, lsl #1]
    add r3, r3, r2, lsl #1
    orr r3, r3, #1
    bx r3
.L_cs_action_ret:
    pop {r4, r5, r7, pc}
.balign 4
.L_cs_action_tbh:
    .word CS_ACTION_TBH_VA

/* 2. Trampoline for ViewCreativeStyle::OpenState (vt[65]) @ viewUnified2.so+0x5cfcd4 (ref 0x15bb5cd4).
 * Original 12 bytes: b0b5 00af 0446 0d46 88f70af3
 *   push {r4,r5,r7,lr}; add r7,sp,#0; mov r4,r0; mov r5,r1; bl #0x1582f4
 */
.balign 4
.global live_orig_cs_open
.hidden live_orig_cs_open
.thumb_func
live_orig_cs_open:
    push {r4, r5, r7, lr}
    add r7, sp, #0
    mov r4, r0
    mov r5, r1
    ldr r3, .L_cs_get_state
    blx r3
    ldr.w pc, [pc, #0]
    .word CS_OPEN_RESUME_VA
.balign 4
.L_cs_get_state:
    .word CS_GET_STATE_VA

/* 3. Trampoline for ViewCreativeStyle::Exit (vt[57]) @ viewUnified2.so+0x5cefe4 (ref 0x15bb4fe4).
 * Original 12 bytes: b0b5 0446 00af d0f84001 2146
 *   push {r4,r5,r7,lr}; mov r4,r0; add r7,sp,#0; ldr.w r0,[r0,#0x140]; mov r1,r4
 */
.balign 4
.global live_orig_cs_exit
.hidden live_orig_cs_exit
.thumb_func
live_orig_cs_exit:
    push {r4, r5, r7, lr}
    mov r4, r0
    add r7, sp, #0
    ldr.w r0, [r0, #0x140]
    mov r1, r4
    ldr.w pc, [pc, #0]
    .word CS_EXIT_RESUME_VA

/* 4. Trampoline for ViewCreativeStyle::styleToMenuId @ viewUnified2.so+0x5cdcb4 (ref 0x15bb3cb4).
 * Original 12 bytes: 98b5 0c46 00af 062a 55d8 dfe8
 *   push {r3,r4,r7,lr}; mov r4,r1; add r7,sp,#0; cmp r2,#6; bhi +0x5cdd6a; tbb [pc, r2]
 * The tbb byte table starts at +0x5cdcc2 (past the 12-byte hook patch!).
 */
.balign 4
.global live_orig_style_to_menu_id
.hidden live_orig_style_to_menu_id
.thumb_func
live_orig_style_to_menu_id:
    push {r3, r4, r7, lr}
    mov r4, r1
    add r7, sp, #0
    cmp r2, #6
    bhi .L_s2m_hi
    ldr r3, .L_s2m_tbb
    ldrb r2, [r3, r2]
    add r3, r3, r2, lsl #1
    orr r3, r3, #1
    bx r3
.L_s2m_hi:
    ldr.w pc, [pc, #0]
    .word CS_S2M_HI_VA
.balign 4
.L_s2m_tbb:
    .word CS_S2M_TBB_VA

/* 5. Trampoline for ViewCreativeStyle::UserIsBootEnable @ viewUnified2.so+0x5cf318 (ref 0x15bb5318).
 * Original 12 bytes: b0b5 00af 0446 fff7e0ff 70b9
 *   push {r4,r5,r7,lr}; add r7,sp,#0; mov r4,r0; bl 0x5cf2e2; cbnz r0, 0x5cf342
 */
.balign 4
.global live_orig_cs_boot_enable
.hidden live_orig_cs_boot_enable
.thumb_func
live_orig_cs_boot_enable:
    push {r4, r5, r7, lr}
    add r7, sp, #0
    mov r4, r0
    ldr r3, .L_cs_is_inh
    blx r3
    cbnz r0, .L_cs_boot_fail
    ldr.w pc, [pc, #0]
    .word CS_BOOT_RESUME_VA
.L_cs_boot_fail:
    ldr.w pc, [pc, #0]
    .word CS_BOOT_FAIL_VA
.balign 4
.L_cs_is_inh:
    .word CS_IS_INH_VA

/* Emit a $t boundary so pack_mod_v2 does not merge literal words with .rodata */
.thumb_func
_live_tramp_t_sep:
    nop
    nop

.section .note.GNU-stack,"",%progbits
