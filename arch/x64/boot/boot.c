#include "../../../kernel/bootinfo.h"

typedef unsigned char UINT8;
typedef unsigned short UINT16;
typedef unsigned int UINT32;
typedef unsigned long long UINT64;
typedef signed long long INTN;
typedef unsigned long long UINTN;
typedef unsigned short CHAR16;
typedef signed int INT32;
typedef unsigned char BOOLEAN;
typedef void VOID;

#if defined(__GNUC__) || defined(__clang__)
#define EFIAPI __attribute__((ms_abi))
#else
#define EFIAPI
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

#define TRUE ((BOOLEAN)1)
#define FALSE ((BOOLEAN)0)

typedef UINTN EFI_STATUS;
typedef VOID *EFI_HANDLE;
typedef VOID *EFI_EVENT;
typedef UINTN EFI_TPL;
typedef UINTN EFI_EVENT_TYPE;
typedef UINT64 EFI_PHYSICAL_ADDRESS;
typedef UINT64 EFI_VIRTUAL_ADDRESS;
typedef VOID (EFIAPI *EFI_EVENT_NOTIFY)(EFI_EVENT Event, VOID *Context);

#define EFI_SUCCESS ((EFI_STATUS)0ULL)
#define EFI_LOAD_ERROR ((EFI_STATUS)0x8000000000000001ULL)
#define EFI_INVALID_PARAMETER ((EFI_STATUS)0x8000000000000002ULL)
#define EFI_UNSUPPORTED ((EFI_STATUS)0x8000000000000003ULL)
#define EFI_BAD_BUFFER_SIZE ((EFI_STATUS)0x8000000000000004ULL)
#define EFI_BUFFER_TOO_SMALL ((EFI_STATUS)0x8000000000000005ULL)
#define EFI_NOT_READY ((EFI_STATUS)0x8000000000000006ULL)
#define EFI_DEVICE_ERROR ((EFI_STATUS)0x8000000000000007ULL)
#define EFI_WRITE_PROTECTED ((EFI_STATUS)0x8000000000000008ULL)
#define EFI_OUT_OF_RESOURCES ((EFI_STATUS)0x8000000000000009ULL)
#define EFI_VOLUME_CORRUPTED ((EFI_STATUS)0x800000000000000AULL)
#define EFI_VOLUME_FULL ((EFI_STATUS)0x800000000000000BULL)
#define EFI_NO_MEDIA ((EFI_STATUS)0x800000000000000CULL)
#define EFI_MEDIA_CHANGED ((EFI_STATUS)0x800000000000000DULL)
#define EFI_NOT_FOUND ((EFI_STATUS)0x800000000000000EULL)
#define EFI_ACCESS_DENIED ((EFI_STATUS)0x800000000000000FULL)
#define EFI_NO_RESPONSE ((EFI_STATUS)0x8000000000000010ULL)
#define EFI_NO_MAPPING ((EFI_STATUS)0x8000000000000011ULL)
#define EFI_TIMEOUT ((EFI_STATUS)0x8000000000000012ULL)
#define EFI_NOT_STARTED ((EFI_STATUS)0x8000000000000013ULL)
#define EFI_ALREADY_STARTED ((EFI_STATUS)0x8000000000000014ULL)
#define EFI_ABORTED ((EFI_STATUS)0x8000000000000015ULL)

#define EFI_ERROR(Status) (((INTN)(Status)) < 0)
#define EFI_CHECK(CallExpr) do { status = (CallExpr); if (EFI_ERROR(status)) { goto cleanup; } } while (0)

#define EFI_BLACK 0x00U
#define EFI_LIGHTGRAY 0x07U
#define EFI_WHITE 0x0FU
#define EFI_TEXT_ATTR(Fg, Bg) ((UINTN)(((UINTN)(Bg) << 4) | (UINTN)(Fg)))

#define EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL 0x00000001U

#define EFI_FILE_MODE_READ 0x0000000000000001ULL
#define EFI_FILE_READ_ONLY 0x0000000000000001ULL

#define SCAN_ESC 0x0017U
#define EFI_KEY_ESC 0x001BU

#define CORBITA_KERNEL_PATH L"\\EFI\\CORBITA\\KERNEL.BIN"
#define CORBITA_KERNEL_MAX_SIZE (16ULL * 1024ULL * 1024ULL)
#define CORBITA_KERNEL_STACK_PAGES 16ULL

#define ELF_ET_EXEC 2u
#define ELF_EM_X86_64 62u
#define ELF_PT_LOAD 1u

typedef struct {
    UINT32 Data1;
    UINT16 Data2;
    UINT16 Data3;
    UINT8 Data4[8];
} EFI_GUID;

typedef struct {
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderSize;
    UINT32 CRC32;
    UINT32 Reserved;
} EFI_TABLE_HEADER;

typedef struct {
    UINT16 Year;
    UINT8 Month;
    UINT8 Day;
    UINT8 Hour;
    UINT8 Minute;
    UINT8 Second;
    UINT8 Pad1;
    UINT32 Nanosecond;
    INTN TimeZone;
    UINT8 Daylight;
    UINT8 Pad2;
} EFI_TIME;

typedef struct {
    UINT16 ScanCode;
    CHAR16 UnicodeChar;
} EFI_INPUT_KEY;

typedef enum {
    AllocateAnyPages,
    AllocateMaxAddress,
    AllocateAddress,
    MaxAllocateType
} EFI_ALLOCATE_TYPE;

typedef enum {
    EfiReservedMemoryType,
    EfiLoaderCode,
    EfiLoaderData,
    EfiBootServicesCode,
    EfiBootServicesData,
    EfiRuntimeServicesCode,
    EfiRuntimeServicesData,
    EfiConventionalMemory,
    EfiUnusableMemory,
    EfiACPIReclaimMemory,
    EfiACPIMemoryNVS,
    EfiMemoryMappedIO,
    EfiMemoryMappedIOPortSpace,
    EfiPalCode,
    EfiPersistentMemory,
    EfiMaxMemoryType
} EFI_MEMORY_TYPE;

typedef struct {
    UINT32 Type;
    EFI_PHYSICAL_ADDRESS PhysicalStart;
    EFI_VIRTUAL_ADDRESS VirtualStart;
    UINT64 NumberOfPages;
    UINT64 Attribute;
} EFI_MEMORY_DESCRIPTOR;

typedef struct {
    UINT64 Size;
    UINT64 FileSize;
    UINT64 PhysicalSize;
    EFI_TIME CreateTime;
    EFI_TIME LastAccessTime;
    EFI_TIME ModificationTime;
    UINT64 Attribute;
    CHAR16 FileName[1];
} EFI_FILE_INFO;

typedef enum {
    TimerCancel,
    TimerPeriodic,
    TimerRelative
} EFI_TIMER_DELAY;

typedef enum {
    EFI_NATIVE_INTERFACE
} EFI_INTERFACE_TYPE;

typedef enum {
    AllHandles,
    ByRegisterNotify,
    ByProtocol
} EFI_LOCATE_SEARCH_TYPE;

typedef struct {
    EFI_HANDLE AgentHandle;
    EFI_HANDLE ControllerHandle;
    UINT32 Attributes;
    UINT32 OpenCount;
} EFI_OPEN_PROTOCOL_INFORMATION_ENTRY;

typedef enum {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly,
    PixelFormatMax
} EFI_GRAPHICS_PIXEL_FORMAT;

typedef struct {
    UINT32 RedMask;
    UINT32 GreenMask;
    UINT32 BlueMask;
    UINT32 ReservedMask;
} EFI_PIXEL_BITMASK;

typedef struct {
    UINT32 Version;
    UINT32 HorizontalResolution;
    UINT32 VerticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT PixelFormat;
    EFI_PIXEL_BITMASK PixelInformation;
    UINT32 PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    UINT8 Blue;
    UINT8 Green;
    UINT8 Red;
    UINT8 Reserved;
} EFI_GRAPHICS_OUTPUT_BLT_PIXEL;

typedef enum {
    EfiBltVideoFill,
    EfiBltVideoToBltBuffer,
    EfiBltBufferToVideo,
    EfiBltVideoToVideo,
    EfiGraphicsOutputBltOperationMax
} EFI_GRAPHICS_OPERATION;

typedef struct {
    INT32 MaxMode;
    INT32 Mode;
    INT32 Attribute;
    INT32 CursorColumn;
    INT32 CursorRow;
    BOOLEAN CursorVisible;
} EFI_SIMPLE_TEXT_OUTPUT_MODE;

typedef struct _EFI_SIMPLE_TEXT_INPUT_PROTOCOL EFI_SIMPLE_TEXT_INPUT_PROTOCOL;
typedef struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
typedef struct _EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
typedef struct _EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GRAPHICS_OUTPUT_PROTOCOL;
typedef struct _EFI_LOADED_IMAGE_PROTOCOL EFI_LOADED_IMAGE_PROTOCOL;
typedef struct _EFI_DEVICE_PATH_PROTOCOL EFI_DEVICE_PATH_PROTOCOL;
typedef struct _EFI_BOOT_SERVICES EFI_BOOT_SERVICES;
typedef struct _EFI_RUNTIME_SERVICES EFI_RUNTIME_SERVICES;
typedef struct _EFI_SYSTEM_TABLE EFI_SYSTEM_TABLE;

typedef EFI_STATUS (EFIAPI *EFI_INPUT_RESET)(
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,
    BOOLEAN ExtendedVerification);

typedef EFI_STATUS (EFIAPI *EFI_INPUT_READ_KEY)(
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,
    EFI_INPUT_KEY *Key);

