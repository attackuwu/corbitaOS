#include <stddef.h>
#include <stdint.h>

#include "pmm.h"
#include "vmm.h"

/*
 * Virtual memory manager (4-level x86_64 paging).
 *
 * The kernel lives in a flat identity-mapped window covering the first 4 GiB
 * of physical memory with 2 MiB supervisor-only pages. That keeps the kernel
 * image, PMM frames, ACPI tables and the GOP framebuffer reachable without
 * extra translation. Userspace is mapped into a separate PML4 slot with 4 KiB
 * pages carrying the USER bit, so ring 3 can never reach the identity map.
 */

#define ADDR_MASK 0x000FFFFFFFFFF000ULL
#define ENTRIES_PER_TABLE 512u

static uint64_t *g_pml4;
static uint64_t g_pml4_physical;
static int g_vmm_active;

static uint64_t *table_from_entry(uint64_t entry)
{
    return (uint64_t *)(uintptr_t)(entry & ADDR_MASK);
}

static uint64_t *vmm_alloc_table(void)
{
    uint64_t frame = pmm_alloc_frame();
    if (frame == 0ULL) {
        return NULL;
    }
    return (uint64_t *)(uintptr_t)frame;
}

static uint64_t *vmm_next_table(uint64_t *table, size_t index, uint64_t flags)
{
    uint64_t entry = table[index];

    if ((entry & VMM_PRESENT) == 0ULL) {
        uint64_t *next = vmm_alloc_table();
        if (next == NULL) {
            return NULL;
        }
        table[index] = ((uint64_t)(uintptr_t)next & ADDR_MASK) |
                       VMM_PRESENT | VMM_WRITE |
                       ((flags & VMM_USER) != 0ULL ? VMM_USER : 0ULL);
        return next;
    }
    if ((entry & VMM_PS) != 0ULL) {
        return NULL; /* Refuse to split a huge page silently. */
    }
    return table_from_entry(entry);
}

int vmm_init(void)
{
    uint64_t i;

    g_vmm_active = 0;

    g_pml4_physical = pmm_alloc_frame();
    if (g_pml4_physical == 0ULL) {
        return -1;
    }
    g_pml4 = (uint64_t *)(uintptr_t)g_pml4_physical;

    /* PML4[0] covers 0..512 GiB; map the first 4 GiB as 2 MiB pages. */
    uint64_t pdpt_physical = pmm_alloc_frame();
    if (pdpt_physical == 0ULL) {
        return -1;
    }
    uint64_t *pdpt = (uint64_t *)(uintptr_t)pdpt_physical;
    g_pml4[0] = pdpt_physical | VMM_KERNEL_FLAGS;

    for (i = 0; i < 4ULL; ++i) {
        uint64_t pd_physical = pmm_alloc_frame();
        uint64_t *pd;
        uint64_t j;

        if (pd_physical == 0ULL) {
            return -1;
        }
        pd = (uint64_t *)(uintptr_t)pd_physical;
        pdpt[i] = pd_physical | VMM_KERNEL_FLAGS;

        for (j = 0; j < ENTRIES_PER_TABLE; ++j) {
            uint64_t physical = ((i * ENTRIES_PER_TABLE) + j) * 0x200000ULL;
            pd[j] = physical | VMM_PRESENT | VMM_WRITE | VMM_PS;
        }
    }

    g_vmm_active = 1;
    __asm__ volatile("movq %0, %%cr3" : : "r"(g_pml4_physical) : "memory");
    return 0;
}

int vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags)
{
    size_t pml4_index;
    size_t pdpt_index;
    size_t pd_index;
    size_t pt_index;
    uint64_t *pdpt;
    uint64_t *pd;
    uint64_t *pt;

    if (!g_vmm_active || g_pml4 == NULL) {
        return -1;
    }
    if ((virtual_address & 0xFFFULL) != 0ULL || (physical_address & 0xFFFULL) != 0ULL) {
        return -1;
    }

    pml4_index = (size_t)((virtual_address >> 39) & 0x1FFULL);
    pdpt_index = (size_t)((virtual_address >> 30) & 0x1FFULL);
    pd_index = (size_t)((virtual_address >> 21) & 0x1FFULL);
    pt_index = (size_t)((virtual_address >> 12) & 0x1FFULL);

    pdpt = vmm_next_table(g_pml4, pml4_index, flags);
    if (pdpt == NULL) {
        return -1;
    }
    pd = vmm_next_table(pdpt, pdpt_index, flags);
    if (pd == NULL) {
        return -1;
    }
    pt = vmm_next_table(pd, pd_index, flags);
    if (pt == NULL) {
        return -1;
    }
    if (pt[pt_index] != 0ULL) {
        return -1; /* Already mapped. */
    }

    pt[pt_index] = (physical_address & ADDR_MASK) | flags | VMM_PRESENT;
    __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 0;
}

int vmm_umap_page(uint64_t virtual_address)
{
    size_t pml4_index;
    size_t pdpt_index;
    size_t pd_index;
    size_t pt_index;
    uint64_t entry;
    uint64_t *pdpt;
    uint64_t *pd;
    uint64_t *pt;

    if (!g_vmm_active || g_pml4 == NULL) {
        return -1;
    }

    pml4_index = (size_t)((virtual_address >> 39) & 0x1FFULL);
    pdpt_index = (size_t)((virtual_address >> 30) & 0x1FFULL);
    pd_index = (size_t)((virtual_address >> 21) & 0x1FFULL);
    pt_index = (size_t)((virtual_address >> 12) & 0x1FFULL);

    entry = g_pml4[pml4_index];
    if ((entry & VMM_PRESENT) == 0ULL) {
        return -1;
    }
    pdpt = table_from_entry(entry);
    entry = pdpt[pdpt_index];
    if ((entry & VMM_PRESENT) == 0ULL || (entry & VMM_PS) != 0ULL) {
        return -1;
    }
    pd = table_from_entry(entry);
    entry = pd[pd_index];
    if ((entry & VMM_PRESENT) == 0ULL || (entry & VMM_PS) != 0ULL) {
        return -1;
    }
    pt = table_from_entry(entry);
    if ((pt[pt_index] & VMM_PRESENT) == 0ULL) {
        return -1;
    }

    pt[pt_index] = 0ULL;
    __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 0;
}

uint64_t vmm_get_pml4_phys(void)
{
    return g_pml4_physical;
}

int vmm_is_active(void)
{
    return g_vmm_active;
}
