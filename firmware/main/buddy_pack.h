#pragma once

#include <stdbool.h>
#include <stdint.h>

#define BUDDY_PACK_FILE "/sd/BUDDY.NSP"
#define BUDDY_PACK_MAX 128u
#define BUDDY_PACK_FRAME_MAX 8u
#define BUDDY_PACK_GRID 24u
#define BUDDY_PACK_FRAME_BYTES (BUDDY_PACK_GRID * BUDDY_PACK_GRID / 2u)

typedef enum {
    BUDDY_PACK_OK,
    BUDDY_PACK_MISSING,
    BUDDY_PACK_INVALID,
    BUDDY_PACK_IO_ERROR,
    BUDDY_PACK_NO_MEMORY,
} buddy_pack_result_t;

/* Call from the UI task while microSD is available. Importing a new index
 * invalidates the selected external pose. Never call in the stripe renderer. */
buddy_pack_result_t buddy_pack_refresh(const char *path);
bool buddy_pack_activate(unsigned pose, const char *path);
void buddy_pack_clear(void);

typedef struct {
    uint16_t palette[16];
    uint16_t dwell[BUDDY_PACK_FRAME_MAX];
    uint8_t pixels[BUDDY_PACK_FRAME_MAX][BUDDY_PACK_FRAME_BYTES];
    unsigned count;
    unsigned still;
    bool loop;
} buddy_pack_pose_t;

/* Accessors used by the renderer after indexing and selection. */
unsigned buddy_pack_external_count(void);
const char *buddy_pack_external_name(unsigned pose);
const buddy_pack_pose_t *buddy_pack_active_pose(unsigned pose);