struct _EFI_SIMPLE_TEXT_INPUT_PROTOCOL {
    EFI_INPUT_RESET Reset;
    EFI_INPUT_READ_KEY ReadKeyStroke;
    EFI_EVENT WaitForKey;
};

typedef EFI_STATUS (EFIAPI *EFI_TEXT_RESET)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    BOOLEAN ExtendedVerification);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_STRING)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    CHAR16 *String);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_TEST_STRING)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    CHAR16 *String);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_QUERY_MODE)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    UINTN ModeNumber,
    UINTN *Columns,
    UINTN *Rows);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_SET_MODE)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    UINTN ModeNumber);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_SET_ATTRIBUTE)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    UINTN Attribute);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_CLEAR_SCREEN)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_SET_CURSOR_POSITION)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    UINTN Column,
    UINTN Row);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_ENABLE_CURSOR)(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    BOOLEAN Visible);

struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_TEXT_RESET Reset;
    EFI_TEXT_STRING OutputString;
    EFI_TEXT_TEST_STRING TestString;
    EFI_TEXT_QUERY_MODE QueryMode;
    EFI_TEXT_SET_MODE SetMode;
    EFI_TEXT_SET_ATTRIBUTE SetAttribute;
    EFI_TEXT_CLEAR_SCREEN ClearScreen;
    EFI_TEXT_SET_CURSOR_POSITION SetCursorPosition;
    EFI_TEXT_ENABLE_CURSOR EnableCursor;
    EFI_SIMPLE_TEXT_OUTPUT_MODE *Mode;
};

struct _EFI_DEVICE_PATH_PROTOCOL {
    UINT8 Type;
    UINT8 SubType;
    UINT8 Length[2];
};

typedef EFI_STATUS (EFIAPI *EFI_IMAGE_UNLOAD)(EFI_HANDLE ImageHandle);

struct _EFI_LOADED_IMAGE_PROTOCOL {
    UINT32 Revision;
    EFI_HANDLE ParentHandle;
    EFI_SYSTEM_TABLE *SystemTable;
    EFI_HANDLE DeviceHandle;
    EFI_DEVICE_PATH_PROTOCOL *FilePath;
    VOID *Reserved;
    UINT32 LoadOptionsSize;
    VOID *LoadOptions;
    VOID *ImageBase;
    UINT64 ImageSize;
    EFI_MEMORY_TYPE ImageCodeType;
    EFI_MEMORY_TYPE ImageDataType;
    EFI_IMAGE_UNLOAD Unload;
};

typedef EFI_STATUS (EFIAPI *EFI_FILE_OPEN)(
    EFI_FILE_PROTOCOL *This,
    EFI_FILE_PROTOCOL **NewHandle,
    CHAR16 *FileName,
    UINT64 OpenMode,
    UINT64 Attributes);

typedef EFI_STATUS (EFIAPI *EFI_FILE_CLOSE)(
    EFI_FILE_PROTOCOL *This);

typedef EFI_STATUS (EFIAPI *EFI_FILE_DELETE)(
    EFI_FILE_PROTOCOL *This);

typedef EFI_STATUS (EFIAPI *EFI_FILE_READ)(
    EFI_FILE_PROTOCOL *This,
    UINTN *BufferSize,
    VOID *Buffer);

typedef EFI_STATUS (EFIAPI *EFI_FILE_WRITE)(
    EFI_FILE_PROTOCOL *This,
    UINTN *BufferSize,
    VOID *Buffer);

typedef EFI_STATUS (EFIAPI *EFI_FILE_GET_POSITION)(
    EFI_FILE_PROTOCOL *This,
    UINT64 *Position);

typedef EFI_STATUS (EFIAPI *EFI_FILE_SET_POSITION)(
    EFI_FILE_PROTOCOL *This,
    UINT64 Position);

typedef EFI_STATUS (EFIAPI *EFI_FILE_GET_INFO)(
    EFI_FILE_PROTOCOL *This,
    EFI_GUID *InformationType,
    UINTN *BufferSize,
    VOID *Buffer);

typedef EFI_STATUS (EFIAPI *EFI_FILE_SET_INFO)(
    EFI_FILE_PROTOCOL *This,
    EFI_GUID *InformationType,
    UINTN BufferSize,
    VOID *Buffer);

typedef EFI_STATUS (EFIAPI *EFI_FILE_FLUSH)(
    EFI_FILE_PROTOCOL *This);

typedef EFI_STATUS (EFIAPI *EFI_FILE_OPEN_EX)(
    EFI_FILE_PROTOCOL *This,
    EFI_FILE_PROTOCOL **NewHandle,
    CHAR16 *FileName,
    UINT64 OpenMode,
    UINT64 Attributes,
    EFI_EVENT Event);

typedef EFI_STATUS (EFIAPI *EFI_FILE_READ_EX)(
    EFI_FILE_PROTOCOL *This,
    UINTN *BufferSize,
    VOID *Buffer,
    EFI_EVENT Event);

typedef EFI_STATUS (EFIAPI *EFI_FILE_WRITE_EX)(
    EFI_FILE_PROTOCOL *This,
    UINTN *BufferSize,
    VOID *Buffer,
    EFI_EVENT Event);

typedef EFI_STATUS (EFIAPI *EFI_FILE_FLUSH_EX)(
    EFI_FILE_PROTOCOL *This,
    EFI_EVENT Event);

struct _EFI_FILE_PROTOCOL {
    UINT64 Revision;
    EFI_FILE_OPEN Open;
    EFI_FILE_CLOSE Close;
    EFI_FILE_DELETE Delete;
    EFI_FILE_READ Read;
    EFI_FILE_WRITE Write;
    EFI_FILE_GET_POSITION GetPosition;
    EFI_FILE_SET_POSITION SetPosition;
    EFI_FILE_GET_INFO GetInfo;
    EFI_FILE_SET_INFO SetInfo;
    EFI_FILE_FLUSH Flush;
    EFI_FILE_OPEN_EX OpenEx;
    EFI_FILE_READ_EX ReadEx;
    EFI_FILE_WRITE_EX WriteEx;
    EFI_FILE_FLUSH_EX FlushEx;
};

typedef EFI_STATUS (EFIAPI *EFI_SIMPLE_FILE_SYSTEM_OPEN_VOLUME)(
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *This,
    EFI_FILE_PROTOCOL **Root);

struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    UINT64 Revision;
    EFI_SIMPLE_FILE_SYSTEM_OPEN_VOLUME OpenVolume;
};

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_QUERY_MODE)(
    EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    UINT32 ModeNumber,
    UINTN *SizeOfInfo,
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **Info);

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_SET_MODE)(
    EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    UINT32 ModeNumber);

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_BLT)(
    EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *BltBuffer,
    EFI_GRAPHICS_OPERATION Operation,
    UINTN SourceX,
    UINTN SourceY,
    UINTN DestinationX,
    UINTN DestinationY,
    UINTN Width,
    UINTN Height,
    UINTN Delta);

typedef struct {
    UINT32 MaxMode;
    UINT32 Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    UINTN SizeOfInfo;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

struct _EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_GRAPHICS_OUTPUT_QUERY_MODE QueryMode;
    EFI_GRAPHICS_OUTPUT_SET_MODE SetMode;
    EFI_GRAPHICS_OUTPUT_BLT Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
};

