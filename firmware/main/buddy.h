#pragma once

#include "board.h"
#include "buddy_pack.h"

typedef enum {
    BUDDY_IDLE,
    BUDDY_BLINK,
    BUDDY_EXCITED,
    BUDDY_THINKING,
    BUDDY_LISTENING,
    BUDDY_TALKING,
    BUDDY_WORKING,
    BUDDY_WARNING,
    BUDDY_TIRED,
    BUDDY_SLEEPING,
    BUDDY_SUCCESS,
    BUDDY_WALKING,
    BUDDY_GREETING,
    BUDDY_CONFUSED,
    BUDDY_LOVE,
    BUDDY_DIZZY,
    BUDDY_SHY,
    BUDDY_CHARGING,
    BUDDY_CURIOUS,
    BUDDY_SNEAKY,
    BUDDY_HAPPY,
    BUDDY_WINK,
    BUDDY_SURPRISED,
    BUDDY_SAD,
    BUDDY_ANGRY,
    BUDDY_PROUD,
    BUDDY_LAUGHING,
    BUDDY_FACEPALM,
    BUDDY_RELIEVED,
    BUDDY_DETERMINED,
    BUDDY_NERVOUS,
    BUDDY_COMFORTING,
    BUDDY_MEDITATING,
    BUDDY_APPLAUDING,
    BUDDY_SILLY,
    BUDDY_SIDE_EYE,
    BUDDY_POSE_COUNT = 400,
} buddy_pose_t;

const char *buddy_pose_name(buddy_pose_t pose);
unsigned buddy_pose_count(void);
unsigned buddy_motion_frame(buddy_pose_t pose, uint32_t elapsed_ms, bool reduced_motion);
void buddy_render(buddy_pose_t pose, uint32_t elapsed_ms, bool reduced_motion, int x, int y, int size,
                  int stripe_y, uint16_t pixels[SCREEN_W * STRIPE_H]);
