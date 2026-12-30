#include "virtio_gpu.h"
#include "pmm.h"
#include "virtio.h"

/* Команды управления virtio-gpu (controlq). */
#define VIRTIO_GPU_CMD_GET_DISPLAY_INFO         0x0100u
#define VIRTIO_GPU_CMD_RESOURCE_CREATE_2D       0x0101u
#define VIRTIO_GPU_CMD_SET_SCANOUT              0x0103u
#define VIRTIO_GPU_CMD_RESOURCE_FLUSH           0x0104u
#define VIRTIO_GPU_CMD_TRANSFER_TO_HOST_2D      0x0105u
#define VIRTIO_GPU_CMD_RESOURCE_ATTACH_BACKING  0x0106u

#define VIRTIO_GPU_RESP_OK_NODATA               0x1100u
#define VIRTIO_GPU_RESP_OK_DISPLAY_INFO         0x1101u

#define VIRTIO_GPU_FORMAT_B8G8R8X8_UNORM        2u

#define VIRTIO_GPU_RESOURCE_ID                  1u
#define VIRTIO_GPU_MAX_SCANOUTS                 16u
#define VIRTIO_GPU_CMD_TIMEOUT                  20000000u
#define VIRTIO_GPU_PREFERRED_WIDTH              1280u
#define VIRTIO_GPU_PREFERRED_HEIGHT             720u

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t flags;
    uint64_t fence_id;
    uint32_t ctx_id;
    uint32_t padding;
} VIRTIO_GPU_CTRL_HDR;

typedef struct __attribute__((packed)) {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
} VIRTIO_GPU_RECT;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_RECT rect;
    uint32_t enabled;
    uint32_t flags;
} VIRTIO_GPU_DISPLAY_ONE;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    VIRTIO_GPU_DISPLAY_ONE pmodes[VIRTIO_GPU_MAX_SCANOUTS];
} VIRTIO_GPU_RESP_DISPLAY_INFO;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    uint32_t resource_id;
    uint32_t format;
    uint32_t width;
    uint32_t height;
} VIRTIO_GPU_RESOURCE_CREATE_2D;

typedef struct __attribute__((packed)) {
    uint64_t addr;
    uint32_t length;
    uint32_t padding;
} VIRTIO_GPU_MEM_ENTRY;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    uint32_t resource_id;
    uint32_t nr_entries;
    VIRTIO_GPU_MEM_ENTRY entries[1];
} VIRTIO_GPU_RESOURCE_ATTACH_BACKING;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    VIRTIO_GPU_RECT rect;
    uint32_t scanout_id;
    uint32_t resource_id;
} VIRTIO_GPU_SET_SCANOUT;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    VIRTIO_GPU_RECT rect;
    uint64_t offset;
    uint32_t resource_id;
    uint32_t padding;
} VIRTIO_GPU_TRANSFER_TO_HOST_2D;

typedef struct __attribute__((packed)) {
    VIRTIO_GPU_CTRL_HDR hdr;
    VIRTIO_GPU_RECT rect;
    uint32_t resource_id;
    uint32_t padding;
} VIRTIO_GPU_RESOURCE_FLUSH;

static VIRTIO_DEV *g_gpu_dev;
static VIRTQ_SPLIT g_gpu_vq;
static int g_gpu_ready;
static uint32_t *g_gpu_fb;
static uint32_t g_gpu_width;
static uint32_t g_gpu_height;
static uint32_t g_gpu_pitch;
static uint64_t g_gpu_fb_phys;
static size_t g_gpu_fb_frames;

static VIRTIO_GPU_RESOURCE_CREATE_2D g_req_create;
static VIRTIO_GPU_RESOURCE_ATTACH_BACKING g_req_attach;
static VIRTIO_GPU_SET_SCANOUT g_req_scanout;
static VIRTIO_GPU_TRANSFER_TO_HOST_2D g_req_transfer;
static VIRTIO_GPU_RESOURCE_FLUSH g_req_flush;
static VIRTIO_GPU_CTRL_HDR g_req_hdr;
static VIRTIO_GPU_CTRL_HDR g_resp_hdr __attribute__((aligned(16)));
static VIRTIO_GPU_RESP_DISPLAY_INFO g_resp_display __attribute__((aligned(16)));

static void gpu_zero(void *ptr, size_t length)
{
    uint8_t *p = (uint8_t *)ptr;
    size_t i;

    for (i = 0u; i < length; ++i) {
        p[i] = 0u;
    }
}

static void gpu_hdr(VIRTIO_GPU_CTRL_HDR *hdr, uint32_t type)
{
    hdr->type = type;
    hdr->flags = 0u;
    hdr->fence_id = 0ULL;
    hdr->ctx_id = 0u;
    hdr->padding = 0u;
}

