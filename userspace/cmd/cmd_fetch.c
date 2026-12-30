#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "console.h"
#include "cpu.h"
#include "stdio.h"
#include "syscall.h"

void cmd_fetch(void)
{
    char vendor[13];
    char simd[48];
    sys_console_info ci;
    sys_boot_info bi;
    int have_bi;
    static const char *const logo[] = {
        "      :+#######+:      ",
        "   +#@@@@@@@@@@@@@#+   ",
        " .#@@@@@@@@@@@@@@@@@#. ",
        " +@@@@@@@@@@@@@@@@@@@+ ",
        " +#@@@@@@@@@@@@@@@@@#+ ",
        "  :++#############++:  ",
        "    ..::+++++++::..    ",
        "        .......        "
    };

    cpu_get_vendor(vendor);
    cpu_get_simd(simd, sizeof(simd));
    con_get_info(&ci);
    have_bi = (sys_get_boot_info(&bi) == (long)sizeof(bi));

    printf("\n");
    for (size_t i = 0; i < 8; ++i) {
        if (i < 5) {
            con_set_color(255u, 70u, 70u, 0x0Cu);
        } else if (i < 7) {
            con_set_color(190u, 40u, 40u, 0x04u);
        } else {
            con_set_color(120u, 120u, 120u, 0x08u);
        }
        printf("%s  ", logo[i]);

        switch (i) {
        case 0:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("corbita");
            con_set_color(255u, 255u, 255u, 0x0Fu);
            printf("@");
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("x86_64");
            break;
        case 1:
            con_set_color(190u, 40u, 40u, 0x04u);
            printf("--------------");
            break;
        case 2:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("OS:     ");
            con_apply_default_color();
            printf("CorbitaOS x86_64 (UEFI)");
            break;
        case 3:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("CPU:    ");
            con_apply_default_color();
            printf("%s", vendor);
            break;
        case 4:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("SIMD:   ");
            con_apply_default_color();
            printf("%s", simd);
            break;
        case 5:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("GOP:    ");
            con_apply_default_color();
            if (ci.framebuffer) {
                printf("%ux%u (%llux%llu cells)",
                       (unsigned int)ci.fb_width, (unsigned int)ci.fb_height,
                       (unsigned long long)ci.cols, (unsigned long long)ci.rows);
            } else {
                printf("VGA 80x25");
            }
            break;
        case 6:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("Entry:  ");
            con_apply_default_color();
            if (have_bi) {
                printf("0x%llx", (unsigned long long)bi.KernelEntry);
            } else {
                printf("unknown");
            }
            break;
        case 7:
            con_set_color(255u, 85u, 85u, 0x0Cu);
            printf("Stack:  ");
            con_apply_default_color();
            if (have_bi) {
                printf("0x%llx", (unsigned long long)bi.StackTop);
            } else {
                printf("unknown");
            }
            break;
        }
        printf("\n");
    }
    con_apply_default_color();
    printf("\n");
}