typedef EFI_TPL (EFIAPI *EFI_RAISE_TPL)(EFI_TPL NewTpl);
typedef VOID (EFIAPI *EFI_RESTORE_TPL)(EFI_TPL OldTpl);
typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_PAGES)(EFI_ALLOCATE_TYPE Type, EFI_MEMORY_TYPE MemoryType, UINTN Pages, EFI_PHYSICAL_ADDRESS *Memory);
typedef EFI_STATUS (EFIAPI *EFI_FREE_PAGES)(EFI_PHYSICAL_ADDRESS Memory, UINTN Pages);
typedef EFI_STATUS (EFIAPI *EFI_GET_MEMORY_MAP)(UINTN *MemoryMapSize, EFI_MEMORY_DESCRIPTOR *MemoryMap, UINTN *MapKey, UINTN *DescriptorSize, UINT32 *DescriptorVersion);
typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_POOL)(EFI_MEMORY_TYPE PoolType, UINTN Size, VOID **Buffer);
typedef EFI_STATUS (EFIAPI *EFI_FREE_POOL)(VOID *Buffer);
typedef EFI_STATUS (EFIAPI *EFI_CREATE_EVENT)(EFI_EVENT_TYPE Type, EFI_TPL NotifyTpl, EFI_EVENT_NOTIFY NotifyFunction, VOID *NotifyContext, EFI_EVENT *Event);
typedef EFI_STATUS (EFIAPI *EFI_SET_TIMER)(EFI_EVENT Event, EFI_TIMER_DELAY Type, UINT64 TriggerTime);
typedef EFI_STATUS (EFIAPI *EFI_WAIT_FOR_EVENT)(UINTN NumberOfEvents, EFI_EVENT *Event, UINTN *Index);
typedef EFI_STATUS (EFIAPI *EFI_SIGNAL_EVENT)(EFI_EVENT Event);
typedef EFI_STATUS (EFIAPI *EFI_CLOSE_EVENT)(EFI_EVENT Event);
typedef EFI_STATUS (EFIAPI *EFI_CHECK_EVENT)(EFI_EVENT Event);
typedef EFI_STATUS (EFIAPI *EFI_INSTALL_PROTOCOL_INTERFACE)(EFI_HANDLE *Handle, EFI_GUID *Protocol, EFI_INTERFACE_TYPE InterfaceType, VOID *Interface);
typedef EFI_STATUS (EFIAPI *EFI_REINSTALL_PROTOCOL_INTERFACE)(EFI_HANDLE Handle, EFI_GUID *Protocol, VOID *OldInterface, VOID *NewInterface);
typedef EFI_STATUS (EFIAPI *EFI_UNINSTALL_PROTOCOL_INTERFACE)(EFI_HANDLE Handle, EFI_GUID *Protocol, VOID *Interface);
typedef EFI_STATUS (EFIAPI *EFI_HANDLE_PROTOCOL)(EFI_HANDLE Handle, EFI_GUID *Protocol, VOID **Interface);
typedef EFI_STATUS (EFIAPI *EFI_REGISTER_PROTOCOL_NOTIFY)(EFI_GUID *Protocol, EFI_EVENT Event, VOID **Registration);
typedef EFI_STATUS (EFIAPI *EFI_LOCATE_HANDLE)(EFI_LOCATE_SEARCH_TYPE LocateSearchType, EFI_GUID *Protocol, VOID *SearchKey, UINTN *BufferSize, EFI_HANDLE *Buffer);
typedef EFI_STATUS (EFIAPI *EFI_LOCATE_DEVICE_PATH)(EFI_GUID *Protocol, EFI_DEVICE_PATH_PROTOCOL **DevicePath, EFI_HANDLE *Device);
typedef EFI_STATUS (EFIAPI *EFI_INSTALL_CONFIGURATION_TABLE)(EFI_GUID *Guid, VOID *Table);
typedef EFI_STATUS (EFIAPI *EFI_LOAD_IMAGE)(BOOLEAN BootPolicy, EFI_HANDLE ParentImageHandle, EFI_DEVICE_PATH_PROTOCOL *DevicePath, VOID *SourceBuffer, UINTN SourceSize, EFI_HANDLE *ImageHandle);
typedef EFI_STATUS (EFIAPI *EFI_START_IMAGE)(EFI_HANDLE ImageHandle, UINTN *ExitDataSize, CHAR16 **ExitData);
typedef EFI_STATUS (EFIAPI *EFI_EXIT)(EFI_HANDLE ImageHandle, EFI_STATUS ExitStatus, UINTN ExitDataSize, CHAR16 *ExitData);
typedef EFI_STATUS (EFIAPI *EFI_UNLOAD_IMAGE)(EFI_HANDLE ImageHandle);
typedef EFI_STATUS (EFIAPI *EFI_EXIT_BOOT_SERVICES)(EFI_HANDLE ImageHandle, UINTN MapKey);
typedef EFI_STATUS (EFIAPI *EFI_GET_NEXT_MONOTONIC_COUNT)(UINT64 *Count);
typedef EFI_STATUS (EFIAPI *EFI_STALL)(UINTN Microseconds);
typedef EFI_STATUS (EFIAPI *EFI_SET_WATCHDOG_TIMER)(UINTN Timeout, UINT64 WatchdogCode, UINTN DataSize, CHAR16 *WatchdogData);
typedef EFI_STATUS (EFIAPI *EFI_CONNECT_CONTROLLER)(EFI_HANDLE ControllerHandle, EFI_HANDLE *DriverImageHandle, EFI_DEVICE_PATH_PROTOCOL *RemainingDevicePath, BOOLEAN Recursive);
typedef EFI_STATUS (EFIAPI *EFI_DISCONNECT_CONTROLLER)(EFI_HANDLE ControllerHandle, EFI_HANDLE DriverImageHandle, EFI_HANDLE ChildHandle);
typedef EFI_STATUS (EFIAPI *EFI_OPEN_PROTOCOL)(EFI_HANDLE Handle, EFI_GUID *Protocol, VOID **Interface, EFI_HANDLE AgentHandle, EFI_HANDLE ControllerHandle, UINT32 Attributes);
typedef EFI_STATUS (EFIAPI *EFI_CLOSE_PROTOCOL)(EFI_HANDLE Handle, EFI_GUID *Protocol, EFI_HANDLE AgentHandle, EFI_HANDLE ControllerHandle);
typedef EFI_STATUS (EFIAPI *EFI_OPEN_PROTOCOL_INFORMATION)(EFI_HANDLE Handle, EFI_GUID *Protocol, EFI_OPEN_PROTOCOL_INFORMATION_ENTRY **EntryBuffer, UINTN *EntryCount);
typedef EFI_STATUS (EFIAPI *EFI_PROTOCOLS_PER_HANDLE)(EFI_HANDLE Handle, EFI_GUID ***ProtocolBuffer, UINTN *ProtocolBufferCount);
typedef EFI_STATUS (EFIAPI *EFI_LOCATE_HANDLE_BUFFER)(EFI_LOCATE_SEARCH_TYPE LocateSearchType, EFI_GUID *Protocol, VOID *SearchKey, UINTN *NoHandles, EFI_HANDLE **Buffer);
typedef EFI_STATUS (EFIAPI *EFI_LOCATE_PROTOCOL)(EFI_GUID *Protocol, VOID *Registration, VOID **Interface);
typedef EFI_STATUS (EFIAPI *EFI_INSTALL_MULTIPLE_PROTOCOL_INTERFACES)(EFI_HANDLE *Handle, EFI_GUID *Protocol, VOID *Interface, ...);
typedef EFI_STATUS (EFIAPI *EFI_UNINSTALL_MULTIPLE_PROTOCOL_INTERFACES)(EFI_HANDLE Handle, EFI_GUID *Protocol, VOID *Interface, ...);
typedef EFI_STATUS (EFIAPI *EFI_CALCULATE_CRC32)(VOID *Buffer, UINTN BufferSize, UINT32 *Crc32Checksum);
typedef VOID (EFIAPI *EFI_COPY_MEM)(VOID *Destination, const VOID *Source, UINTN Length);
typedef VOID (EFIAPI *EFI_SET_MEM)(VOID *Buffer, UINTN Length, UINT8 Value);
typedef EFI_STATUS (EFIAPI *EFI_CREATE_EVENT_EX)(EFI_EVENT_TYPE Type, EFI_TPL NotifyTpl, EFI_EVENT_NOTIFY NotifyFunction, const VOID *NotifyContext, EFI_GUID *EventGroup, EFI_EVENT *Event);

struct _EFI_BOOT_SERVICES {
    EFI_TABLE_HEADER Hdr;
    EFI_RAISE_TPL RaiseTPL;
    EFI_RESTORE_TPL RestoreTPL;
    EFI_ALLOCATE_PAGES AllocatePages;
    EFI_FREE_PAGES FreePages;
    EFI_GET_MEMORY_MAP GetMemoryMap;
    EFI_ALLOCATE_POOL AllocatePool;
    EFI_FREE_POOL FreePool;
    EFI_CREATE_EVENT CreateEvent;
    EFI_SET_TIMER SetTimer;
    EFI_WAIT_FOR_EVENT WaitForEvent;
    EFI_SIGNAL_EVENT SignalEvent;
    EFI_CLOSE_EVENT CloseEvent;
    EFI_CHECK_EVENT CheckEvent;
    EFI_INSTALL_PROTOCOL_INTERFACE InstallProtocolInterface;
    EFI_REINSTALL_PROTOCOL_INTERFACE ReinstallProtocolInterface;
    EFI_UNINSTALL_PROTOCOL_INTERFACE UninstallProtocolInterface;
    EFI_HANDLE_PROTOCOL HandleProtocol;
    VOID *Reserved;
    EFI_REGISTER_PROTOCOL_NOTIFY RegisterProtocolNotify;
    EFI_LOCATE_HANDLE LocateHandle;
    EFI_LOCATE_DEVICE_PATH LocateDevicePath;
    EFI_INSTALL_CONFIGURATION_TABLE InstallConfigurationTable;
    EFI_LOAD_IMAGE LoadImage;
    EFI_START_IMAGE StartImage;
    EFI_EXIT Exit;
    EFI_UNLOAD_IMAGE UnloadImage;
    EFI_EXIT_BOOT_SERVICES ExitBootServices;
    EFI_GET_NEXT_MONOTONIC_COUNT GetNextMonotonicCount;
    EFI_STALL Stall;
    EFI_SET_WATCHDOG_TIMER SetWatchdogTimer;
    EFI_CONNECT_CONTROLLER ConnectController;
    EFI_DISCONNECT_CONTROLLER DisconnectController;
    EFI_OPEN_PROTOCOL OpenProtocol;
    EFI_CLOSE_PROTOCOL CloseProtocol;
    EFI_OPEN_PROTOCOL_INFORMATION OpenProtocolInformation;
    EFI_PROTOCOLS_PER_HANDLE ProtocolsPerHandle;
    EFI_LOCATE_HANDLE_BUFFER LocateHandleBuffer;
    EFI_LOCATE_PROTOCOL LocateProtocol;
    EFI_INSTALL_MULTIPLE_PROTOCOL_INTERFACES InstallMultipleProtocolInterfaces;
    EFI_UNINSTALL_MULTIPLE_PROTOCOL_INTERFACES UninstallMultipleProtocolInterfaces;
    EFI_CALCULATE_CRC32 CalculateCrc32;
    EFI_COPY_MEM CopyMem;
    EFI_SET_MEM SetMem;
    EFI_CREATE_EVENT_EX CreateEventEx;
};

struct _EFI_SYSTEM_TABLE {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor;
    UINT32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
    EFI_HANDLE StandardErrorHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;
    EFI_RUNTIME_SERVICES *RuntimeServices;
    EFI_BOOT_SERVICES *BootServices;
    UINTN NumberOfTableEntries;
    VOID *ConfigurationTable;
};