static int gpu_submit(const void *req, uint32_t req_len,
                      void *resp, uint32_t resp_len)
{
    uint16_t slot;
    uint32_t timeout = VIRTIO_GPU_CMD_TIMEOUT;

    g_gpu_vq.desc[0].addr  = (uint64_t)(uintptr_t)req;
    g_gpu_vq.desc[0].len   = req_len;
    g_gpu_vq.desc[0].flags = VRING_DESC_F_NEXT;
    g_gpu_vq.desc[0].next  = 1u;

    g_gpu_vq.desc[1].addr  = (uint64_t)(uintptr_t)resp;
    g_gpu_vq.desc[1].len   = resp_len;
    g_gpu_vq.desc[1].flags = VRING_DESC_F_WRITE;
    g_gpu_vq.desc[1].next  = 0u;

    slot = (uint16_t)(g_gpu_vq.avail->idx % g_gpu_vq.size);
    g_gpu_vq.avail->ring[slot] = 0u;
    __asm__ volatile("" ::: "memory");
    g_gpu_vq.avail->idx = (uint16_t)(g_gpu_vq.avail->idx + 1u);
    __asm__ volatile("" ::: "memory");

    virtio_notify_queue(g_gpu_dev, 0u, &g_gpu_vq);

    while (g_gpu_vq.used->idx == g_gpu_vq.last_used_idx && timeout-- > 0u) {
        __asm__ volatile("pause");
    }
    if (g_gpu_vq.used->idx == g_gpu_vq.last_used_idx) {
        return 0;
    }
    g_gpu_vq.last_used_idx = g_gpu_vq.used->idx;
    return 1;
}

static int gpu_command_nodata(const void *req, uint32_t req_len)
{
    g_resp_hdr.type = 0u;
    if (!gpu_submit(req, req_len, &g_resp_hdr, (uint32_t)sizeof(g_resp_hdr))) {
        return 0;
    }
    return g_resp_hdr.type == VIRTIO_GPU_RESP_OK_NODATA;
}

int virtio_gpu_init(void)
{
    size_t i;
    size_t n = virtio_device_count();
    uint32_t width = 0u;
    uint32_t height = 0u;
    uint64_t fb_size;
    size_t frames;

    g_gpu_ready = 0;
    g_gpu_dev = NULL;
    g_gpu_fb = NULL;
    g_gpu_fb_phys = 0ULL;
    g_gpu_fb_frames = 0u;

    for (i = 0u; i < n; ++i) {
        VIRTIO_DEV *v = virtio_get_device(i);
        if (v != NULL && v->is_modern && v->pci->device_id == VIRTIO_DEV_GPU_MODERN) {
            /* Согласование возможностей с обязательным VIRTIO_F_VERSION_1. */
            if (virtio_negotiate_modern(v, 0u) != 0) {
                continue;
            }
            /* Поднимаем только очередь 0 (controlq); cursorq (1) не нужна. */
            if (virtio_setup_split_queue(v, 0u, &g_gpu_vq) != 0) {
                continue;
            }
            v->common->device_status = (uint8_t)(
                VIRTIO_STATUS_ACKNOWLEDGE |
                VIRTIO_STATUS_DRIVER |
                VIRTIO_STATUS_FEATURES_OK |
                VIRTIO_STATUS_DRIVER_OK);
            g_gpu_dev = v;
            break;
        }
    }
    if (g_gpu_dev == NULL) {
        return 0;
    }

    /* 1. Параметры экрана. */
    gpu_zero(&g_resp_display, sizeof(g_resp_display));
    gpu_hdr(&g_req_hdr, VIRTIO_GPU_CMD_GET_DISPLAY_INFO);
    if (!gpu_submit(&g_req_hdr, (uint32_t)sizeof(g_req_hdr),
                    &g_resp_display, (uint32_t)sizeof(g_resp_display)) ||
        g_resp_display.hdr.type != VIRTIO_GPU_RESP_OK_DISPLAY_INFO) {
        return 0;
    }
    /* Нужен хотя бы один активный выход; разрешение задаём сами (1280x720). */
    for (i = 0u; i < VIRTIO_GPU_MAX_SCANOUTS; ++i) {
        if (g_resp_display.pmodes[i].enabled != 0u) {
            width = VIRTIO_GPU_PREFERRED_WIDTH;
            height = VIRTIO_GPU_PREFERRED_HEIGHT;
            break;
        }
    }
    if (width == 0u || height == 0u) {
        return 0;
    }

    /* 2. 2D-ресурс в формате B8G8R8X8_UNORM (0x00RRGGBB в памяти). */
    gpu_zero(&g_req_create, sizeof(g_req_create));
    gpu_hdr(&g_req_create.hdr, VIRTIO_GPU_CMD_RESOURCE_CREATE_2D);
    g_req_create.resource_id = VIRTIO_GPU_RESOURCE_ID;
    g_req_create.format = VIRTIO_GPU_FORMAT_B8G8R8X8_UNORM;
    g_req_create.width = width;
    g_req_create.height = height;
    if (!gpu_command_nodata(&g_req_create, (uint32_t)sizeof(g_req_create))) {
        return 0;
    }

    /* 3. Буфер фреймбуфера в физической памяти (непрерывный участок). */
    fb_size = (uint64_t)width * (uint64_t)height * 4ULL;
    frames = (size_t)((fb_size + PMM_FRAME_SIZE - 1ULL) / PMM_FRAME_SIZE);
    g_gpu_fb_phys = pmm_alloc_contiguous(frames);
    if (g_gpu_fb_phys == 0ULL) {
        return 0;
    }
    g_gpu_fb_frames = frames;
    g_gpu_fb = (uint32_t *)(uintptr_t)g_gpu_fb_phys;

    gpu_zero(&g_req_attach, sizeof(g_req_attach));
    gpu_hdr(&g_req_attach.hdr, VIRTIO_GPU_CMD_RESOURCE_ATTACH_BACKING);
    g_req_attach.resource_id = VIRTIO_GPU_RESOURCE_ID;
    g_req_attach.nr_entries = 1u;
    g_req_attach.entries[0].addr = g_gpu_fb_phys;
    g_req_attach.entries[0].length = (uint32_t)fb_size;
    g_req_attach.entries[0].padding = 0u;
    if (!gpu_command_nodata(&g_req_attach, (uint32_t)sizeof(g_req_attach))) {
        for (i = 0u; i < frames; ++i) {
            pmm_free_frame(g_gpu_fb_phys + (uint64_t)i * PMM_FRAME_SIZE);
        }
        g_gpu_fb_phys = 0ULL;
        g_gpu_fb_frames = 0u;
        return 0;
    }

    /* 4. Привязка ресурса к scanout 0. */
    gpu_zero(&g_req_scanout, sizeof(g_req_scanout));
    gpu_hdr(&g_req_scanout.hdr, VIRTIO_GPU_CMD_SET_SCANOUT);
    g_req_scanout.rect.x = 0u;
    g_req_scanout.rect.y = 0u;
    g_req_scanout.rect.width = width;
    g_req_scanout.rect.height = height;
    g_req_scanout.scanout_id = 0u;
    g_req_scanout.resource_id = VIRTIO_GPU_RESOURCE_ID;
    if (!gpu_command_nodata(&g_req_scanout, (uint32_t)sizeof(g_req_scanout))) {
        return 0;
    }

    g_gpu_width = width;
    g_gpu_height = height;
    g_gpu_pitch = width * 4u;
    g_gpu_ready = 1;
    return 1;
}

