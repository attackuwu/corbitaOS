#ifndef CORBITA_USER_CMD_H
#define CORBITA_USER_CMD_H

void cmd_cpu(void);
void cmd_fetch(void);
void cmd_fsinfo(void);
void cmd_ls(const char *arg);
void cmd_cd(const char *arg);
void cmd_cat(const char *arg);

void cmd_pci(void);
void cmd_virtio(void);
void cmd_mem(void);
void cmd_lsblk(void);
void cmd_part(const char *arg);
void cmd_mkfs(const char *arg);

void cmd_mkdir(const char *arg);
void cmd_touch(const char *arg);
void cmd_write(const char *arg);
void cmd_rm(const char *arg);
void cmd_mv(const char *arg);
void cmd_cp(const char *arg);

#endif
