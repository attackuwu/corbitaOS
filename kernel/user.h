#ifndef CORBITA_USER_H
#define CORBITA_USER_H

#include <stdint.h>

/*
 * Userspace virtual layout. Keep in sync with userspace/user.ld.
 *   [USER_CODE_BASE, USER_CODE_BASE + USER_CODE_MAX_SIZE)  shell image
 *   [USER_STACK_BASE, USER_STACK_TOP)                      user stack
 */
#define USER_CODE_BASE 0x0000008000000000ULL
#define USER_CODE_MAX_SIZE 0x100000ULL
#define USER_STACK_TOP 0x0000008000200000ULL
#define USER_STACK_SIZE 0x10000ULL
#define USER_STACK_BASE (USER_STACK_TOP - USER_STACK_SIZE)

uint64_t user_image_end(void);
int user_run_shell(void);

#endif
