/* rear_lcd_60fps_trampoline.S — ILCE-6400 FW 2.00 (2019/2021 Universal).
 * Replays 14-byte prologue of libbackup.so Backup_read (+0x1204) and bridges to viewUnified2.so helpers.
 * Zero libObj.so dependencies -> 100% universal across 2019 & 2021 hardware revisions!
 */
.syntax unified
.thumb

#ifdef TARGET_A6100
#define BACKUP_READ_RESUME_VA   0x0407b213
#define GET_MOUNT_ADAPTER_VA    0x153c2589
#define GET_PANEL_OUT_DEV_VA    0x1551b351
#define SET_EE_FPS_NO_ADP_VA    0x15519ed1
#else
#define BACKUP_READ_RESUME_VA   0x0401f213
#define GET_MOUNT_ADAPTER_VA    0x15890fe1
#define GET_PANEL_OUT_DEV_VA    0x159e9e21
#define SET_EE_FPS_NO_ADP_VA    0x159e89a1
#endif

.balign 4
.global rlcd_orig_backup_read
.hidden rlcd_orig_backup_read
.thumb_func
rlcd_orig_backup_read:
    push {r7, lr}
    sub sp, #0x10
    add r7, sp, #8
    add.w r3, r7, #8
    mov.w r2, #-1
    nop
    ldr.w pc, [pc, #0]
    .word BACKUP_READ_RESUME_VA

.balign 4
.global rlcd_get_mount_adapter_type
.hidden rlcd_get_mount_adapter_type
.thumb_func
rlcd_get_mount_adapter_type:
    ldr.w pc, [pc, #0]
    .word GET_MOUNT_ADAPTER_VA

.balign 4
.global rlcd_get_panel_out_device
.hidden rlcd_get_panel_out_device
.thumb_func
rlcd_get_panel_out_device:
    ldr.w pc, [pc, #0]
    .word GET_PANEL_OUT_DEV_VA

.balign 4
.global rlcd_set_ee_fps_no_adapter
.hidden rlcd_set_ee_fps_no_adapter
.thumb_func
rlcd_set_ee_fps_no_adapter:
    ldr.w pc, [pc, #0]
    .word SET_EE_FPS_NO_ADP_VA

.section .note.GNU-stack,"",%progbits
