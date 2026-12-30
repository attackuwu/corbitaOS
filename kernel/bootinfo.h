#ifndef CORBITA_BOOTINFO_H
#define CORBITA_BOOTINFO_H

/*
 * Общий заголовок для UEFI-загрузчика (arch/x64/boot/boot.c), ядра и
 * ABI пользовательского пространства. Используются только обычные
 * беззнаковые типы, чтобы заголовок подключался в обоих freestanding-окружениях.
 */

#define CORBITA_BOOTINFO_MAGIC 0x4F494243u /* "CBIO" в памяти little-endian */
#define CORBITA_BOOTINFO_VERSION 2u

#define CORBITA_PIXEL_RGB_RESERVED 0u
#define CORBITA_PIXEL_BGR_RESERVED 1u
#define CORBITA_PIXEL_BITMASK 2u
#define CORBITA_PIXEL_BLT_ONLY 3u

/* Типы памяти UEFI, скопированные из спецификации прошивки. */
#define CORBITA_MEMORY_CONVENTIONAL 7u
#define CORBITA_MEMORY_LOADER_CODE 1u
#define CORBITA_MEMORY_LOADER_DATA 2u
#define CORBITA_MEMORY_BOOT_SERVICES_CODE 3u
#define CORBITA_MEMORY_BOOT_SERVICES_DATA 4u
#define CORBITA_MEMORY_MMIO 11u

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
    /* Снимок карты памяти UEFI (массив дескрипторов, шаг в байтах). */
    unsigned long long MemoryMapAddress;
    unsigned int MemoryMapCount;
    unsigned int MemoryMapDescriptorSize;
} CORBITA_BOOT_INFO;

typedef char corbita_bootinfo_size_must_be_88[
    (sizeof(CORBITA_BOOT_INFO) == 88) ? 1 : -1
];

#endif