static EFI_GUID gEfiLoadedImageProtocolGuid = {
    0x5B1B31A1U, 0x9562U, 0x11D2U,
    {0x8EU, 0x3FU, 0x00U, 0xA0U, 0xC9U, 0x69U, 0x72U, 0x3BU}
};

static EFI_GUID gEfiSimpleFileSystemProtocolGuid = {
    0x964E5B22U, 0x6459U, 0x11D2U,
    {0x8EU, 0x39U, 0x00U, 0xA0U, 0xC9U, 0x69U, 0x72U, 0x3BU}
};

static EFI_GUID gEfiGraphicsOutputProtocolGuid = {
    0x9042A9DEU, 0x23DCU, 0x4A38U,
    {0x96U, 0xFBU, 0x7AU, 0xDEU, 0xD0U, 0x80U, 0x51U, 0x6AU}
};

static EFI_GUID gEfiFileInfoGuid = {
    0x09576E92U, 0x6D3FU, 0x11D2U,
    {0x8EU, 0x39U, 0x00U, 0xA0U, 0xC9U, 0x69U, 0x72U, 0x3BU}
};

typedef struct {
    UINT8 e_ident[16];
    UINT16 e_type;
    UINT16 e_machine;
    UINT32 e_version;
    UINT64 e_entry;
    UINT64 e_phoff;
    UINT64 e_shoff;
    UINT32 e_flags;
    UINT16 e_ehsize;
    UINT16 e_phentsize;
    UINT16 e_phnum;
    UINT16 e_shentsize;
    UINT16 e_shnum;
    UINT16 e_shstrndx;
} ELF64_EHDR;

typedef struct {
    UINT32 p_type;
    UINT32 p_flags;
    UINT64 p_offset;
    UINT64 p_vaddr;
    UINT64 p_paddr;
    UINT64 p_filesz;
    UINT64 p_memsz;
    UINT64 p_align;
} ELF64_PHDR;

#if defined(__GNUC__) || defined(__clang__)
#define CB_OFFSETOF(Type, Member) __builtin_offsetof(Type, Member)
#else
#define CB_OFFSETOF(Type, Member) ((UINTN)(&((Type *)0)->Member))
#endif

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#define CB_STATIC_ASSERT(Cond, Tag) _Static_assert((Cond), #Tag)
#else
#define CB_STATIC_ASSERT(Cond, Tag) typedef char cb_assert_##Tag[(Cond) ? 1 : -1]
#endif

CB_STATIC_ASSERT(sizeof(EFI_GUID) == 16, guid_size);
CB_STATIC_ASSERT(sizeof(EFI_SIMPLE_TEXT_INPUT_PROTOCOL) == 24, input_size);
CB_STATIC_ASSERT(sizeof(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL) == 80, output_size);
CB_STATIC_ASSERT(sizeof(EFI_LOADED_IMAGE_PROTOCOL) == 96, loaded_image_size);
CB_STATIC_ASSERT(sizeof(EFI_FILE_PROTOCOL) == 120, file_size);
CB_STATIC_ASSERT(sizeof(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL) == 16, fs_size);
CB_STATIC_ASSERT(sizeof(EFI_GRAPHICS_OUTPUT_PROTOCOL) == 32, gop_size);
CB_STATIC_ASSERT(sizeof(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE) == 40, gop_mode_size);
CB_STATIC_ASSERT(sizeof(EFI_MEMORY_DESCRIPTOR) == 40, mem_desc_size);
CB_STATIC_ASSERT(sizeof(ELF64_EHDR) == 64, elf_ehdr_size);
CB_STATIC_ASSERT(sizeof(ELF64_PHDR) == 56, elf_phdr_size);
CB_STATIC_ASSERT(sizeof(CORBITA_BOOT_INFO) == 88, bootinfo_size);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL, SetAttribute) == 40, con_attr_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL, ClearScreen) == 48, con_clear_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_FILE_PROTOCOL, GetInfo) == 64, file_info_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, AllocatePages) == 40, bs_pages_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, GetMemoryMap) == 56, bs_mmap_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, HandleProtocol) == 152, bs_handle_proto_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, ExitBootServices) == 232, bs_exit_bs_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, Stall) == 248, bs_stall_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, SetWatchdogTimer) == 256, bs_watchdog_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, OpenProtocol) == 280, bs_open_proto_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_BOOT_SERVICES, LocateProtocol) == 320, bs_locate_proto_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_SYSTEM_TABLE, ConOut) == 64, st_conout_off);
CB_STATIC_ASSERT(CB_OFFSETOF(EFI_SYSTEM_TABLE, BootServices) == 96, st_bs_off);

typedef struct {
    EFI_GRAPHICS_OUTPUT_PROTOCOL *Gop;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;
    UINT32 HorizontalResolution;
    UINT32 VerticalResolution;
    UINT32 PixelsPerScanLine;
    EFI_GRAPHICS_PIXEL_FORMAT PixelFormat;
} CORBITA_GFX_INFO;

typedef struct {
    EFI_MEMORY_DESCRIPTOR *Map;
    UINTN MapSize;
    UINTN AllocatedPages;
    UINTN MapKey;
    UINTN DescriptorSize;
    UINT32 DescriptorVersion;
} CORBITA_MEMORY_MAP;

typedef struct {
    BOOLEAN Loaded;
    UINT64 Entry;
    UINT64 LoadBase;
    UINT64 LoadEnd;
    UINT64 FileSize;
} CORBITA_KERNEL_IMAGE;

static VOID cb_mem_set(VOID *dst, UINT8 value, UINTN size)
{
    UINT8 *p;
    UINTN i;

    if (dst == NULL) {
        return;
    }
    p = (UINT8 *)dst;
    for (i = 0; i < size; ++i) {
        p[i] = value;
    }
}

static VOID cb_mem_copy(VOID *dst, const VOID *src, UINTN size)
{
    UINT8 *d;
    const UINT8 *s;
    UINTN i;

    if (dst == NULL || src == NULL) {
        return;
    }
    d = (UINT8 *)dst;
    s = (const UINT8 *)src;
    for (i = 0; i < size; ++i) {
        d[i] = s[i];
    }
}

static VOID cb_reverse16(CHAR16 *buf, UINTN len)
{
    UINTN i;
    UINTN j;
    CHAR16 t;

    if (buf == NULL || len < 2) {
        return;
    }
    i = 0;
    j = len - 1;
    while (i < j) {
        t = buf[i];
        buf[i] = buf[j];
        buf[j] = t;
        ++i;
        --j;
    }
}

static VOID cb_u64_to_dec(CHAR16 *out, UINTN out_count, UINT64 value)
{
    CHAR16 tmp[32];
    UINTN len;
    UINTN i;

    if (out == NULL || out_count == 0) {
        return;
    }

    len = 0;
    if (value == 0) {
        tmp[len++] = L'0';
    } else {
        while (value != 0 && len < (sizeof(tmp) / sizeof(tmp[0]))) {
            tmp[len++] = (CHAR16)(L'0' + (value % 10ULL));
            value /= 10ULL;
        }
    }

    cb_reverse16(tmp, len);
    if (len >= out_count) {
        len = out_count - 1;
    }
    for (i = 0; i < len; ++i) {
        out[i] = tmp[i];
    }
    out[len] = L'\0';
}

static VOID cb_u64_to_hex(CHAR16 *out, UINTN out_count, UINT64 value, UINTN min_digits)
{
    static CHAR16 hex_digits[] = L"0123456789ABCDEF";
    CHAR16 tmp[32];
    UINTN len;
    UINTN pos;
    UINTN max_chars;
    UINTN copy_len;
    UINTN i;

    if (out == NULL || out_count == 0) {
        return;
    }

    len = 0;
    if (value == 0) {
        tmp[len++] = L'0';
    } else {
        while (value != 0 && len < (sizeof(tmp) / sizeof(tmp[0]))) {
            tmp[len++] = hex_digits[(UINTN)(value & 0xFULL)];
            value >>= 4;
        }
    }
    while (len < min_digits && len < (sizeof(tmp) / sizeof(tmp[0]))) {
        tmp[len++] = L'0';
    }
    cb_reverse16(tmp, len);

    pos = 0;
    if (pos + 1 < out_count) {
        out[pos++] = L'0';
    }
    if (pos + 1 < out_count) {
        out[pos++] = L'x';
    }
    max_chars = (out_count - 1) - pos;
    copy_len = len;
    if (copy_len > max_chars) {
        copy_len = max_chars;
    }
    for (i = 0; i < copy_len; ++i) {
        out[pos + i] = tmp[i];
    }
    out[pos + i] = L'\0';
}

