#ifndef CORBITA_VMM_H
#define CORBITA_VMM_H

#include <stdint.h>

#define VMM_PRESENT 0x001ULL
#define VMM_WRITE 0x002ULL
#define VMM_USER 0x004ULL
#define VMM_PWT 0x008ULL
#define VMM_PCD 0x010ULL
#define VMM_PS 0x080ULL
#define VMM_NX (1ULL << 63)

#define VMM_KERNEL_FLAGS (VMM_PRESENT | VMM_WRITE)
#define VMM_USER_FLAGS (VMM_PRESENT | VMM_WRITE | VMM_USER)

int vmm_init(void);
int vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags);
int vmm_umap_page(uint64_t virtual_address);
uint64_t vmm_get_pml4_phys(void);
int vmm_is_active(void);

#endif
