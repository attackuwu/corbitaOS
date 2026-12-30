ENTRY(_start)

SECTIONS
{
    /* Должно совпадать с USER_CODE_BASE в kernel/user.h. */
    . = 0x0000008000000000;

    .text : ALIGN(16)
    {
        KEEP(*(.text.entry))
        *(.text .text.*)
        *(.ltext .ltext.*)
    }

    .rodata : ALIGN(16)
    {
        *(.rodata .rodata.*)
        *(.lrodata .lrodata.*)
    }

    .data : ALIGN(16)
    {
        *(.data .data.*)
        *(.ldata .ldata.*)
    }

    .bss : ALIGN(16)
    {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    }

    __user_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note .note.*)
        *(.eh_frame .eh_frame_hdr)
    }
}
