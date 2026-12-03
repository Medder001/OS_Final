#pragma once

#define MEM_BASE        0x80000000U
#define MEM_SIZE        0x08000000U

#define SBI_BASE        0x80000000U
#define SBI_SIZE        0x00100000U

#define BOOT_BASE       0x80100000U
#define BOOT_SIZE       0x00300000U

#define KERNEL_BASE     0x80400000U
#define KERNEL_SIZE     0x00C00000U

#define SYS_BASE        MEM_BASE
#define SYS_SIZE        0x01000000U

#define RAMDISK_SIZE    0x04000000U
#define RAMDISK_BASE    (MEM_BASE + MEM_SIZE - RAMDISK_SIZE)

#define USER_BASE       0x81000000U
#define USER_SIZE       0x03000000U

#define PAGE_SIZE       0x1000U
#define SLOT_SIZE       0x10000U

#define PROGRAM_A       RAMDISK_BASE
#define PROGRAM_B       (RAMDISK_BASE + SLOT_SIZE)
#define PROGRAM_COUNT   2
#define PROCESS_COUNT   5
#define STACK_SIZE      0x1000U
#define CHUNK_SIZE      (SLOT_SIZE + STACK_SIZE)