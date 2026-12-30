#ifndef CORBITA_BOOTINFO_H
#define CORBITA_BOOTINFO_H

/*
 * Shared between the UEFI loader (arch/x64/boot/boot.c) and the kernel
 * (kernel/main.c). Only plain unsigned types are used so the header can be
 * included by both freestanding environments.
 */

#define CORBITA_BOOTINFO_MAGIC 0x4F494243u /* "CBIO" in little-endian memory */
#define CORBITA_BOOTINFO_VERSION 1u

#define CORBITA_PIXEL_RGB_RESERVED 0u
#define CORBITA_PIXEL_BGR_RESERVED 1u
#define CORBITA_PIXEL_BITMASK 2u
#define CORBITA_PIXEL_BLT_ONLY 3u

typedef struct {
    unsigned int Magic;
    unsigned int Version;
    unsigned long long KernelEntry;
    unsigned long long StackTop;
    unsigned long long FrameBufferBase;
    unsigned long long FrameBufferSize;
    unsigned int HorizontalResolution;
    unsigned int VerticalResolution;
    unsigned int PixelsPerScanLine;
    unsigned int PixelFormat;
    unsigned int RedMask;
    unsigned int GreenMask;
    unsigned int BlueMask;
    unsigned int Reserved;
} CORBITA_BOOT_INFO;

typedef char corbita_bootinfo_size_must_be_72[
    (sizeof(CORBITA_BOOT_INFO) == 72) ? 1 : -1
];

#endif
