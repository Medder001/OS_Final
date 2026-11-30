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

_Static_assert(USER_BASE + USER_SIZE == RAMDISK_BASE);
_Static_assert(SYS_BASE + SYS_SIZE == USER_BASE);
_Static_assert(RAMDISK_BASE + RAMDISK_SIZE == MEM_BASE + MEM_SIZE);
_Static_assert(USER_BASE % PAGE_SIZE == 0);
_Static_assert(USER_SIZE % PAGE_SIZE == 0);
_Static_assert(RAMDISK_BASE % PAGE_SIZE == 0);
_Static_assert(SBI_SIZE + BOOT_SIZE + KERNEL_SIZE == SYS_SIZE);
_Static_assert(BOOT_BASE == SBI_BASE + SBI_SIZE);