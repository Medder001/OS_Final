ENTRY(_start)

MEMORY {
  pmem_kernel   (rwx) : ORIGIN = 0x80400000, LENGTH = 12M
  pmem_disk    (rwx) : ORIGIN = 0x84000000, LENGTH = 64M
}

SECTIONS
{
  /* Hard drive at 64 MiB */
    .app1 0x84000000 : {
        KEEP(progA.o(.text.entry))
        progA.o(.text .text.*)
        progA.o(.rodata .rodata.* .srodata .srodata.*)
    } > pmem_disk

    .app2 0x84010000 : {
        KEEP(progB.o(.text.entry))
        progB.o(.text .text.*)
        progB.o(.rodata .rodata.* .srodata .srodata.*)
    } > pmem_disk

    .kern_text : ALIGN(4) {
        *(.text.boot)
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
    } > pmem_kernel

    .kern_data : ALIGN(4) {
        *(.data .data.* .sdata .sdata.*)
    } > pmem_kernel

    .kern_bss : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > pmem_kernel

    .kern_stack (NOLOAD) : ALIGN(16) {
        . += 16K;
        __kstack_top = .;
    } > pmem_kernel

    ASSERT(SIZEOF(.app1) <= 0x10000, "program A too big")
    ASSERT(SIZEOF(.app2) <= 0x10000, "program B too big")
}
