#include "buddy.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HEADER_SIZE = 8, NAME_SIZE = 24, PALETTE_OFFSET = 28, CRC_OFFSET = 60, RECORD_SIZE = 64 };

typedef struct {
    char name[NAME_SIZE];
    uint32_t offset;
    uint32_t crc;
} index_entry_t;

static index_entry_t *entries;
static unsigned entry_count;
static unsigned active_id = BUDDY_POSE_COUNT - 1;
static buddy_pack_pose_t *active;

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)((unsigned)p[0] | (unsigned)p[1] << 8);
}

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)le16(p) | (uint32_t)le16(p + 2) << 16;
}

static uint32_t crc_add(uint32_t crc, const uint8_t *data, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320));
    }
    return crc;
}

static bool read_bytes(FILE *file, void *buffer, size_t count) {
    return fread(buffer, 1, count, file) == count;
}

static bool valid_name(const uint8_t *text) {
    const uint8_t *end = memchr(text, 0, NAME_SIZE);
    if (!end || end == text || text[0] == ' ' || end[-1] == ' ')
        return false;
    for (const uint8_t *c = text; c < end; ++c)
        if (*c < 32 || *c > 126)
            return false;
    for (const uint8_t *c = end + 1; c < text + NAME_SIZE; ++c)
        if (*c != 0)
            return false;
    return true;
}

static bool header(FILE *file, unsigned *count) {
    uint8_t bytes[HEADER_SIZE];
    if (!read_bytes(file, bytes, sizeof bytes) || memcmp(bytes, "NSPK", 4) || bytes[4] != 1 ||
        bytes[5] == 0 || bytes[5] > BUDDY_PACK_MAX || bytes[6] != BUDDY_PACK_GRID ||
        bytes[7] != BUDDY_PACK_GRID)
        return false;
    *count = bytes[5];
    return true;
}

static bool read_pose(FILE *file, uint8_t bytes[RECORD_SIZE], buddy_pack_pose_t *destination) {
    if (!read_bytes(file, bytes, RECORD_SIZE) || !valid_name(bytes))
        return false;
    unsigned count = bytes[24], still = bytes[25], flags = bytes[26];
    if (!count || count > BUDDY_PACK_FRAME_MAX || still >= count || flags > 1 || bytes[27] != 0 ||
        le16(bytes + PALETTE_OFFSET) != 0)
        return false;

    uint32_t crc = crc_add(UINT32_MAX, bytes, CRC_OFFSET);
    uint8_t dwell[BUDDY_PACK_FRAME_MAX * 2];
    if (!read_bytes(file, dwell, count * 2u))
        return false;
    crc = crc_add(crc, dwell, count * 2u);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t duration = le16(dwell + i * 2u);
        if (duration < 50 || duration > 5000)
            return false;
        if (destination)
            destination->dwell[i] = duration;
    }
    uint8_t scratch[BUDDY_PACK_FRAME_BYTES];
    bool visible = false;
    for (unsigned i = 0; i < count; ++i) {
        uint8_t *pixels = destination ? destination->pixels[i] : scratch;
        if (!read_bytes(file, pixels, sizeof scratch))
            return false;
        crc = crc_add(crc, pixels, sizeof scratch);
        if (!visible)
            for (unsigned j = 0; j < sizeof scratch; ++j) {
                if (pixels[j]) {
                    visible = true;
                    break;
                }
            }
    }
    if (!visible || ~crc != le32(bytes + CRC_OFFSET))
        return false;
    if (destination) {
        destination->count = count;
        destination->still = still;
        destination->loop = flags != 0;
        for (unsigned i = 0; i < 16; ++i)
            destination->palette[i] = le16(bytes + PALETTE_OFFSET + i * 2);
    }
    return true;
}

static void clear_active(void) {
    active_id = BUDDY_POSE_COUNT - 1;
    free(active);
    active = NULL;
}

void buddy_pack_clear(void) {
    clear_active();
    free(entries);
    entries = NULL;
    entry_count = 0;
}

buddy_pack_result_t buddy_pack_refresh(const char *path) {
    buddy_pack_clear();
    if (!path || !*path)
        return BUDDY_PACK_IO_ERROR;
    FILE *file = fopen(path, "rb");
    if (!file)
        return errno == ENOENT ? BUDDY_PACK_MISSING : BUDDY_PACK_IO_ERROR;

    unsigned count;
    bool valid = header(file, &count);
    index_entry_t *index = valid ? malloc(count * sizeof *index) : NULL;
    if (valid && !index) {
        fclose(file);
        return BUDDY_PACK_NO_MEMORY;
    }
    for (unsigned i = 0; valid && i < count; ++i) {
        long offset = ftell(file);
        uint8_t record[RECORD_SIZE];
        valid = offset >= 0 && read_pose(file, record, NULL);
        if (!valid)
            break;
        for (unsigned j = 0; j < i; ++j)
            if (!strcmp(index[j].name, (const char *)record))
                valid = false;
        if (!valid)
            break;
        memcpy(index[i].name, record, NAME_SIZE);
        index[i].offset = (uint32_t)offset;
        index[i].crc = le32(record + CRC_OFFSET);
    }
    if (valid)
        valid = fgetc(file) == EOF;
    bool io_error = ferror(file) != 0;
    if (fclose(file) != 0 || io_error) {
        free(index);
        return BUDDY_PACK_IO_ERROR;
    }
    if (!valid) {
        free(index);
        return BUDDY_PACK_INVALID;
    }
    entries = index;
    entry_count = count;
    return BUDDY_PACK_OK;
}

bool buddy_pack_activate(unsigned pose, const char *path) {
    active_id = BUDDY_POSE_COUNT - 1;
    if (pose < BUDDY_POSE_COUNT) {
        clear_active();
        return true;
    }
    unsigned index = pose - BUDDY_POSE_COUNT;
    if (index >= entry_count || !path || !*path) {
        clear_active();
        return false;
    }
    FILE *file = fopen(path, "rb");
    if (!file) {
        clear_active();
        return false;
    }
    if (!active)
        active = malloc(sizeof *active);
    unsigned count;
    uint8_t record[RECORD_SIZE];
    const index_entry_t *entry = &entries[index];
    bool valid = active && header(file, &count) && count == entry_count &&
                 fseek(file, (long)entry->offset, SEEK_SET) == 0 && read_pose(file, record, active) &&
                 le32(record + CRC_OFFSET) == entry->crc && !strcmp(entry->name, (const char *)record);
    if (fclose(file) != 0 || !valid) {
        clear_active();
        return false;
    }
    active_id = pose;
    return true;
}

unsigned buddy_pack_external_count(void) {
    return entry_count;
}

const char *buddy_pack_external_name(unsigned pose) {
    if (pose < BUDDY_POSE_COUNT || pose - BUDDY_POSE_COUNT >= entry_count)
        return NULL;
    return entries[pose - BUDDY_POSE_COUNT].name;
}

const buddy_pack_pose_t *buddy_pack_active_pose(unsigned pose) {
    return pose >= BUDDY_POSE_COUNT && pose == active_id ? active : NULL;
}