int virtio_gpu_ready(void)
{
    return g_gpu_ready;
}

uint32_t virtio_gpu_width(void)
{
    return g_gpu_width;
}

uint32_t virtio_gpu_height(void)
{
    return g_gpu_height;
}

uint32_t virtio_gpu_pitch(void)
{
    return g_gpu_pitch;
}

uint32_t *virtio_gpu_framebuffer(void)
{
    return g_gpu_fb;
}

int virtio_gpu_present(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    if (!g_gpu_ready || g_gpu_fb == NULL) {
        return 0;
    }
    if (x >= g_gpu_width || y >= g_gpu_height) {
        return 1;
    }
    if (width > g_gpu_width - x) {
        width = g_gpu_width - x;
    }
    if (height > g_gpu_height - y) {
        height = g_gpu_height - y;
    }
    if (width == 0u || height == 0u) {
        return 1;
    }

    /* 1. Копируем изменённую область в хост. */
    gpu_zero(&g_req_transfer, sizeof(g_req_transfer));
    gpu_hdr(&g_req_transfer.hdr, VIRTIO_GPU_CMD_TRANSFER_TO_HOST_2D);
    g_req_transfer.rect.x = x;
    g_req_transfer.rect.y = y;
    g_req_transfer.rect.width = width;
    g_req_transfer.rect.height = height;
    g_req_transfer.offset = (uint64_t)((uint64_t)y * g_gpu_width + x) * 4ULL;
    g_req_transfer.resource_id = VIRTIO_GPU_RESOURCE_ID;
    g_req_transfer.padding = 0u;
    if (!gpu_command_nodata(&g_req_transfer, (uint32_t)sizeof(g_req_transfer))) {
        return 0;
    }

    /* 2. Обновляем картинку на экране. */
    gpu_zero(&g_req_flush, sizeof(g_req_flush));
    gpu_hdr(&g_req_flush.hdr, VIRTIO_GPU_CMD_RESOURCE_FLUSH);
    g_req_flush.rect.x = x;
    g_req_flush.rect.y = y;
    g_req_flush.rect.width = width;
    g_req_flush.rect.height = height;
    g_req_flush.resource_id = VIRTIO_GPU_RESOURCE_ID;
    g_req_flush.padding = 0u;
    return gpu_command_nodata(&g_req_flush, (uint32_t)sizeof(g_req_flush));
}
