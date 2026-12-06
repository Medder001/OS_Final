    .section .text.boot
    .global _start
_start:
    csrci sstatus, 2      # Enable scheduling only on return to user mode.
    la t0, __bss_start
    la t1, __bss_end      # Was: la t0, __bss_end
1:  bgeu t0, t1, 2f
    sw   zero, 0(t0)
    addi t0, t0, 4
    j    1b
2:  la   t0, kernel_id_hart
    sw   a0, 0(t0)
    la   t0, kernel_ptr_dtb
    sw   a1, 0(t0)
    la   sp, __kstack_top
    call kernel_init
3:  j    3b
    .text
    .global sbi_ecall
    .global o5_ecall

sbi_ecall:
o5_ecall:
    ecall
    ret

    .global timer_get
timer_get:
    rdtimeh a2
    rdtime a0
    rdtimeh a1
    bne a1, a2, timer_get
    ret

    .global user_init
user_init:
    la t0, user_trap
    csrw stvec, t0
    li t0, 32
    csrs sie, t0
    j restore_user

# sscratch points to the running process's trap_frame_t. Kernel code runs
# with interrupts masked on a shared stack and never sleeps on that stack.
    .balign 4
user_trap:
    csrrw sp, sscratch, sp
    .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    sw x\n, 4*\n(sp)
    .endr
    csrr t0, sscratch
    sw t0, 8(sp)
    csrr t0, sepc
    sw t0, 128(sp)
    csrr t0, sstatus
    sw t0, 132(sp)
    li t1, 0x6000       # FS field
    and t0, t0, t1
    beqz t0, 1f
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    fsd f\n, 136+8*\n(sp)
    .endr
    frcsr t0
    sw t0, 392(sp)
1:
    csrr a0, scause
    csrr a1, stval
    la sp, __kstack_top
    call kernel_user_trap

# a0 points to the selected process's saved frame.
restore_user:
    mv sp, a0
    csrw sscratch, sp
    lw t0, 128(sp)
    csrw sepc, t0
    lw t0, 132(sp)
    csrw sstatus, t0
    li t1, 0x6000
    and t0, t0, t1
    beqz t0, 1f
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    fld f\n, 136+8*\n(sp)
    .endr
    lw t0, 392(sp)
    fscsr t0
1:
    .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lw x\n, 4*\n(sp)
    .endr
    lw sp, 8(sp)
    sret