static EFI_STATUS cb_print(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, CHAR16 *s)
{
    if (con == NULL || con->OutputString == NULL || s == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    return con->OutputString(con, s);
}

static EFI_STATUS cb_print_u64_dec(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, UINT64 value)
{
    CHAR16 buf[32];

    cb_u64_to_dec(buf, (UINTN)(sizeof(buf) / sizeof(buf[0])), value);
    return cb_print(con, buf);
}

static EFI_STATUS cb_print_u64_hex(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, UINT64 value, UINTN min_digits)
{
    CHAR16 buf[32];

    cb_u64_to_hex(buf, (UINTN)(sizeof(buf) / sizeof(buf[0])), value, min_digits);
    return cb_print(con, buf);
}

static EFI_STATUS cb_print_status(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, CHAR16 *label, EFI_STATUS status)
{
    EFI_STATUS st;

    st = cb_print(con, label);
    if (EFI_ERROR(st)) {
        return st;
    }
    st = cb_print_u64_hex(con, (UINT64)status, 8);
    if (EFI_ERROR(st)) {
        return st;
    }
    return cb_print(con, L"\r\n");
}

static EFI_STATUS cb_print_kv_hex(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, CHAR16 *key, UINT64 value)
{
    EFI_STATUS st;

    st = cb_print(con, key);
    if (EFI_ERROR(st)) {
        return st;
    }
    st = cb_print_u64_hex(con, value, 2);
    if (EFI_ERROR(st)) {
        return st;
    }
    return cb_print(con, L"\r\n");
}

static EFI_STATUS cb_print_kv_dec(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con, CHAR16 *key, UINT64 value)
{
    EFI_STATUS st;

    st = cb_print(con, key);
    if (EFI_ERROR(st)) {
        return st;
    }
    st = cb_print_u64_dec(con, value);
    if (EFI_ERROR(st)) {
        return st;
    }
    return cb_print(con, L"\r\n");
}

static VOID cb_print_newline(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con)
{
    (VOID)cb_print(con, L"\r\n");
}

static VOID cb_disable_watchdog(EFI_SYSTEM_TABLE *st)
{
    EFI_BOOT_SERVICES *bs;

    if (st == NULL) {
        return;
    }
    bs = st->BootServices;
    if (bs == NULL || bs->SetWatchdogTimer == NULL) {
        return;
    }
    (VOID)bs->SetWatchdogTimer(0, 0ULL, 0, NULL);
}

static EFI_STATUS cb_print_banner(EFI_SYSTEM_TABLE *st)
{
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con;
    EFI_STATUS status;

    if (st == NULL || st->ConOut == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    con = st->ConOut;
    if (con->OutputString == NULL) {
        return EFI_UNSUPPORTED;
    }

    if (con->SetAttribute != NULL) {
        EFI_CHECK(con->SetAttribute(con, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK)));
    }
    if (con->ClearScreen != NULL) {
        EFI_CHECK(con->ClearScreen(con));
    }
    if (con->SetAttribute != NULL) {
        EFI_CHECK(con->SetAttribute(con, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK)));
    }

    EFI_CHECK(cb_print(con, L"==============================================\r\n"));
    EFI_CHECK(cb_print(con, L"  CorbitaOS UEFI x86_64 Bootloader\r\n"));
    EFI_CHECK(cb_print(con, L"==============================================\r\n"));
    EFI_CHECK(cb_print(con, L"Firmware vendor : "));
    if (st->FirmwareVendor != NULL) {
        EFI_CHECK(cb_print(con, st->FirmwareVendor));
    } else {
        EFI_CHECK(cb_print(con, L"(unknown)"));
    }
    cb_print_newline(con);
    EFI_CHECK(cb_print_kv_dec(con, L"Firmware rev    : ", (UINT64)st->FirmwareRevision));
    EFI_CHECK(cb_print_kv_hex(con, L"UEFI revision   : ", (UINT64)st->Hdr.Revision));
    cb_print_newline(con);

    status = EFI_SUCCESS;
cleanup:
    return status;
}

static EFI_STATUS cb_open_protocol(
    EFI_SYSTEM_TABLE *st,
    EFI_HANDLE handle,
    EFI_GUID *guid,
    VOID **interface,
    EFI_HANDLE agent_handle,
    BOOLEAN *used_open_protocol)
{
    EFI_BOOT_SERVICES *bs;
    EFI_STATUS status;

    if (interface != NULL) {
        *interface = NULL;
    }
    if (used_open_protocol != NULL) {
        *used_open_protocol = FALSE;
    }

    if (st == NULL || st->BootServices == NULL || handle == NULL || guid == NULL || interface == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;

    if (bs->Hdr.HeaderSize >= (CB_OFFSETOF(EFI_BOOT_SERVICES, CloseProtocol)) && bs->OpenProtocol != NULL) {
        status = bs->OpenProtocol(handle, guid, interface, agent_handle, NULL, EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL);
        if (!EFI_ERROR(status)) {
            if (used_open_protocol != NULL) {
                *used_open_protocol = TRUE;
            }
            return EFI_SUCCESS;
        }
        if (status != EFI_UNSUPPORTED) {
            return status;
        }
    }

    if (bs->HandleProtocol != NULL) {
        return bs->HandleProtocol(handle, guid, interface);
    }
    return EFI_UNSUPPORTED;
}

static VOID cb_close_opened_protocol(
    EFI_SYSTEM_TABLE *st,
    EFI_HANDLE handle,
    EFI_GUID *guid,
    EFI_HANDLE agent_handle,
    BOOLEAN used_open_protocol)
{
    EFI_BOOT_SERVICES *bs;

    if (!used_open_protocol || st == NULL || st->BootServices == NULL || handle == NULL || guid == NULL) {
        return;
    }
    bs = st->BootServices;
    if (bs->Hdr.HeaderSize >= (CB_OFFSETOF(EFI_BOOT_SERVICES, OpenProtocolInformation)) && bs->CloseProtocol != NULL) {
        (VOID)bs->CloseProtocol(handle, guid, agent_handle, NULL);
    }
}

static EFI_STATUS cb_query_graphics(EFI_SYSTEM_TABLE *st, CORBITA_GFX_INFO *gfx)
{
    EFI_BOOT_SERVICES *bs;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop;
    EFI_STATUS status;

    if (gfx == NULL || st == NULL || st->BootServices == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    cb_mem_set(gfx, 0, sizeof(*gfx));
    bs = st->BootServices;
    gop = NULL;

    if (bs->Hdr.HeaderSize < CB_OFFSETOF(EFI_BOOT_SERVICES, InstallMultipleProtocolInterfaces) || bs->LocateProtocol == NULL) {
        (VOID)cb_print(st->ConOut, L"[WARN] LocateProtocol service unavailable.\r\n");
        return EFI_UNSUPPORTED;
    }

    status = bs->LocateProtocol(&gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&gop);
    if (EFI_ERROR(status) || gop == NULL) {
        (VOID)cb_print_status(st->ConOut, L"[WARN] LocateProtocol(GOP) failed: ", status);
        return EFI_ERROR(status) ? status : EFI_NOT_FOUND;
    }

    gfx->Gop = gop;
    if (gop->Mode == NULL || gop->Mode->Info == NULL) {
        (VOID)cb_print(st->ConOut, L"[WARN] GOP Mode or Mode->Info is unavailable.\r\n");
        return EFI_NOT_FOUND;
    }

    gfx->FrameBufferBase = gop->Mode->FrameBufferBase;
    gfx->FrameBufferSize = gop->Mode->FrameBufferSize;
    gfx->HorizontalResolution = gop->Mode->Info->HorizontalResolution;
    gfx->VerticalResolution = gop->Mode->Info->VerticalResolution;
    gfx->PixelsPerScanLine = gop->Mode->Info->PixelsPerScanLine;
    gfx->PixelFormat = gop->Mode->Info->PixelFormat;

    if (gfx->HorizontalResolution == 0 || gfx->VerticalResolution == 0 ||
        gfx->PixelsPerScanLine < gfx->HorizontalResolution || gfx->FrameBufferBase == 0) {
        (VOID)cb_print(st->ConOut, L"[WARN] GOP reported degenerate framebuffer parameters.\r\n");
    }

    (VOID)cb_print_kv_dec(st->ConOut, L"GOP width       : ", (UINT64)gfx->HorizontalResolution);
    (VOID)cb_print_kv_dec(st->ConOut, L"GOP height      : ", (UINT64)gfx->VerticalResolution);
    (VOID)cb_print_kv_dec(st->ConOut, L"GOP scanline px : ", (UINT64)gfx->PixelsPerScanLine);
    (VOID)cb_print_kv_dec(st->ConOut, L"GOP pixel fmt   : ", (UINT64)gfx->PixelFormat);
    (VOID)cb_print_kv_hex(st->ConOut, L"GOP fb base     : ", (UINT64)gfx->FrameBufferBase);
    (VOID)cb_print_kv_hex(st->ConOut, L"GOP fb size     : ", (UINT64)gfx->FrameBufferSize);

    return EFI_SUCCESS;
}

static EFI_STATUS cb_load_elf_kernel(EFI_SYSTEM_TABLE *st, const UINT8 *file_data, UINTN file_size, CORBITA_KERNEL_IMAGE *image)
{
    EFI_BOOT_SERVICES *bs;
    const ELF64_EHDR *eh;
    const ELF64_PHDR *ph;
    UINTN ph_count;
    UINTN i;
    UINTN load_segments;
    UINT64 min_addr;
    UINT64 max_addr;
    UINT64 load_base;
    UINT64 load_end;
    UINT64 pages;
    EFI_PHYSICAL_ADDRESS addr;
    EFI_STATUS status;

    if (st == NULL || st->BootServices == NULL || file_data == NULL || image == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;
    cb_mem_set(image, 0, sizeof(*image));

    if (bs->AllocatePages == NULL) {
        (VOID)cb_print(st->ConOut, L"[ERR] AllocatePages is unavailable.\r\n");
        return EFI_UNSUPPORTED;
    }
    if (file_size < sizeof(ELF64_EHDR)) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel file is too small to be ELF64.\r\n");
        return EFI_LOAD_ERROR;
    }

    eh = (const ELF64_EHDR *)file_data;
    if (eh->e_ident[0] != 0x7Fu || eh->e_ident[1] != 'E' ||
        eh->e_ident[2] != 'L' || eh->e_ident[3] != 'F' ||
        eh->e_ident[4] != 2u || eh->e_ident[5] != 1u || eh->e_ident[6] != 1u) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel is not a 64-bit little-endian ELF image.\r\n");
        return EFI_LOAD_ERROR;
    }
    if (eh->e_type != ELF_ET_EXEC || eh->e_machine != ELF_EM_X86_64 ||
        eh->e_version != 1u || eh->e_ehsize != (UINT16)sizeof(ELF64_EHDR) ||
        eh->e_phentsize != (UINT16)sizeof(ELF64_PHDR) ||
        eh->e_phnum == 0 || eh->e_phnum > 32) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF header is not a supported x86_64 executable.\r\n");
        return EFI_LOAD_ERROR;
    }

    ph_count = (UINTN)eh->e_phnum;
    if (eh->e_phoff > (UINT64)file_size ||
        (UINT64)ph_count * (UINT64)sizeof(ELF64_PHDR) > (UINT64)file_size - eh->e_phoff) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF program headers exceed the file.\r\n");
        return EFI_LOAD_ERROR;
    }

    ph = (const ELF64_PHDR *)(file_data + (UINTN)eh->e_phoff);
    min_addr = ~0ULL;
    max_addr = 0ULL;
    load_segments = 0;

    for (i = 0; i < ph_count; ++i) {
        UINT64 segment_end;

        if (ph[i].p_type != ELF_PT_LOAD || ph[i].p_memsz == 0ULL) {
            continue;
        }
        if (ph[i].p_filesz > ph[i].p_memsz) {
            (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF segment has filesz > memsz.\r\n");
            return EFI_LOAD_ERROR;
        }
        if (ph[i].p_offset > (UINT64)file_size ||
            ph[i].p_filesz > (UINT64)file_size - ph[i].p_offset) {
            (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF segment exceeds the file.\r\n");
            return EFI_LOAD_ERROR;
        }
        if (ph[i].p_paddr > ~0ULL - ph[i].p_memsz) {
            (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF segment address overflows.\r\n");
            return EFI_LOAD_ERROR;
        }
        segment_end = ph[i].p_paddr + ph[i].p_memsz;
        if (ph[i].p_paddr < min_addr) {
            min_addr = ph[i].p_paddr;
        }
        if (segment_end > max_addr) {
            max_addr = segment_end;
        }
        ++load_segments;
    }

    if (load_segments == 0 || max_addr <= min_addr || max_addr > ~0ULL - 0xFFFULL) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF has no valid loadable segments.\r\n");
        return EFI_LOAD_ERROR;
    }

    load_base = min_addr & ~0xFFFULL;
    load_end = (max_addr + 0xFFFULL) & ~0xFFFULL;
    if (load_end <= load_base) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF load range is invalid.\r\n");
        return EFI_LOAD_ERROR;
    }
    pages = (load_end - load_base) / 4096ULL;
    if (pages == 0ULL || pages > (128ULL * 1024ULL * 1024ULL / 4096ULL)) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF load size is unreasonable.\r\n");
        return EFI_LOAD_ERROR;
    }

    addr = (EFI_PHYSICAL_ADDRESS)load_base;
    status = bs->AllocatePages(AllocateAddress, EfiLoaderCode, (UINTN)pages, &addr);
    if (EFI_ERROR(status) || addr != (EFI_PHYSICAL_ADDRESS)load_base) {
        (VOID)cb_print_status(st->ConOut, L"[ERR] AllocatePages(kernel) failed: ", EFI_ERROR(status) ? status : EFI_LOAD_ERROR);
        return EFI_ERROR(status) ? status : EFI_LOAD_ERROR;
    }

    /* Сначала обнуляем весь диапазон, чтобы хвост .bss и байты выравнивания были нулевыми. */
    cb_mem_set((VOID *)(UINTN)load_base, 0, (UINTN)(pages * 4096ULL));

    for (i = 0; i < ph_count; ++i) {
        if (ph[i].p_type != ELF_PT_LOAD || ph[i].p_memsz == 0ULL || ph[i].p_filesz == 0ULL) {
            continue;
        }
        cb_mem_copy((VOID *)(UINTN)ph[i].p_paddr,
                    file_data + (UINTN)ph[i].p_offset,
                    (UINTN)ph[i].p_filesz);
    }

    if (eh->e_entry < load_base || eh->e_entry >= load_end) {
        (VOID)cb_print(st->ConOut, L"[ERR] Kernel ELF entry point is outside the loaded image.\r\n");
        return EFI_LOAD_ERROR;
    }

    image->Loaded = TRUE;
    image->Entry = eh->e_entry;
    image->LoadBase = load_base;
    image->LoadEnd = load_end;
    image->FileSize = (UINT64)file_size;

    (VOID)cb_print_kv_hex(st->ConOut, L"Kernel load base: ", load_base);
    (VOID)cb_print_kv_hex(st->ConOut, L"Kernel load end : ", load_end);
    (VOID)cb_print_kv_hex(st->ConOut, L"Kernel entry    : ", image->Entry);
    (VOID)cb_print_kv_dec(st->ConOut, L"Kernel pages    : ", pages);
    return EFI_SUCCESS;
}

static EFI_STATUS cb_load_kernel(EFI_SYSTEM_TABLE *st, EFI_HANDLE image_handle, CORBITA_KERNEL_IMAGE *image)
{
    EFI_BOOT_SERVICES *bs;
    EFI_LOADED_IMAGE_PROTOCOL *loaded_image;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    EFI_FILE_PROTOCOL *root;
    EFI_FILE_PROTOCOL *kernel;
    EFI_HANDLE fs_device_handle;
    BOOLEAN li_via_open;
    BOOLEAN fs_via_open;
    EFI_FILE_INFO *fi_buf;
    UINT8 *file_buf;
    UINTN info_size;
    UINTN file_size;
    UINTN total;
    EFI_STATUS status;
    EFI_STATUS ret;

    if (st == NULL || st->BootServices == NULL || image_handle == NULL || image == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;
    cb_mem_set(image, 0, sizeof(*image));
    loaded_image = NULL;
    fs = NULL;
    root = NULL;
    kernel = NULL;
    fs_device_handle = NULL;
    li_via_open = FALSE;
    fs_via_open = FALSE;
    fi_buf = NULL;
    file_buf = NULL;
    info_size = 0;
    file_size = 0;
    total = 0;
    ret = EFI_SUCCESS;

    status = cb_open_protocol(st, image_handle, &gEfiLoadedImageProtocolGuid, (VOID **)&loaded_image, image_handle, &li_via_open);
    if (EFI_ERROR(status) || loaded_image == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_NOT_FOUND;
        (VOID)cb_print_status(st->ConOut, L"[ERR] LoadedImage open failed: ", ret);
        goto cleanup;
    }

    (VOID)cb_print_kv_hex(st->ConOut, L"ImageBase       : ", (UINT64)(UINTN)loaded_image->ImageBase);
    (VOID)cb_print_kv_hex(st->ConOut, L"ImageSize       : ", (UINT64)loaded_image->ImageSize);
    fs_device_handle = loaded_image->DeviceHandle;
    if (fs_device_handle == NULL) {
        ret = EFI_NOT_FOUND;
        (VOID)cb_print(st->ConOut, L"[ERR] LoadedImage DeviceHandle is NULL.\r\n");
        goto cleanup;
    }

    status = cb_open_protocol(st, fs_device_handle, &gEfiSimpleFileSystemProtocolGuid, (VOID **)&fs, image_handle, &fs_via_open);
    if (EFI_ERROR(status) || fs == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_NOT_FOUND;
        (VOID)cb_print_status(st->ConOut, L"[ERR] SimpleFileSystem open failed: ", ret);
        goto cleanup;
    }
    if (fs->OpenVolume == NULL) {
        ret = EFI_UNSUPPORTED;
        (VOID)cb_print(st->ConOut, L"[ERR] SimpleFileSystem OpenVolume is NULL.\r\n");
        goto cleanup;
    }

    status = fs->OpenVolume(fs, &root);
    if (EFI_ERROR(status) || root == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_DEVICE_ERROR;
        (VOID)cb_print_status(st->ConOut, L"[ERR] OpenVolume failed: ", ret);
        goto cleanup;
    }

    if (root->Open == NULL || root->Close == NULL) {
        ret = EFI_UNSUPPORTED;
        (VOID)cb_print(st->ConOut, L"[ERR] Root file Open/Close unavailable.\r\n");
        goto cleanup;
    }

    status = root->Open(root, &kernel, CORBITA_KERNEL_PATH, EFI_FILE_MODE_READ, 0ULL);
    if (EFI_ERROR(status) || kernel == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_NOT_FOUND;
        (VOID)cb_print_status(st->ConOut, L"[ERR] Cannot open \\EFI\\CORBITA\\KERNEL.BIN: ", ret);
        goto cleanup;
    }

    (VOID)cb_print(st->ConOut, L"[INFO] Found \\EFI\\CORBITA\\KERNEL.BIN\r\n");
    if (bs->AllocatePool == NULL || bs->FreePool == NULL ||
        kernel->GetInfo == NULL || kernel->Read == NULL || kernel->Close == NULL) {
        ret = EFI_UNSUPPORTED;
        (VOID)cb_print(st->ConOut, L"[ERR] Required file/boot services are unavailable.\r\n");
        goto cleanup;
    }

    info_size = (UINTN)(sizeof(EFI_FILE_INFO) + (128ULL * sizeof(CHAR16)));
    status = bs->AllocatePool(EfiBootServicesData, info_size, (VOID **)&fi_buf);
    if (EFI_ERROR(status) || fi_buf == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES;
        (VOID)cb_print_status(st->ConOut, L"[ERR] AllocatePool for file info failed: ", ret);
        goto cleanup;
    }

    cb_mem_set(fi_buf, 0, info_size);
    status = kernel->GetInfo(kernel, &gEfiFileInfoGuid, &info_size, fi_buf);
    if (EFI_ERROR(status)) {
        ret = status;
        (VOID)cb_print_status(st->ConOut, L"[ERR] GetInfo(EFI_FILE_INFO) failed: ", ret);
        goto cleanup;
    }

    (VOID)cb_print_kv_dec(st->ConOut, L"KERNEL.BIN size : ", (UINT64)fi_buf->FileSize);
    if (fi_buf->FileSize < (UINT64)sizeof(ELF64_EHDR) ||
        fi_buf->FileSize > CORBITA_KERNEL_MAX_SIZE ||
        fi_buf->FileSize > (UINT64)(~(UINTN)0)) {
        ret = EFI_LOAD_ERROR;
        (VOID)cb_print(st->ConOut, L"[ERR] KERNEL.BIN size is invalid.\r\n");
        goto cleanup;
    }
    file_size = (UINTN)fi_buf->FileSize;

    status = bs->AllocatePool(EfiBootServicesData, file_size, (VOID **)&file_buf);
    if (EFI_ERROR(status) || file_buf == NULL) {
        ret = EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES;
        (VOID)cb_print_status(st->ConOut, L"[ERR] AllocatePool for kernel image failed: ", ret);
        goto cleanup;
    }
    cb_mem_set(file_buf, 0, file_size);

    total = 0;
    while (total < file_size) {
        UINTN chunk;

        chunk = file_size - total;
        status = kernel->Read(kernel, &chunk, file_buf + total);
        if (EFI_ERROR(status)) {
            ret = status;
            (VOID)cb_print_status(st->ConOut, L"[ERR] KERNEL.BIN read failed: ", ret);
            goto cleanup;
        }
        if (chunk == 0) {
            ret = EFI_LOAD_ERROR;
            (VOID)cb_print(st->ConOut, L"[ERR] KERNEL.BIN ended before the reported size.\r\n");
            goto cleanup;
        }
        total += chunk;
    }

    ret = cb_load_elf_kernel(st, file_buf, file_size, image);
    if (EFI_ERROR(ret)) {
        (VOID)cb_print_status(st->ConOut, L"[ERR] Kernel ELF load failed: ", ret);
    }

cleanup:
    if (file_buf != NULL && bs->FreePool != NULL) {
        (VOID)bs->FreePool(file_buf);
        file_buf = NULL;
    }
    if (fi_buf != NULL && bs->FreePool != NULL) {
        (VOID)bs->FreePool(fi_buf);
        fi_buf = NULL;
    }
    if (kernel != NULL && kernel->Close != NULL) {
        (VOID)kernel->Close(kernel);
        kernel = NULL;
    }
    if (root != NULL && root->Close != NULL) {
        (VOID)root->Close(root);
        root = NULL;
    }
    cb_close_opened_protocol(st, fs_device_handle, &gEfiSimpleFileSystemProtocolGuid, image_handle, fs_via_open);
    cb_close_opened_protocol(st, image_handle, &gEfiLoadedImageProtocolGuid, image_handle, li_via_open);
    return ret;
}

static EFI_STATUS cb_prepare_boot_info(EFI_SYSTEM_TABLE *st,
                                       const CORBITA_KERNEL_IMAGE *image,
                                       const CORBITA_GFX_INFO *gfx,
                                       CORBITA_BOOT_INFO **out_info,
                                       UINT64 *out_stack_top)
{
    EFI_BOOT_SERVICES *bs;
    EFI_PHYSICAL_ADDRESS stack_addr;
    EFI_PHYSICAL_ADDRESS info_addr;
    CORBITA_BOOT_INFO *info;
    UINTN stack_size;
    EFI_STATUS status;

    if (st == NULL || st->BootServices == NULL || image == NULL || !image->Loaded ||
        out_info == NULL || out_stack_top == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;
    if (bs->AllocatePages == NULL || bs->FreePages == NULL) {
        (VOID)cb_print(st->ConOut, L"[ERR] Page allocator is unavailable.\r\n");
        return EFI_UNSUPPORTED;
    }

    stack_addr = 0;
    info_addr = 0;
    stack_size = (UINTN)(CORBITA_KERNEL_STACK_PAGES * 4096ULL);

    status = bs->AllocatePages(AllocateAnyPages, EfiLoaderData,
                               (UINTN)CORBITA_KERNEL_STACK_PAGES, &stack_addr);
    if (EFI_ERROR(status) || stack_addr == 0) {
        (VOID)cb_print_status(st->ConOut, L"[ERR] Kernel stack allocation failed: ", EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES);
        return EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES;
    }
    cb_mem_set((VOID *)(UINTN)stack_addr, 0, stack_size);

    status = bs->AllocatePages(AllocateAnyPages, EfiLoaderData, 1, &info_addr);
    if (EFI_ERROR(status) || info_addr == 0) {
        (VOID)bs->FreePages(stack_addr, (UINTN)CORBITA_KERNEL_STACK_PAGES);
        (VOID)cb_print_status(st->ConOut, L"[ERR] BootInfo allocation failed: ", EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES);
        return EFI_ERROR(status) ? status : EFI_OUT_OF_RESOURCES;
    }

    cb_mem_set((VOID *)(UINTN)info_addr, 0, 4096);
    info = (CORBITA_BOOT_INFO *)(UINTN)info_addr;
    info->Magic = CORBITA_BOOTINFO_MAGIC;
    info->Version = CORBITA_BOOTINFO_VERSION;
    info->KernelEntry = image->Entry;
    info->StackTop = (((UINT64)stack_addr + (UINT64)stack_size) & ~0xFULL);

    if (gfx != NULL) {
        info->FrameBufferBase = (UINT64)gfx->FrameBufferBase;
        info->FrameBufferSize = (UINT64)gfx->FrameBufferSize;
        info->HorizontalResolution = gfx->HorizontalResolution;
        info->VerticalResolution = gfx->VerticalResolution;
        info->PixelsPerScanLine = gfx->PixelsPerScanLine;
        info->PixelFormat = (UINT32)gfx->PixelFormat;
        if (gfx->Gop != NULL && gfx->Gop->Mode != NULL && gfx->Gop->Mode->Info != NULL) {
            info->RedMask = gfx->Gop->Mode->Info->PixelInformation.RedMask;
            info->GreenMask = gfx->Gop->Mode->Info->PixelInformation.GreenMask;
            info->BlueMask = gfx->Gop->Mode->Info->PixelInformation.BlueMask;
        }
    }

    (VOID)cb_print_kv_hex(st->ConOut, L"BootInfo addr   : ", (UINT64)(UINTN)info);
    (VOID)cb_print_kv_hex(st->ConOut, L"Kernel stack top: ", info->StackTop);

    *out_info = info;
    *out_stack_top = info->StackTop;
    return EFI_SUCCESS;
}

#if defined(__GNUC__) || defined(__clang__)
__asm__(
    ".text\n"
    ".globl corbita_enter_kernel\n"
    "corbita_enter_kernel:\n"
    "    cli\n"
    "    cld\n"
    "    movq %rdx, %rsp\n"
    "    movq %rcx, %rax\n"
    "    movq %r8, %rdi\n"
    "    xorq %rbp, %rbp\n"
    "    jmp *%rax\n"
);
#endif

VOID corbita_enter_kernel(UINT64 Entry, UINT64 StackTop, CORBITA_BOOT_INFO *BootInfo);

static EFI_STATUS cb_prompt_continue(EFI_SYSTEM_TABLE *st, UINTN timeout_seconds)
{
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL *in;
    EFI_BOOT_SERVICES *bs;
    EFI_INPUT_KEY key;
    EFI_STATUS status;
    UINTN elapsed_us;
    UINTN budget_us;
    UINTN next_tick_us;

    if (st == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    in = st->ConIn;
    bs = st->BootServices;
    if (in == NULL || in->ReadKeyStroke == NULL || bs == NULL || bs->Stall == NULL) {
        (VOID)cb_print(st->ConOut, L"[INFO] ConIn or Stall unavailable; skipping prompt without waiting.\r\n");
        return EFI_SUCCESS;
    }

    (VOID)cb_print(st->ConOut, L"Press Enter to continue, Esc to abort");
    if (timeout_seconds > 0) {
        (VOID)cb_print(st->ConOut, L" (timeout ");
        (VOID)cb_print_u64_dec(st->ConOut, (UINT64)timeout_seconds);
        (VOID)cb_print(st->ConOut, L"s)");
    }
    cb_print_newline(st->ConOut);

    budget_us = timeout_seconds * 1000000ULL;
    elapsed_us = 0;
    next_tick_us = 0;

    while (elapsed_us < budget_us) {
        cb_mem_set(&key, 0, sizeof(key));
        status = in->ReadKeyStroke(in, &key);
        if (!EFI_ERROR(status)) {
            if (key.ScanCode == SCAN_ESC || key.UnicodeChar == (CHAR16)EFI_KEY_ESC) {
                (VOID)cb_print(st->ConOut, L"[INFO] Boot aborted by user (Esc).\r\n");
                return EFI_ABORTED;
            }
            if (key.UnicodeChar == L'\r' || key.UnicodeChar == L'\n') {
                (VOID)cb_print(st->ConOut, L"[INFO] Continuing to boot...\r\n");
                return EFI_SUCCESS;
            }
        }

        if (elapsed_us >= next_tick_us) {
            (VOID)cb_print(st->ConOut, L".");
            next_tick_us += 1000000ULL;
        }

        (VOID)bs->Stall(50000);
        elapsed_us += 50000ULL;
    }

    cb_print_newline(st->ConOut);
    (VOID)cb_print(st->ConOut, L"[INFO] Timeout expired; continuing.\r\n");
    return EFI_SUCCESS;
}

static EFI_STATUS cb_acquire_memory_map(EFI_SYSTEM_TABLE *st, CORBITA_MEMORY_MAP *mm)
{
    EFI_BOOT_SERVICES *bs;
    EFI_STATUS status;
    EFI_MEMORY_DESCRIPTOR *map;
    UINTN map_size;
    UINTN map_key;
    UINTN desc_size;
    UINT32 desc_version;
    UINTN attempt;
    UINTN extra_pages;
    EFI_PHYSICAL_ADDRESS addr;

    if (mm == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    cb_mem_set(mm, 0, sizeof(*mm));
    if (st == NULL || st->BootServices == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;
    if (bs->GetMemoryMap == NULL || bs->AllocatePages == NULL || bs->FreePages == NULL) {
        return EFI_UNSUPPORTED;
    }

    map = NULL;
    map_size = 0;
    map_key = 0;
    desc_size = 0;
    desc_version = 0;
    addr = 0;

    status = bs->GetMemoryMap(&map_size, NULL, &map_key, &desc_size, &desc_version);
    if (status != EFI_BUFFER_TOO_SMALL && EFI_ERROR(status)) {
        return status;
    }
    if (desc_size < sizeof(EFI_MEMORY_DESCRIPTOR) || desc_size == 0) {
        return EFI_DEVICE_ERROR;
    }

    extra_pages = 8;
    for (attempt = 0; attempt < 8; ++attempt) {
        UINTN capacity;
        UINTN pages_alloc;

        if (map_size > ((~(UINTN)0) >> 1)) {
            return EFI_OUT_OF_RESOURCES;
        }
        capacity = map_size + (desc_size * 32ULL) + (extra_pages * 4096ULL);
        pages_alloc = (capacity + 4095ULL) / 4096ULL;
        if (pages_alloc == 0) {
            pages_alloc = 1;
        }
        capacity = pages_alloc * 4096ULL;

        addr = 0;
        status = bs->AllocatePages(AllocateAnyPages, EfiBootServicesData, pages_alloc, &addr);
        if (EFI_ERROR(status)) {
            return status;
        }
        if (addr == 0) {
            return EFI_LOAD_ERROR;
        }
        map = (EFI_MEMORY_DESCRIPTOR *)(UINTN)addr;
        map_size = capacity;
        cb_mem_set(map, 0, capacity);

        status = bs->GetMemoryMap(&map_size, map, &map_key, &desc_size, &desc_version);
        if (!EFI_ERROR(status)) {
            mm->Map = map;
            mm->MapSize = map_size;
            mm->AllocatedPages = pages_alloc;
            mm->MapKey = map_key;
            mm->DescriptorSize = desc_size;
            mm->DescriptorVersion = desc_version;
            return EFI_SUCCESS;
        }

        (VOID)bs->FreePages(addr, pages_alloc);
        map = NULL;
        if (status != EFI_BUFFER_TOO_SMALL) {
            return status;
        }
        ++extra_pages;
    }

    return EFI_BUFFER_TOO_SMALL;
}

static VOID cb_release_memory_map(EFI_SYSTEM_TABLE *st, CORBITA_MEMORY_MAP *mm)
{
    EFI_BOOT_SERVICES *bs;
    UINTN pages;

    if (mm == NULL || mm->Map == NULL) {
        return;
    }
    if (st == NULL || st->BootServices == NULL) {
        return;
    }
    bs = st->BootServices;
    if (bs->FreePages != NULL && mm->AllocatedPages > 0) {
        pages = mm->AllocatedPages;
        (VOID)bs->FreePages((EFI_PHYSICAL_ADDRESS)(UINTN)mm->Map, pages);
    }
    cb_mem_set(mm, 0, sizeof(*mm));
}

EFI_STATUS EFIAPI corbita_exit_boot_services(EFI_SYSTEM_TABLE *st, EFI_HANDLE image_handle, CORBITA_MEMORY_MAP *mm)
{
    EFI_BOOT_SERVICES *bs;
    EFI_STATUS status;
    UINTN attempt;

    if (st == NULL || st->BootServices == NULL || mm == NULL || mm->Map == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    bs = st->BootServices;
    if (bs->ExitBootServices == NULL || bs->FreePages == NULL) {
        return EFI_UNSUPPORTED;
    }

    for (attempt = 0; attempt < 8; ++attempt) {
        status = bs->ExitBootServices(image_handle, mm->MapKey);
        if (!EFI_ERROR(status)) {
            cb_mem_set(mm, 0, sizeof(*mm));
            return EFI_SUCCESS;
        }
        if (status != EFI_INVALID_PARAMETER) {
            cb_release_memory_map(st, mm);
            return status;
        }

        cb_release_memory_map(st, mm);
        status = cb_acquire_memory_map(st, mm);
        if (EFI_ERROR(status)) {
            return status;
        }
    }

    cb_release_memory_map(st, mm);
    return EFI_ABORTED;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_BOOT_SERVICES *bs;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con;
    CORBITA_GFX_INFO gfx;
    CORBITA_MEMORY_MAP mm;
    CORBITA_KERNEL_IMAGE kernel;
    CORBITA_BOOT_INFO *boot_info;
    EFI_STATUS status;
    UINT64 desc_count;
    UINT64 stack_top;

    if (SystemTable == NULL || ImageHandle == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    con = SystemTable->ConOut;
    bs = SystemTable->BootServices;

    cb_disable_watchdog(SystemTable);
    status = cb_print_banner(SystemTable);
    if (EFI_ERROR(status) || con == NULL) {
        return EFI_ERROR(status) ? status : EFI_UNSUPPORTED;
    }

    cb_mem_set(&gfx, 0, sizeof(gfx));
    cb_mem_set(&mm, 0, sizeof(mm));
    cb_mem_set(&kernel, 0, sizeof(kernel));
    boot_info = NULL;
    stack_top = 0;

    if (bs == NULL) {
        (VOID)cb_print(con, L"[ERR] BootServices is NULL; returning.\r\n");
        return EFI_UNSUPPORTED;
    }

    (VOID)cb_print(con, L"--- Graphics Output Protocol ---\r\n");
    status = cb_query_graphics(SystemTable, &gfx);
    if (EFI_ERROR(status)) {
        (VOID)cb_print(con, L"[WARN] GOP unavailable; VGA fallback will be used.\r\n");
    }
    cb_print_newline(con);

    (VOID)cb_print(con, L"--- Kernel Load ---\r\n");
    status = cb_load_kernel(SystemTable, ImageHandle, &kernel);
    if (EFI_ERROR(status) || !kernel.Loaded) {
        (VOID)cb_print_status(con, L"[ERR] Kernel load failed: ", EFI_ERROR(status) ? status : EFI_LOAD_ERROR);
        return EFI_ERROR(status) ? status : EFI_LOAD_ERROR;
    }
    cb_print_newline(con);

    status = cb_prepare_boot_info(SystemTable, &kernel, &gfx, &boot_info, &stack_top);
    if (EFI_ERROR(status) || boot_info == NULL) {
        (VOID)cb_print_status(con, L"[ERR] Prepare boot info failed: ", EFI_ERROR(status) ? status : EFI_LOAD_ERROR);
        return EFI_ERROR(status) ? status : EFI_LOAD_ERROR;
    }
    cb_print_newline(con);

    status = cb_prompt_continue(SystemTable, 5);
    if (status == EFI_ABORTED) {
        (VOID)cb_print(con, L"[INFO] Returning EFI_SUCCESS to firmware on user abort.\r\n");
        return EFI_SUCCESS;
    }
    if (EFI_ERROR(status)) {
        (VOID)cb_print_status(con, L"[WARN] Prompt status: ", status);
    }

    (VOID)cb_print(con, L"--- Memory Map Snapshot ---\r\n");
    status = cb_acquire_memory_map(SystemTable, &mm);
    if (EFI_ERROR(status)) {
        (VOID)cb_print_status(con, L"[ERR] GetMemoryMap failed: ", status);
        return status;
    }

    desc_count = 0;
    if (mm.DescriptorSize != 0) {
        desc_count = (UINT64)(mm.MapSize / mm.DescriptorSize);
    }
    (VOID)cb_print_kv_hex(con, L"MemoryMap size  : ", (UINT64)mm.MapSize);
    (VOID)cb_print_kv_hex(con, L"Descriptor size : ", (UINT64)mm.DescriptorSize);
    (VOID)cb_print_kv_dec(con, L"Map key         : ", (UINT64)mm.MapKey);
    (VOID)cb_print_kv_dec(con, L"Descriptors     : ", desc_count);
    boot_info->MemoryMapAddress = (UINT64)(UINTN)mm.Map;
    boot_info->MemoryMapCount = (UINT32)desc_count;
    boot_info->MemoryMapDescriptorSize = (UINT32)mm.DescriptorSize;
    (VOID)cb_print(con, L"[INFO] Exiting boot services and starting kernel...\r\n");

    status = corbita_exit_boot_services(SystemTable, ImageHandle, &mm);
    if (EFI_ERROR(status)) {
        (VOID)cb_print_status(con, L"[ERR] ExitBootServices failed: ", status);
        return status;
    }

    corbita_enter_kernel(kernel.Entry, stack_top, boot_info);
    for (;;) {
        __asm__ volatile("hlt");
    }

    return EFI_SUCCESS;
}
