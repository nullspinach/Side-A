#include "buddy.h"

#include <string.h>

#define RGB(r, g, b) ((uint16_t)((((r) & 248) << 8) | (((g) & 252) << 3) | ((b) >> 3)))

enum { GRID = 30, ART = 24 };

typedef enum {
    OPEN,
    HALF,
    CLOSED,
    BRIGHT,
    SMILE,
    STERN,
    DOWNCAST,
    HEART,
    SPIRAL,
    WINKING,
    WIDE,
    TEARFUL,
    ANGRY_EYES,
    FOCUSED,
    SIDE_GLANCE,
    STARBURST,
    SHINE,
    VOLT_EYE,
    CRESCENT,
    CROSS_EYE,
    RING_EYE,
    VISOR,
} eyes_t;
typedef enum {
    NONE,
    BOUNCE,
    THOUGHT,
    LISTEN,
    SPEECH,
    CONSOLE,
    ALERT,
    TIRE,
    DREAM,
    CONFETTI,
    STEP,
    WAVE,
    QUESTION,
    FLOAT_HEART,
    ORBIT,
    BLUSH,
    BOLT,
    PEEK,
    TIPTOE,
    GRIN,
    WINK_FLASH,
    GASP,
    WEEP,
    STEAM,
    HANDS_ON_HIPS,
    CHUCKLE,
    PALM,
    SIGH,
    BRACE,
    FIDGET,
    OPEN_ARMS,
    BREATH,
    CLAP,
    TONGUE,
    EYEBROW,
} action_t;

typedef struct {
    uint16_t dwell;
    eyes_t eyes;
    action_t action;
    int8_t x, y, lean, accent;
} pose_frame_t;

typedef struct {
    const pose_frame_t *frames;
    unsigned count;
    unsigned still;
    bool loop;
    const char *name;
} clip_t;

/* Each clip controls the eye shape, lean, body position and its own moving
 * prop or gesture. A positive screen y position lowers the whole character. */
static const pose_frame_t idle[] = {
    {1700, OPEN, NONE, 0, 0, 0, 0}, {110, HALF, NONE, 0, 0, 0, 0},  {95, CLOSED, NONE, 0, 0, 0, 0},
    {110, HALF, NONE, 0, 0, 0, 0},  {1250, OPEN, NONE, 0, 0, 0, 0}, {340, OPEN, NONE, 0, -1, 1, 0},
};
static const pose_frame_t blink[] = {
    {130, OPEN, NONE, 0, 0, 0, 0}, {135, HALF, NONE, 0, 1, 0, 0}, {150, CLOSED, NONE, 0, 1, 0, 0},
    {140, HALF, NONE, 0, 0, 0, 0}, {340, OPEN, NONE, 0, 0, 0, 0},
};
static const pose_frame_t excited[] = {
    {180, BRIGHT, BOUNCE, 0, 1, 0, 0},   {145, SMILE, BOUNCE, 0, -2, 1, 1},
    {175, BRIGHT, BOUNCE, 0, -3, -1, 2}, {160, SMILE, BOUNCE, 0, 0, 0, 1},
    {240, BRIGHT, BOUNCE, 0, 1, 0, 0},
};
static const pose_frame_t thinking[] = {
    {360, OPEN, THOUGHT, -1, 0, -1, 1},
    {400, HALF, THOUGHT, -1, 0, -1, 2},
    {400, OPEN, THOUGHT, -1, 0, -1, 3},
    {320, OPEN, THOUGHT, 0, 0, 0, 0},
};
static const pose_frame_t listening[] = {
    {370, BRIGHT, LISTEN, -1, 0, 1, 0},
    {335, BRIGHT, LISTEN, -1, -1, 1, 1},
    {335, OPEN, LISTEN, 0, 0, 1, 2},
    {305, BRIGHT, LISTEN, -1, 0, 0, 1},
};
static const pose_frame_t talking[] = {
    {130, OPEN, SPEECH, 0, 0, 0, 0},    {125, OPEN, SPEECH, 0, -1, 1, 1},
    {155, BRIGHT, SPEECH, 0, -1, 0, 2}, {115, HALF, SPEECH, 0, 0, 0, 1},
    {170, OPEN, SPEECH, 0, 0, -1, 0},
};
static const pose_frame_t working[] = {
    {220, HALF, CONSOLE, 0, 1, 0, 0},
    {195, OPEN, CONSOLE, 0, 1, -1, 1},
    {225, OPEN, CONSOLE, 0, 1, 1, 2},
    {220, HALF, CONSOLE, 0, 0, 0, 3},
};
static const pose_frame_t warning[] = {
    {205, STERN, ALERT, -1, 0, -1, 0},
    {180, BRIGHT, ALERT, 1, 0, 1, 1},
    {205, STERN, ALERT, 0, 1, 0, 2},
    {425, STERN, ALERT, 0, 0, 0, 1},
};
static const pose_frame_t tired[] = {
    {525, DOWNCAST, TIRE, 0, 1, 0, 0},
    {240, HALF, TIRE, 0, 2, -1, 1},
    {225, CLOSED, TIRE, 0, 2, -1, 2},
    {640, DOWNCAST, TIRE, 0, 1, 0, 1},
};
static const pose_frame_t sleeping[] = {
    {600, CLOSED, DREAM, 0, 2, -1, 0},
    {565, CLOSED, DREAM, 0, 1, -1, 1},
    {600, CLOSED, DREAM, 0, 2, -1, 2},
    {395, CLOSED, DREAM, 0, 2, 0, 3},
};
static const pose_frame_t success[] = {
    {165, OPEN, CONFETTI, 0, 1, 0, 0},    {170, SMILE, CONFETTI, 0, -3, 1, 1},
    {210, SMILE, CONFETTI, 0, -1, -1, 2}, {270, BRIGHT, CONFETTI, 0, 0, 0, 3},
    {400, SMILE, CONFETTI, 0, 0, 0, 4},
};
static const pose_frame_t walking[] = {
    {150, OPEN, STEP, -2, 0, -1, 0}, {145, OPEN, STEP, -1, -1, 1, 1}, {150, OPEN, STEP, 0, 0, 0, 2},
    {145, OPEN, STEP, 1, -1, -1, 3}, {150, OPEN, STEP, 2, 0, 1, 4},   {145, OPEN, STEP, 0, -1, 0, 5},
};
static const pose_frame_t greeting[] = {
    {220, OPEN, WAVE, -1, 0, -1, 0}, {185, SMILE, WAVE, -1, -1, 0, 1}, {185, SMILE, WAVE, -1, -1, 0, 2},
    {185, SMILE, WAVE, -1, 0, 1, 1}, {345, OPEN, WAVE, -1, 0, 0, 0},
};
static const pose_frame_t confused[] = {
    {430, HALF, QUESTION, 0, 0, -2, 0},
    {330, BRIGHT, QUESTION, 0, 0, 2, 1},
    {230, HALF, QUESTION, 0, 1, 0, 2},
    {520, OPEN, QUESTION, 0, 0, -1, 1},
};
static const pose_frame_t love[] = {
    {340, HEART, FLOAT_HEART, 0, 0, 0, 0},
    {300, HEART, FLOAT_HEART, 0, -1, 1, 1},
    {360, SMILE, FLOAT_HEART, 0, -2, -1, 2},
    {480, HEART, FLOAT_HEART, 0, 0, 0, 3},
};
static const pose_frame_t dizzy[] = {
    {217, SPIRAL, ORBIT, -1, 0, -2, 0},
    {218, SPIRAL, ORBIT, 0, 1, 0, 1},
    {215, SPIRAL, ORBIT, 1, 0, 2, 2},
    {218, SPIRAL, ORBIT, 0, -1, 0, 3},
};
static const pose_frame_t shy[] = {
    {450, HALF, BLUSH, -1, 1, -1, 0},
    {410, DOWNCAST, BLUSH, -1, 2, -1, 1},
    {450, OPEN, BLUSH, 0, 0, 1, 2},
    {375, CLOSED, BLUSH, -1, 1, 0, 1},
};
static const pose_frame_t charging[] = {
    {380, CLOSED, BOLT, -1, 1, 0, 0},
    {360, HALF, BOLT, -1, 1, 1, 1},
    {450, BRIGHT, BOLT, -1, -1, 0, 2},
    {345, OPEN, BOLT, -1, 0, 0, 3},
};
static const pose_frame_t curious[] = {
    {340, OPEN, PEEK, -2, 1, -1, -1},
    {420, BRIGHT, PEEK, -1, -1, -2, -1},
    {335, OPEN, PEEK, 1, 0, 2, 1},
    {385, HALF, PEEK, 2, 1, 1, 1},
};
static const pose_frame_t sneaky[] = {
    {230, HALF, TIPTOE, -2, 2, -2, 0},
    {225, HALF, TIPTOE, -1, 1, -2, 1},
    {225, DOWNCAST, TIPTOE, 0, 2, 1, 2},
    {240, HALF, TIPTOE, 2, 2, 1, 3},
};
static const pose_frame_t happy[] = {
    {330, OPEN, GRIN, 0, 0, 0, 0},
    {260, SMILE, GRIN, 0, -1, 1, 1},
    {380, SMILE, GRIN, 1, -1, 0, 2},
    {320, SMILE, GRIN, 0, 0, -1, 1},
};
static const pose_frame_t wink[] = {
    {330, OPEN, WINK_FLASH, 0, 0, 0, 0},     {145, WINKING, WINK_FLASH, 0, 0, 1, 1},
    {400, WINKING, WINK_FLASH, 0, -1, 1, 2}, {210, BRIGHT, WINK_FLASH, 0, 0, -1, 3},
    {320, OPEN, WINK_FLASH, 0, 0, 0, 0},
};
static const pose_frame_t surprised[] = {
    {230, OPEN, GASP, 0, 0, 0, 0},
    {110, WIDE, GASP, 0, -2, 1, 1},
    {290, WIDE, GASP, 0, -3, -1, 2},
    {390, BRIGHT, GASP, 0, 0, 0, 3},
};
static const pose_frame_t sad[] = {
    {410, TEARFUL, WEEP, 0, 1, -1, 0},
    {330, TEARFUL, WEEP, 0, 2, -1, 1},
    {240, CLOSED, WEEP, -1, 2, 0, 2},
    {470, TEARFUL, WEEP, 0, 2, -1, 3},
};
static const pose_frame_t angry[] = {
    {280, ANGRY_EYES, STEAM, -1, 1, -1, 0},
    {180, ANGRY_EYES, STEAM, 1, 0, 1, 1},
    {310, ANGRY_EYES, STEAM, 0, 1, 0, 2},
    {420, STERN, STEAM, 0, 1, -1, 3},
};
static const pose_frame_t proud[] = {
    {280, OPEN, HANDS_ON_HIPS, 0, 1, -1, 0},
    {250, SMILE, HANDS_ON_HIPS, 0, 0, 1, 1},
    {530, CLOSED, HANDS_ON_HIPS, 0, -1, 1, 2},
    {370, SMILE, HANDS_ON_HIPS, 0, 0, 0, 3},
};
static const pose_frame_t laughing[] = {
    {210, SMILE, CHUCKLE, 0, 1, 0, 0},   {135, SMILE, CHUCKLE, -1, -1, 1, 1},
    {160, CLOSED, CHUCKLE, 1, 1, -1, 2}, {135, SMILE, CHUCKLE, 0, -2, 1, 3},
    {235, SMILE, CHUCKLE, 0, 0, 0, 1},
};
static const pose_frame_t facepalm[] = {
    {290, HALF, PALM, 0, 1, -1, 0},    {160, DOWNCAST, PALM, 0, 1, -1, 1},
    {450, CLOSED, PALM, -1, 2, -2, 2}, {240, CLOSED, PALM, -1, 1, -1, 3},
    {460, HALF, PALM, 0, 1, 0, 0},
};
static const pose_frame_t relieved[] = {
    {230, HALF, SIGH, 0, -1, 0, 0},
    {280, CLOSED, SIGH, 0, 0, 0, 1},
    {350, CLOSED, SIGH, -1, 1, -1, 2},
    {420, SMILE, SIGH, 0, 1, 0, 3},
};
static const pose_frame_t determined[] = {
    {255, OPEN, BRACE, -1, 1, -1, 0},
    {235, FOCUSED, BRACE, 0, 1, 1, 1},
    {460, FOCUSED, BRACE, 1, 0, 2, 2},
    {330, FOCUSED, BRACE, 0, 0, 1, 3},
};
static const pose_frame_t nervous[] = {
    {290, SIDE_GLANCE, FIDGET, -1, 0, -1, 0}, {195, WIDE, FIDGET, 1, 1, 1, 1},
    {250, SIDE_GLANCE, FIDGET, -1, 1, 0, 2},  {190, CLOSED, FIDGET, 1, 1, 1, 3},
    {330, HALF, FIDGET, 0, 1, -1, 1},
};
static const pose_frame_t comforting[] = {
    {345, OPEN, OPEN_ARMS, 0, 0, 0, 0},
    {375, SMILE, OPEN_ARMS, 0, 0, 1, 1},
    {530, SMILE, OPEN_ARMS, 0, -1, 0, 2},
    {465, HALF, OPEN_ARMS, 0, 0, -1, 3},
};
static const pose_frame_t meditating[] = {
    {480, CLOSED, BREATH, 0, 0, 0, 0},
    {520, CLOSED, BREATH, 0, -1, 0, 1},
    {585, CLOSED, BREATH, 0, -2, 0, 2},
    {485, CLOSED, BREATH, 0, -1, 0, 3},
};
static const pose_frame_t applauding[] = {
    {235, OPEN, CLAP, 0, 0, 0, 0},    {130, SMILE, CLAP, 0, 0, 1, 1},  {180, SMILE, CLAP, 0, -1, 0, 2},
    {135, CLOSED, CLAP, 0, 0, -1, 1}, {235, SMILE, CLAP, 0, -1, 0, 3},
};
static const pose_frame_t silly[] = {
    {230, OPEN, TONGUE, 0, 0, 0, 0},
    {290, WINKING, TONGUE, -1, 0, -2, 1},
    {285, SMILE, TONGUE, 1, -1, 2, 2},
    {320, WINKING, TONGUE, 0, 0, -1, 3},
};
static const pose_frame_t side_eye[] = {
    {365, HALF, EYEBROW, 0, 0, 0, 0},
    {250, SIDE_GLANCE, EYEBROW, 0, 0, 1, 1},
    {455, SIDE_GLANCE, EYEBROW, 0, 0, 0, 2},
    {370, HALF, EYEBROW, 0, 0, -1, 3},
};

static const pose_frame_t act0[] = {{120, FOCUSED, BRACE, 0, 1, 0, 0}, {85, FOCUSED, BRACE, 0, 2, 1, 1},
                                    {135, SMILE, BRACE, -1, -2, 0, 2}, {90, SMILE, BRACE, 0, -3, -1, 3},
                                    {140, STERN, BRACE, 1, 1, 1, 2},   {165, STERN, BRACE, 0, 0, 0, 1}};
static const pose_frame_t act1[] = {
    {120, CLOSED, STEAM, 0, -1, -2, 0},   {85, CLOSED, STEAM, 0, 2, 1, 1},
    {135, ANGRY_EYES, STEAM, 1, 0, 2, 2}, {90, ANGRY_EYES, STEAM, 0, -2, 1, 3},
    {140, SMILE, STEAM, -1, 2, -1, 2},    {165, SMILE, STEAM, 0, 0, -2, 1}};
static const pose_frame_t act2[] = {{120, OPEN, STEP, -2, 0, -1, 0},  {85, OPEN, STEP, -1, -2, 0, 1},
                                    {135, WINKING, STEP, 0, 0, 1, 2}, {90, WINKING, STEP, 2, 0, 1, 3},
                                    {140, BRIGHT, STEP, 1, -2, 0, 2}, {165, BRIGHT, STEP, 0, 0, -1, 1}};
static const pose_frame_t act3[] = {
    {120, SIDE_GLANCE, TIPTOE, 2, 1, -1, 0}, {85, SIDE_GLANCE, TIPTOE, 1, 0, -2, 1},
    {135, HALF, TIPTOE, 0, 1, -1, 2},        {90, HALF, TIPTOE, -2, 0, 0, 3},
    {140, WINKING, TIPTOE, -1, 1, 1, 2},     {165, WINKING, TIPTOE, 0, 0, 1, 1}};
static const pose_frame_t act4[] = {{120, BRIGHT, STEP, -1, 2, -1, 0}, {85, BRIGHT, STEP, -1, -1, 1, 1},
                                    {135, SMILE, STEP, 0, -3, 1, 2},   {90, SMILE, STEP, 2, -2, 2, 3},
                                    {140, WIDE, STEP, 1, 1, 0, 2},     {165, WIDE, STEP, 0, 1, -1, 1}};
static const pose_frame_t act5[] = {
    {120, WINKING, WAVE, 0, 0, -1, 0}, {85, WINKING, WAVE, -1, -1, -2, 1},
    {135, BRIGHT, WAVE, 0, -2, -1, 2}, {90, BRIGHT, WAVE, 1, -1, 1, 3},
    {140, SMILE, WAVE, 1, 0, 2, 2},    {165, SMILE, WAVE, 0, 1, 0, 1}};
static const pose_frame_t act6[] = {{120, FOCUSED, STEP, -2, 0, 2, 0}, {85, FOCUSED, STEP, 0, 1, -2, 1},
                                    {135, CLOSED, STEP, 2, 0, 1, 2},   {90, CLOSED, STEP, 1, -1, 2, 3},
                                    {140, OPEN, STEP, -1, 1, -2, 2},   {165, OPEN, STEP, -2, 0, 0, 1}};
static const pose_frame_t act7[] = {
    {120, STERN, BOLT, 0, 0, 0, 0},    {85, STERN, BOLT, 2, 0, -2, 1},
    {135, WIDE, BOLT, 2, -2, 1, 2},    {90, WIDE, BOLT, -1, -2, 2, 3},
    {140, FOCUSED, BOLT, -1, 1, 0, 2}, {165, FOCUSED, BOLT, 0, 0, -1, 1}};
static const pose_frame_t act8[] = {
    {120, HEART, BLUSH, 0, 0, -1, 0},   {85, HEART, BLUSH, -1, -1, -2, 1},
    {135, CLOSED, BLUSH, 0, -2, -1, 2}, {90, CLOSED, BLUSH, 1, -1, 1, 3},
    {140, HEART, BLUSH, 1, 0, 2, 2},    {165, HEART, BLUSH, 0, 1, 0, 1}};
static const pose_frame_t act9[] = {{120, BRIGHT, ORBIT, 2, 1, -1, 0}, {85, BRIGHT, ORBIT, 1, 0, -2, 1},
                                    {135, WIDE, ORBIT, 0, 1, -1, 2},   {90, WIDE, ORBIT, -2, 0, 0, 3},
                                    {140, OPEN, ORBIT, -1, 1, 1, 2},   {165, OPEN, ORBIT, 0, 0, 1, 1}};
static const pose_frame_t act10[] = {
    {120, TEARFUL, WEEP, -2, 0, -1, 0}, {85, TEARFUL, WEEP, -1, -2, 0, 1},
    {135, DOWNCAST, WEEP, 0, 0, 1, 2},  {90, DOWNCAST, WEEP, 2, 0, 1, 3},
    {140, CLOSED, WEEP, 1, -2, 0, 2},   {165, CLOSED, WEEP, 0, 0, -1, 1}};
static const pose_frame_t act11[] = {
    {120, HALF, FIDGET, -1, 2, -1, 0},  {85, HALF, FIDGET, -1, -1, 1, 1},
    {135, HEART, FIDGET, 0, -3, 1, 2},  {90, HEART, FIDGET, 2, -2, 2, 3},
    {140, WINKING, FIDGET, 1, 1, 0, 2}, {165, WINKING, FIDGET, 0, 1, -1, 1}};
static const pose_frame_t act12[] = {
    {120, CLOSED, SPEECH, -2, 0, 2, 0}, {85, CLOSED, SPEECH, 0, 1, -2, 1},
    {135, HEART, SPEECH, 2, 0, 1, 2},   {90, HEART, SPEECH, 1, -1, 2, 3},
    {140, SMILE, SPEECH, -1, 1, -2, 2}, {165, SMILE, SPEECH, -2, 0, 0, 1}};
static const pose_frame_t act13[] = {
    {120, SIDE_GLANCE, FLOAT_HEART, 2, 1, -1, 0}, {85, SIDE_GLANCE, FLOAT_HEART, 1, 0, -2, 1},
    {135, HEART, FLOAT_HEART, 0, 1, -1, 2},       {90, HEART, FLOAT_HEART, -2, 0, 0, 3},
    {140, DOWNCAST, FLOAT_HEART, -1, 1, 1, 2},    {165, DOWNCAST, FLOAT_HEART, 0, 0, 1, 1}};
static const pose_frame_t act14[] = {
    {120, HEART, WEEP, 0, -1, -2, 0},  {85, HEART, WEEP, 0, 2, 1, 1},
    {135, TEARFUL, WEEP, 1, 0, 2, 2},  {90, TEARFUL, WEEP, 0, -2, 1, 3},
    {140, CLOSED, WEEP, -1, 2, -1, 2}, {165, CLOSED, WEEP, 0, 0, -2, 1}};
static const pose_frame_t act15[] = {
    {120, SMILE, OPEN_ARMS, 0, 0, -1, 0},   {85, SMILE, OPEN_ARMS, -1, -1, -2, 1},
    {135, CLOSED, OPEN_ARMS, 0, -2, -1, 2}, {90, CLOSED, OPEN_ARMS, 1, -1, 1, 3},
    {140, BRIGHT, OPEN_ARMS, 1, 0, 2, 2},   {165, BRIGHT, OPEN_ARMS, 0, 1, 0, 1}};
static const pose_frame_t act16[] = {
    {120, FOCUSED, HANDS_ON_HIPS, 0, -1, -2, 0}, {85, FOCUSED, HANDS_ON_HIPS, 0, 2, 1, 1},
    {135, WINKING, HANDS_ON_HIPS, 1, 0, 2, 2},   {90, WINKING, HANDS_ON_HIPS, 0, -2, 1, 3},
    {140, STERN, HANDS_ON_HIPS, -1, 2, -1, 2},   {165, STERN, HANDS_ON_HIPS, 0, 0, -2, 1}};
static const pose_frame_t act17[] = {
    {120, STERN, CLAP, 0, 0, 0, 0}, {85, STERN, CLAP, 2, 0, -2, 1},   {135, WIDE, CLAP, 2, -2, 1, 2},
    {90, WIDE, CLAP, -1, -2, 2, 3}, {140, BRIGHT, CLAP, -1, 1, 0, 2}, {165, BRIGHT, CLAP, 0, 0, -1, 1}};
static const pose_frame_t act18[] = {
    {120, HALF, BOUNCE, 0, 1, 0, 0},       {85, HALF, BOUNCE, 0, 2, 1, 1},
    {135, FOCUSED, BOUNCE, -1, -2, 0, 2},  {90, FOCUSED, BOUNCE, 0, -3, -1, 3},
    {140, ANGRY_EYES, BOUNCE, 1, 1, 1, 2}, {165, ANGRY_EYES, BOUNCE, 0, 0, 0, 1}};
static const pose_frame_t act19[] = {
    {120, WIDE, WINK_FLASH, 0, 0, 0, 0},     {85, WIDE, WINK_FLASH, 2, 0, -2, 1},
    {135, WINKING, WINK_FLASH, 2, -2, 1, 2}, {90, WINKING, WINK_FLASH, -1, -2, 2, 3},
    {140, HALF, WINK_FLASH, -1, 1, 0, 2},    {165, HALF, WINK_FLASH, 0, 0, -1, 1}};
static const pose_frame_t act20[] = {
    {120, STERN, BRACE, 0, -1, -2, 0},       {85, STERN, BRACE, 0, 2, 1, 1},
    {135, ANGRY_EYES, BRACE, 1, 0, 2, 2},    {90, ANGRY_EYES, BRACE, 0, -2, 1, 3},
    {140, SIDE_GLANCE, BRACE, -1, 2, -1, 2}, {165, SIDE_GLANCE, BRACE, 0, 0, -2, 1}};
static const pose_frame_t act21[] = {
    {120, OPEN, SPEECH, -2, 0, -1, 0}, {85, OPEN, SPEECH, -1, -2, 0, 1},
    {135, HALF, SPEECH, 0, 0, 1, 2},   {90, HALF, SPEECH, 2, 0, 1, 3},
    {140, WIDE, SPEECH, 1, -2, 0, 2},  {165, WIDE, SPEECH, 0, 0, -1, 1}};
static const pose_frame_t act22[] = {
    {120, SMILE, OPEN_ARMS, -1, 2, -1, 0}, {85, SMILE, OPEN_ARMS, -1, -1, 1, 1},
    {135, HEART, OPEN_ARMS, 0, -3, 1, 2},  {90, HEART, OPEN_ARMS, 2, -2, 2, 3},
    {140, WIDE, OPEN_ARMS, 1, 1, 0, 2},    {165, WIDE, OPEN_ARMS, 0, 1, -1, 1}};
static const pose_frame_t act23[] = {{120, BRIGHT, CLAP, 0, 1, 0, 0},  {85, BRIGHT, CLAP, 0, 2, 1, 1},
                                     {135, HEART, CLAP, -1, -2, 0, 2}, {90, HEART, CLAP, 0, -3, -1, 3},
                                     {140, SMILE, CLAP, 1, 1, 1, 2},   {165, SMILE, CLAP, 0, 0, 0, 1}};
static const pose_frame_t act24[] = {{240, CLOSED, STEP, 2, 1, -1, 0}, {170, CLOSED, STEP, 1, 0, -2, 1},
                                     {270, HALF, STEP, 0, 1, -1, 2},   {180, HALF, STEP, -2, 0, 0, 3},
                                     {280, CLOSED, STEP, -1, 1, 1, 2}, {330, CLOSED, STEP, 0, 0, 1, 1}};
static const pose_frame_t act25[] = {
    {240, HALF, TIRE, 0, 0, -1, 0},    {170, HALF, TIRE, -1, -1, -2, 1},
    {270, CLOSED, TIRE, 0, -2, -1, 2}, {180, CLOSED, TIRE, 1, -1, 1, 3},
    {280, DOWNCAST, TIRE, 1, 0, 2, 2}, {330, DOWNCAST, TIRE, 0, 1, 0, 1}};
static const pose_frame_t act26[] = {
    {240, CLOSED, DREAM, -1, 2, -1, 0}, {170, CLOSED, DREAM, -1, -1, 1, 1},
    {270, SMILE, DREAM, 0, -3, 1, 2},   {180, SMILE, DREAM, 2, -2, 2, 3},
    {280, CLOSED, DREAM, 1, 1, 0, 2},   {330, CLOSED, DREAM, 0, 1, -1, 1}};
static const pose_frame_t act27[] = {
    {240, CLOSED, SIGH, 0, 0, -1, 0}, {170, CLOSED, SIGH, -1, -1, -2, 1},
    {270, HALF, SIGH, 0, -2, -1, 2},  {180, HALF, SIGH, 1, -1, 1, 3},
    {280, SMILE, SIGH, 1, 0, 2, 2},   {330, SMILE, SIGH, 0, 1, 0, 1}};
static const pose_frame_t act28[] = {
    {240, HEART, BREATH, -1, 2, -1, 0}, {170, HEART, BREATH, -1, -1, 1, 1},
    {270, SMILE, BREATH, 0, -3, 1, 2},  {180, SMILE, BREATH, 2, -2, 2, 3},
    {280, CLOSED, BREATH, 1, 1, 0, 2},  {330, CLOSED, BREATH, 0, 1, -1, 1}};
static const pose_frame_t act29[] = {
    {240, HALF, OPEN_ARMS, 0, -1, -2, 0},  {170, HALF, OPEN_ARMS, 0, 2, 1, 1},
    {270, WIDE, OPEN_ARMS, 1, 0, 2, 2},    {180, WIDE, OPEN_ARMS, 0, -2, 1, 3},
    {280, SMILE, OPEN_ARMS, -1, 2, -1, 2}, {330, SMILE, OPEN_ARMS, 0, 0, -2, 1}};
static const pose_frame_t act30[] = {
    {240, TEARFUL, THOUGHT, 0, 0, -1, 0}, {170, TEARFUL, THOUGHT, -1, -1, -2, 1},
    {270, CLOSED, THOUGHT, 0, -2, -1, 2}, {180, CLOSED, THOUGHT, 1, -1, 1, 3},
    {280, HALF, THOUGHT, 1, 0, 2, 2},     {330, HALF, THOUGHT, 0, 1, 0, 1}};
static const pose_frame_t act31[] = {
    {240, SIDE_GLANCE, PEEK, -2, 0, 2, 0}, {170, SIDE_GLANCE, PEEK, 0, 1, -2, 1},
    {270, CLOSED, PEEK, 2, 0, 1, 2},       {180, CLOSED, PEEK, 1, -1, 2, 3},
    {280, WINKING, PEEK, -1, 1, -2, 2},    {330, WINKING, PEEK, -2, 0, 0, 1}};
static const pose_frame_t act32[] = {
    {120, SIDE_GLANCE, PEEK, 2, 1, -1, 0}, {85, SIDE_GLANCE, PEEK, 1, 0, -2, 1},
    {135, WIDE, PEEK, 0, 1, -1, 2},        {90, WIDE, PEEK, -2, 0, 0, 3},
    {140, SIDE_GLANCE, PEEK, -1, 1, 1, 2}, {165, SIDE_GLANCE, PEEK, 0, 0, 1, 1}};
static const pose_frame_t act33[] = {
    {120, SIDE_GLANCE, GASP, 0, 0, 0, 0}, {85, SIDE_GLANCE, GASP, 2, 0, -2, 1},
    {135, WIDE, GASP, 2, -2, 1, 2},       {90, WIDE, GASP, -1, -2, 2, 3},
    {140, DOWNCAST, GASP, -1, 1, 0, 2},   {165, DOWNCAST, GASP, 0, 0, -1, 1}};
static const pose_frame_t act34[] = {
    {120, WIDE, PALM, 0, 1, 0, 0},      {85, WIDE, PALM, 0, 2, 1, 1},
    {135, TEARFUL, PALM, -1, -2, 0, 2}, {90, TEARFUL, PALM, 0, -3, -1, 3},
    {140, HALF, PALM, 1, 1, 1, 2},      {165, HALF, PALM, 0, 0, 0, 1}};
static const pose_frame_t act35[] = {
    {120, WINKING, EYEBROW, -2, 0, 2, 0},    {85, WINKING, EYEBROW, 0, 1, -2, 1},
    {135, SIDE_GLANCE, EYEBROW, 2, 0, 1, 2}, {90, SIDE_GLANCE, EYEBROW, 1, -1, 2, 3},
    {140, STERN, EYEBROW, -1, 1, -2, 2},     {165, STERN, EYEBROW, -2, 0, 0, 1}};
static const pose_frame_t act36[] = {
    {120, SPIRAL, TONGUE, -2, 0, -1, 0}, {85, SPIRAL, TONGUE, -1, -2, 0, 1},
    {135, SMILE, TONGUE, 0, 0, 1, 2},    {90, SMILE, TONGUE, 2, 0, 1, 3},
    {140, WIDE, TONGUE, 1, -2, 0, 2},    {165, WIDE, TONGUE, 0, 0, -1, 1}};
static const pose_frame_t act37[] = {
    {120, WIDE, QUESTION, 0, 0, 0, 0},    {85, WIDE, QUESTION, 2, 0, -2, 1},
    {135, SPIRAL, QUESTION, 2, -2, 1, 2}, {90, SPIRAL, QUESTION, -1, -2, 2, 3},
    {140, CLOSED, QUESTION, -1, 1, 0, 2}, {165, CLOSED, QUESTION, 0, 0, -1, 1}};
static const pose_frame_t act38[] = {
    {120, ANGRY_EYES, WEEP, -1, 2, -1, 0}, {85, ANGRY_EYES, WEEP, -1, -1, 1, 1},
    {135, TEARFUL, WEEP, 0, -3, 1, 2},     {90, TEARFUL, WEEP, 2, -2, 2, 3},
    {140, DOWNCAST, WEEP, 1, 1, 0, 2},     {165, DOWNCAST, WEEP, 0, 1, -1, 1}};
static const pose_frame_t act39[] = {
    {120, STERN, ALERT, 0, 1, 0, 0},        {85, STERN, ALERT, 0, 2, 1, 1},
    {135, ANGRY_EYES, ALERT, -1, -2, 0, 2}, {90, ANGRY_EYES, ALERT, 0, -3, -1, 3},
    {140, STERN, ALERT, 1, 1, 1, 2},        {165, STERN, ALERT, 0, 0, 0, 1}};
static const pose_frame_t act40[] = {
    {120, WINKING, TIPTOE, -2, 0, 2, 0}, {85, WINKING, TIPTOE, 0, 1, -2, 1},
    {135, HALF, TIPTOE, 2, 0, 1, 2},     {90, HALF, TIPTOE, 1, -1, 2, 3},
    {140, SMILE, TIPTOE, -1, 1, -2, 2},  {165, SMILE, TIPTOE, -2, 0, 0, 1}};
static const pose_frame_t act41[] = {
    {120, FOCUSED, OPEN_ARMS, 0, 1, 0, 0}, {85, FOCUSED, OPEN_ARMS, 0, 2, 1, 1},
    {135, WIDE, OPEN_ARMS, -1, -2, 0, 2},  {90, WIDE, OPEN_ARMS, 0, -3, -1, 3},
    {140, SMILE, OPEN_ARMS, 1, 1, 1, 2},   {165, SMILE, OPEN_ARMS, 0, 0, 0, 1}};
static const pose_frame_t act42[] = {
    {120, HALF, BOUNCE, -1, 2, -1, 0},  {85, HALF, BOUNCE, -1, -1, 1, 1},
    {135, CLOSED, BOUNCE, 0, -3, 1, 2}, {90, CLOSED, BOUNCE, 2, -2, 2, 3},
    {140, WIDE, BOUNCE, 1, 1, 0, 2},    {165, WIDE, BOUNCE, 0, 1, -1, 1}};
static const pose_frame_t act43[] = {
    {120, BRIGHT, CONFETTI, 0, -1, -2, 0}, {85, BRIGHT, CONFETTI, 0, 2, 1, 1},
    {135, CLOSED, CONFETTI, 1, 0, 2, 2},   {90, CLOSED, CONFETTI, 0, -2, 1, 3},
    {140, SMILE, CONFETTI, -1, 2, -1, 2},  {165, SMILE, CONFETTI, 0, 0, -2, 1}};
static const pose_frame_t act44[] = {
    {120, SPIRAL, GASP, -2, 0, -1, 0}, {85, SPIRAL, GASP, -1, -2, 0, 1},
    {135, WIDE, GASP, 0, 0, 1, 2},     {90, WIDE, GASP, 2, 0, 1, 3},
    {140, SPIRAL, GASP, 1, -2, 0, 2},  {165, SPIRAL, GASP, 0, 0, -1, 1}};
static const pose_frame_t act45[] = {
    {120, SPIRAL, FIDGET, -2, 0, 2, 0},       {85, SPIRAL, FIDGET, 0, 1, -2, 1},
    {135, HALF, FIDGET, 2, 0, 1, 2},          {90, HALF, FIDGET, 1, -1, 2, 3},
    {140, SIDE_GLANCE, FIDGET, -1, 1, -2, 2}, {165, SIDE_GLANCE, FIDGET, -2, 0, 0, 1}};
static const pose_frame_t act46[] = {
    {120, WIDE, ALERT, -1, 2, -1, 0},  {85, WIDE, ALERT, -1, -1, 1, 1},
    {135, CLOSED, ALERT, 0, -3, 1, 2}, {90, CLOSED, ALERT, 2, -2, 2, 3},
    {140, TEARFUL, ALERT, 1, 1, 0, 2}, {165, TEARFUL, ALERT, 0, 1, -1, 1}};
static const pose_frame_t act47[] = {
    {120, SMILE, STEP, -2, 0, -1, 0},  {85, SMILE, STEP, -1, -2, 0, 1},
    {135, BRIGHT, STEP, 0, 0, 1, 2},   {90, BRIGHT, STEP, 2, 0, 1, 3},
    {140, WINKING, STEP, 1, -2, 0, 2}, {165, WINKING, STEP, 0, 0, -1, 1}};
static const pose_frame_t act48[] = {
    {120, HEART, CONFETTI, 0, 1, 0, 0},    {85, HEART, CONFETTI, 0, 2, 1, 1},
    {135, BRIGHT, CONFETTI, -1, -2, 0, 2}, {90, BRIGHT, CONFETTI, 0, -3, -1, 3},
    {140, HEART, CONFETTI, 1, 1, 1, 2},    {165, HEART, CONFETTI, 0, 0, 0, 1}};
static const pose_frame_t act49[] = {
    {120, SIDE_GLANCE, ORBIT, -2, 0, 2, 0}, {85, SIDE_GLANCE, ORBIT, 0, 1, -2, 1},
    {135, SPIRAL, ORBIT, 2, 0, 1, 2},       {90, SPIRAL, ORBIT, 1, -1, 2, 3},
    {140, FOCUSED, ORBIT, -1, 1, -2, 2},    {165, FOCUSED, ORBIT, -2, 0, 0, 1}};
static const pose_frame_t act50[] = {
    {120, FOCUSED, BREATH, 0, 0, -1, 0}, {85, FOCUSED, BREATH, -1, -1, -2, 1},
    {135, SPIRAL, BREATH, 0, -2, -1, 2}, {90, SPIRAL, BREATH, 1, -1, 1, 3},
    {140, CLOSED, BREATH, 1, 0, 2, 2},   {165, CLOSED, BREATH, 0, 1, 0, 1}};
static const pose_frame_t act51[] = {
    {120, HALF, QUESTION, 2, 1, -1, 0},        {85, HALF, QUESTION, 1, 0, -2, 1},
    {135, WIDE, QUESTION, 0, 1, -1, 2},        {90, WIDE, QUESTION, -2, 0, 0, 3},
    {140, SIDE_GLANCE, QUESTION, -1, 1, 1, 2}, {165, SIDE_GLANCE, QUESTION, 0, 0, 1, 1}};
static const pose_frame_t act52[] = {
    {120, WINKING, THOUGHT, 0, 0, 0, 0},      {85, WINKING, THOUGHT, 2, 0, -2, 1},
    {135, SIDE_GLANCE, THOUGHT, 2, -2, 1, 2}, {90, SIDE_GLANCE, THOUGHT, -1, -2, 2, 3},
    {140, BRIGHT, THOUGHT, -1, 1, 0, 2},      {165, BRIGHT, THOUGHT, 0, 0, -1, 1}};
static const pose_frame_t act53[] = {
    {120, FOCUSED, CONSOLE, -2, 0, -1, 0},   {85, FOCUSED, CONSOLE, -1, -2, 0, 1},
    {135, SIDE_GLANCE, CONSOLE, 0, 0, 1, 2}, {90, SIDE_GLANCE, CONSOLE, 2, 0, 1, 3},
    {140, SMILE, CONSOLE, 1, -2, 0, 2},      {165, SMILE, CONSOLE, 0, 0, -1, 1}};
static const pose_frame_t act54[] = {
    {120, HALF, LISTEN, 0, -1, -2, 0},    {85, HALF, LISTEN, 0, 2, 1, 1},
    {135, OPEN, LISTEN, 1, 0, 2, 2},      {90, OPEN, LISTEN, 0, -2, 1, 3},
    {140, FOCUSED, LISTEN, -1, 2, -1, 2}, {165, FOCUSED, LISTEN, 0, 0, -2, 1}};
static const pose_frame_t act55[] = {
    {120, ANGRY_EYES, BOLT, 0, 0, 0, 0}, {85, ANGRY_EYES, BOLT, 2, 0, -2, 1},
    {135, SPIRAL, BOLT, 2, -2, 1, 2},    {90, SPIRAL, BOLT, -1, -2, 2, 3},
    {140, BRIGHT, BOLT, -1, 1, 0, 2},    {165, BRIGHT, BOLT, 0, 0, -1, 1}};
static const pose_frame_t act56[] = {
    {120, SMILE, WEEP, 0, 1, 0, 0},     {85, SMILE, WEEP, 0, 2, 1, 1},
    {135, TEARFUL, WEEP, -1, -2, 0, 2}, {90, TEARFUL, WEEP, 0, -3, -1, 3},
    {140, SMILE, WEEP, 1, 1, 1, 2},     {165, SMILE, WEEP, 0, 0, 0, 1}};
static const pose_frame_t act57[] = {
    {120, SIDE_GLANCE, STEAM, 0, 0, -1, 0}, {85, SIDE_GLANCE, STEAM, -1, -1, -2, 1},
    {135, STERN, STEAM, 0, -2, -1, 2},      {90, STERN, STEAM, 1, -1, 1, 3},
    {140, HALF, STEAM, 1, 0, 2, 2},         {165, HALF, STEAM, 0, 1, 0, 1}};
static const pose_frame_t act58[] = {
    {120, BRIGHT, ORBIT, -1, 2, -1, 0}, {85, BRIGHT, ORBIT, -1, -1, 1, 1},
    {135, HEART, ORBIT, 0, -3, 1, 2},   {90, HEART, ORBIT, 2, -2, 2, 3},
    {140, WIDE, ORBIT, 1, 1, 0, 2},     {165, WIDE, ORBIT, 0, 1, -1, 1}};
static const pose_frame_t act59[] = {{120, HALF, GASP, 0, 0, -1, 0},    {85, HALF, GASP, -1, -1, -2, 1},
                                     {135, CLOSED, GASP, 0, -2, -1, 2}, {90, CLOSED, GASP, 1, -1, 1, 3},
                                     {140, WIDE, GASP, 1, 0, 2, 2},     {165, WIDE, GASP, 0, 1, 0, 1}};
static const pose_frame_t act60[] = {
    {120, HEART, WAVE, -2, 0, -1, 0},  {85, HEART, WAVE, -1, -2, 0, 1},
    {135, TEARFUL, WAVE, 0, 0, 1, 2},  {90, TEARFUL, WAVE, 2, 0, 1, 3},
    {140, WINKING, WAVE, 1, -2, 0, 2}, {165, WINKING, WAVE, 0, 0, -1, 1}};
static const pose_frame_t act61[] = {
    {120, WIDE, CONFETTI, -2, 0, 2, 0},   {85, WIDE, CONFETTI, 0, 1, -2, 1},
    {135, SPIRAL, CONFETTI, 2, 0, 1, 2},  {90, SPIRAL, CONFETTI, 1, -1, 2, 3},
    {140, SMILE, CONFETTI, -1, 1, -2, 2}, {165, SMILE, CONFETTI, -2, 0, 0, 1}};
static const pose_frame_t act62[] = {
    {120, SMILE, GRIN, 2, 1, -1, 0},   {85, SMILE, GRIN, 1, 0, -2, 1},
    {135, WINKING, GRIN, 0, 1, -1, 2}, {90, WINKING, GRIN, -2, 0, 0, 3},
    {140, SPIRAL, GRIN, -1, 1, 1, 2},  {165, SPIRAL, GRIN, 0, 0, 1, 1}};
static const pose_frame_t act63[] = {
    {120, BRIGHT, HANDS_ON_HIPS, 0, -1, -2, 0}, {85, BRIGHT, HANDS_ON_HIPS, 0, 2, 1, 1},
    {135, CLOSED, HANDS_ON_HIPS, 1, 0, 2, 2},   {90, CLOSED, HANDS_ON_HIPS, 0, -2, 1, 3},
    {140, SMILE, HANDS_ON_HIPS, -1, 2, -1, 2},  {165, SMILE, HANDS_ON_HIPS, 0, 0, -2, 1}};
#define CLIP(frames, still, loop, name) {frames, sizeof frames / sizeof frames[0], still, loop, name}
#include "performance_frames.inc"
static const clip_t clips[BUDDY_POSE_COUNT] = {
#include "performance_names.inc"
    [36] = CLIP(act0, 2, true, "Bass stomp"),
    [37] = CLIP(act1, 2, true, "Headbang"),
    [38] = CLIP(act2, 2, true, "Two step"),
    [39] = CLIP(act3, 2, true, "Moonwalk"),
    [40] = CLIP(act4, 2, true, "Heel kick"),
    [41] = CLIP(act5, 2, true, "Disco point"),
    [42] = CLIP(act6, 2, true, "Shuffle feet"),
    [43] = CLIP(act7, 2, true, "Robot pop"),
    [44] = CLIP(act8, 2, true, "Swoon"),
    [45] = CLIP(act9, 2, true, "Stargazer"),
    [46] = CLIP(act10, 2, true, "Homesick"),
    [47] = CLIP(act11, 2, true, "Butterflies"),
    [48] = CLIP(act12, 2, true, "Serenade"),
    [49] = CLIP(act13, 2, true, "Secret crush"),
    [50] = CLIP(act14, 2, true, "Heartbreak"),
    [51] = CLIP(act15, 2, true, "Warm hug"),
    [52] = CLIP(act16, 2, true, "Air guitar"),
    [53] = CLIP(act17, 2, true, "Drum roll"),
    [54] = CLIP(act18, 2, true, "Kick drum"),
    [55] = CLIP(act19, 2, true, "Snare snap"),
    [56] = CLIP(act20, 2, true, "Bass face"),
    [57] = CLIP(act21, 2, true, "Mic check"),
    [58] = CLIP(act22, 2, true, "Crowd surf"),
    [59] = CLIP(act23, 2, true, "Encore"),
    [60] = CLIP(act24, 2, true, "Sleepwalk"),
    [61] = CLIP(act25, 2, true, "Dozing off"),
    [62] = CLIP(act26, 2, true, "Dream flight"),
    [63] = CLIP(act27, 2, true, "Deep breath"),
    [64] = CLIP(act28, 2, true, "Cloud nine"),
    [65] = CLIP(act29, 2, true, "Dawn stretch"),
    [66] = CLIP(act30, 2, true, "Rainy day"),
    [67] = CLIP(act31, 2, true, "Hushed"),
    [68] = CLIP(act32, 2, true, "Sneak peek"),
    [69] = CLIP(act33, 2, true, "Caught!"),
    [70] = CLIP(act34, 2, true, "Oops"),
    [71] = CLIP(act35, 2, true, "Mischief"),
    [72] = CLIP(act36, 2, true, "Sugar rush"),
    [73] = CLIP(act37, 2, true, "Brain freeze"),
    [74] = CLIP(act38, 2, true, "Dramatic"),
    [75] = CLIP(act39, 2, true, "No skips"),
    [76] = CLIP(act40, 2, true, "Floor slide"),
    [77] = CLIP(act41, 2, true, "Stage dive"),
    [78] = CLIP(act42, 2, true, "Spring jump"),
    [79] = CLIP(act43, 2, true, "Beat bounce"),
    [80] = CLIP(act44, 2, true, "Spin out"),
    [81] = CLIP(act45, 2, true, "Wobble"),
    [82] = CLIP(act46, 2, true, "Free fall"),
    [83] = CLIP(act47, 2, true, "Victory lap"),
    [84] = CLIP(act48, 2, true, "Track crush"),
    [85] = CLIP(act49, 2, true, "Rewind"),
    [86] = CLIP(act50, 2, true, "Loop trance"),
    [87] = CLIP(act51, 2, true, "Lost signal"),
    [88] = CLIP(act52, 2, true, "Secret track"),
    [89] = CLIP(act53, 2, true, "Crate dig"),
    [90] = CLIP(act54, 2, true, "Soundcheck"),
    [91] = CLIP(act55, 2, true, "Overdrive"),
    [92] = CLIP(act56, 2, true, "Happy tears"),
    [93] = CLIP(act57, 2, true, "Grumpy"),
    [94] = CLIP(act58, 2, true, "Starstruck"),
    [95] = CLIP(act59, 2, true, "Big yawn"),
    [96] = CLIP(act60, 2, true, "Last dance"),
    [97] = CLIP(act61, 2, true, "Blown away"),
    [98] = CLIP(act62, 2, true, "Goofy grin"),
    [99] = CLIP(act63, 2, true, "Curtain call"),
    [BUDDY_IDLE] = CLIP(idle, 0, true, "Idle"),
    [BUDDY_BLINK] = CLIP(blink, 2, false, "Blink"),
    [BUDDY_EXCITED] = CLIP(excited, 1, true, "Excited"),
    [BUDDY_THINKING] = CLIP(thinking, 2, true, "Thoughtful"),
    [BUDDY_LISTENING] = CLIP(listening, 1, true, "Listening"),
    [BUDDY_TALKING] = CLIP(talking, 2, true, "Talking"),
    [BUDDY_WORKING] = CLIP(working, 2, true, "Working"),
    [BUDDY_WARNING] = CLIP(warning, 2, true, "Warning"),
    [BUDDY_TIRED] = CLIP(tired, 0, true, "Tired"),
    [BUDDY_SLEEPING] = CLIP(sleeping, 2, true, "Sleeping"),
    [BUDDY_SUCCESS] = CLIP(success, 3, false, "Success"),
    [BUDDY_WALKING] = CLIP(walking, 2, true, "Walking"),
    [BUDDY_GREETING] = CLIP(greeting, 1, false, "Greeting"),
    [BUDDY_CONFUSED] = CLIP(confused, 1, true, "Confused"),
    [BUDDY_LOVE] = CLIP(love, 1, true, "Love"),
    [BUDDY_DIZZY] = CLIP(dizzy, 0, true, "Dizzy"),
    [BUDDY_SHY] = CLIP(shy, 1, true, "Shy"),
    [BUDDY_CHARGING] = CLIP(charging, 2, true, "Charging"),
    [BUDDY_CURIOUS] = CLIP(curious, 1, true, "Curious"),
    [BUDDY_SNEAKY] = CLIP(sneaky, 1, true, "Sneaky"),
    [BUDDY_HAPPY] = CLIP(happy, 2, true, "Happy"),
    [BUDDY_WINK] = CLIP(wink, 2, false, "Wink"),
    [BUDDY_SURPRISED] = CLIP(surprised, 2, false, "Surprised"),
    [BUDDY_SAD] = CLIP(sad, 1, true, "Sad"),
    [BUDDY_ANGRY] = CLIP(angry, 2, true, "Angry"),
    [BUDDY_PROUD] = CLIP(proud, 2, false, "Proud"),
    [BUDDY_LAUGHING] = CLIP(laughing, 2, true, "Laughing"),
    [BUDDY_FACEPALM] = CLIP(facepalm, 2, false, "Facepalm"),
    [BUDDY_RELIEVED] = CLIP(relieved, 2, false, "Relieved"),
    [BUDDY_DETERMINED] = CLIP(determined, 2, false, "Determined"),
    [BUDDY_NERVOUS] = CLIP(nervous, 2, true, "Nervous"),
    [BUDDY_COMFORTING] = CLIP(comforting, 2, true, "Comforting"),
    [BUDDY_MEDITATING] = CLIP(meditating, 2, true, "Meditating"),
    [BUDDY_APPLAUDING] = CLIP(applauding, 2, true, "Applauding"),
    [BUDDY_SILLY] = CLIP(silly, 2, true, "Silly"),
    [BUDDY_SIDE_EYE] = CLIP(side_eye, 2, false, "Side-eye"),
};

static const clip_t *clip_for(buddy_pose_t pose) {
    return &clips[(unsigned)pose < BUDDY_POSE_COUNT ? pose : BUDDY_IDLE];
}

const char *buddy_pose_name(buddy_pose_t pose) {
    const char *external = buddy_pack_external_name((unsigned)pose);
    if (external)
        return external;
    return clip_for(pose)->name;
}

unsigned buddy_pose_count(void) {
    return BUDDY_POSE_COUNT + buddy_pack_external_count();
}

static unsigned pack_frame(const buddy_pack_pose_t *pack, uint32_t elapsed_ms, bool reduced_motion) {
    if (reduced_motion)
        return pack->still;
    uint32_t duration = 0;
    for (unsigned i = 0; i < pack->count; ++i)
        duration += pack->dwell[i];
    if (pack->loop)
        elapsed_ms %= duration;
    else if (elapsed_ms >= duration)
        return pack->count - 1;
    for (unsigned i = 0; i < pack->count; ++i) {
        if (elapsed_ms < pack->dwell[i])
            return i;
        elapsed_ms -= pack->dwell[i];
    }
    return pack->count - 1;
}

unsigned buddy_motion_frame(buddy_pose_t pose, uint32_t elapsed_ms, bool reduced_motion) {
    const buddy_pack_pose_t *external = buddy_pack_active_pose((unsigned)pose);
    if (external)
        return pack_frame(external, elapsed_ms, reduced_motion);
    const clip_t *clip = clip_for(pose);
    if (reduced_motion)
        return clip->still;
    uint32_t duration = 0;
    for (unsigned i = 0; i < clip->count; ++i)
        duration += clip->frames[i].dwell;
    if (clip->loop)
        elapsed_ms %= duration;
    else if (elapsed_ms >= duration)
        return clip->count - 1;
    for (unsigned i = 0; i < clip->count; ++i) {
        if (elapsed_ms < clip->frames[i].dwell)
            return i;
        elapsed_ms -= clip->frames[i].dwell;
    }
    return clip->count - 1;
}

typedef char artwork_t[GRID][GRID];

static void fill(artwork_t art, int x, int y, int width, int height, char color) {
    for (int row = y; row < y + height; ++row) {
        if (row < 0 || row >= GRID)
            continue;
        for (int col = x; col < x + width; ++col)
            if (col >= 0 && col < GRID)
                art[row][col] = color;
    }
}

static void eye(artwork_t art, int x, int y, eyes_t style, bool right) {
    switch (style) {
    case OPEN:
    case BRIGHT:
        fill(art, x, y, style == BRIGHT ? 3 : 2, 3, 'e');
        fill(art, x + 1, y, 1, style == BRIGHT ? 2 : 1, 'E');
        break;
    case HALF:
        fill(art, x, y + 1, 3, 2, 'G');
        fill(art, x + 1, y + 1, 1, 1, 'e');
        break;
    case CLOSED:
        fill(art, x, y + 1, 3, 1, 'G');
        break;
    case SMILE:
        fill(art, x + 1, y, 2, 1, 'e');
        fill(art, x, y + 1, 1, 2, 'e');
        fill(art, x + 3, y + 1, 1, 2, 'e');
        break;
    case STERN:
        fill(art, x, y + 1, 3, 2, 'g');
        fill(art, x + (right ? 2 : 0), y, 1, 1, 'A');
        fill(art, x + 1, y + 2, 1, 1, 'e');
        break;
    case DOWNCAST:
        fill(art, x, y + 2, 3, 1, 'g');
        fill(art, x + 1, y + 1, 1, 2, 'G');
        break;
    case HEART:
        fill(art, x, y, 1, 1, 'P');
        fill(art, x + 2, y, 1, 1, 'P');
        fill(art, x, y + 1, 3, 1, 'P');
        fill(art, x + 1, y + 2, 1, 1, 'p');
        break;
    case SPIRAL:
        fill(art, x, y, 3, 3, 'g');
        fill(art, x, y, 2, 1, 'e');
        fill(art, x + 2, y + 1, 1, 1, 'e');
        fill(art, x + 1, y + 2, 2, 1, 'e');
        break;
    case WINKING:
        if (right) {
            fill(art, x + 1, y + 1, 2, 1, 'e');
            fill(art, x, y + 2, 1, 1, 'G');
            fill(art, x + 3, y + 2, 1, 1, 'G');
        } else {
            fill(art, x, y, 3, 3, 'e');
            fill(art, x + 1, y, 1, 2, 'E');
        }
        break;
    case WIDE:
        fill(art, x, y - 1, 3, 5, 'e');
        fill(art, x - 1, y, 5, 3, 'e');
        fill(art, x + 1, y, 2, 2, 'E');
        fill(art, x + 1, y + 2, 1, 1, 'g');
        break;
    case TEARFUL:
        fill(art, x, y + 2, 3, 1, 'b');
        fill(art, x + (right ? 0 : 2), y + 1, 1, 2, 'e');
        fill(art, x + 1, y - 1, 2, 1, 'g');
        break;
    case ANGRY_EYES:
        fill(art, x, y + 1, 4, 2, 'P');
        fill(art, x + (right ? 0 : 2), y + 1, 2, 1, 'f');
        fill(art, x + (right ? 3 : 0), y, 1, 1, 'P');
        break;
    case FOCUSED:
        fill(art, x, y + 1, 4, 2, 'g');
        fill(art, x + 2, y + 1, 2, 1, 'e');
        fill(art, x + (right ? 2 : 0), y - 1, 2, 1, 'G');
        break;
    case STARBURST:
    case SHINE:
    case VOLT_EYE:
    case CRESCENT:
    case CROSS_EYE:
    case RING_EYE:
    case VISOR: {
        static const uint8_t shapes[][5] = {
            {4, 14, 31, 14, 4},  {4, 22, 15, 6, 4},    {6, 12, 31, 6, 12}, {0, 17, 17, 14, 0},
            {17, 10, 4, 10, 17}, {14, 17, 17, 17, 14}, {0, 31, 31, 12, 0}};
        const char ink[] = "AEPbPVE";
        for (int j = 0; j < 5; j++)
            for (int i = 0; i < 5; i++)
                if (shapes[style - STARBURST][j] & (1 << i))
                    fill(art, x - 1 + (right ? 4 - i : i), y - 1 + j, 1, 1, ink[style - STARBURST]);
        break;
    }
    case SIDE_GLANCE:
        fill(art, x - 1, y + 1, 4, 2, 'g');
        fill(art, x - 1, y + 1, 2, 2, 'e');
        break;
    }
}

static void star(artwork_t art, int x, int y, char color) {
    fill(art, x - 1, y, 3, 1, color);
    fill(art, x, y - 1, 1, 3, color);
    fill(art, x, y, 1, 1, 'E');
}

static void hand(artwork_t art, int x, int y) {
    fill(art, x - 1, y, 4, 3, 'x');
    fill(art, x, y - 1, 2, 5, 'x');
    fill(art, x, y, 2, 3, 'G');
    fill(art, x, y, 2, 1, 'l');
}

static void prop(artwork_t art, const pose_frame_t *frame, int x, int y) {
    int cue = frame->accent;
    switch (frame->action) {
    case NONE:
        break;
    case BOUNCE:
        fill(art, x + 1, y + 18 - cue, 3, 3, 'G');
        fill(art, x + 21, y + 18 - cue, 3, 3, 'G');
        fill(art, 2 + cue, 6 - cue, 2, 2, 'E');
        fill(art, 26 - cue, 8 - cue, 2, 2, 'l');
        break;
    case THOUGHT:
        fill(art, 8, 24, 4, 3, 'c');
        for (int i = 0; i < cue; ++i)
            fill(art, 23 + i * 2, 7 - i * 2, 2, 2, 'e');
        break;
    case LISTEN:
        for (int i = 0; i <= cue; ++i)
            fill(art, 25 + i * 2, 15 - i * 2, 1, 3 + i * 4, 'g');
        break;
    case SPEECH:
        fill(art, x + 11, y + 16, 2 + (cue == 2), 1 + (cue != 0), cue ? 'l' : 'g');
        fill(art, 26, 16 - cue, 2, 1 + cue, 'e');
        break;
    case CONSOLE:
        fill(art, 6, 22, 17, 6, 'c');
        fill(art, 8, 23, 13, 4, 'f');
        fill(art, 4, 27, 21, 1, 'G');
        fill(art, 10, 24, 4 + cue, 1, 'e');
        fill(art, 10, 26, 2 + cue, 1, 'g');
        break;
    case ALERT:
        fill(art, 26, 7 - cue, 2, 5, 'A');
        fill(art, 26, 14 - cue, 2, 2, 'A');
        if (cue == 2)
            fill(art, 3, 13, 2, 2, 'A');
        break;
    case TIRE:
        fill(art, 24 + cue, 21 + cue, 2, 2, 'b');
        fill(art, x + 10, y + 17, 4, 1, 'c');
        break;
    case DREAM: {
        int a = 25 - cue, b = 11 - cue * 2;
        fill(art, a, b, 4, 1, 'b');
        fill(art, a + 1, b + 1, 2, 1, 'b');
        fill(art, a, b + 2, 4, 1, 'b');
        break;
    }
    case CONFETTI:
        fill(art, 2 + cue, 8 - cue, 2, 2, 'A');
        fill(art, 25, 4 + cue * 2, 2, 2, 'E');
        fill(art, 19 + cue, 4 - cue, 2, 2, 'b');
        fill(art, 4, 23 + cue, 1, 2, 'l');
        break;
    case STEP:
        fill(art, x + 6 - cue % 2, y + 23, 4, 2, 'g');
        fill(art, x + 15 + cue % 2, y + 23 - cue % 2, 4, 2, 'G');
        fill(art, 2 + cue, 26, 2, 1, 'c');
        break;
    case WAVE:
        fill(art, 23 + cue, 17 - cue * 3, 3, 5, 'g');
        fill(art, 24 + cue, 16 - cue * 3, 2, 3, 'e');
        if (cue)
            fill(art, 28, 12 - cue, 1, 3, 'E');
        break;
    case QUESTION:
        fill(art, 24, 5 - cue, 4, 1, 'A');
        fill(art, 27, 6 - cue, 1, 2, 'A');
        fill(art, 25, 8 - cue, 3, 1, 'A');
        fill(art, 25, 10 - cue, 1, 1, 'A');
        break;
    case FLOAT_HEART: {
        int y0 = 8 - cue * 2;
        fill(art, 25, y0, 1, 1, 'P');
        fill(art, 28, y0, 1, 1, 'P');
        fill(art, 25, y0 + 1, 4, 2, 'P');
        fill(art, 26, y0 + 3, 2, 1, 'p');
        break;
    }
    case ORBIT:
        fill(art, 3 + cue * 5, 3, 2, 2, 'b');
        fill(art, 26 - cue * 5, 6, 2, 2, 'A');
        fill(art, 25, 8 + cue * 3, 2, 1, 'b');
        break;
    case BLUSH:
        fill(art, x + 5, y + 16, 3, 1 + cue % 2, 'p');
        fill(art, x + 17, y + 16, 3, 1 + cue % 2, 'p');
        break;
    case BOLT:
        fill(art, 26, 7 - cue, 2, 3, 'l');
        fill(art, 24, 10 - cue, 5, 2, 'e');
        fill(art, 25, 12 - cue, 2, 3, 'E');
        break;
    case PEEK:
        fill(art, cue < 0 ? 3 : 23, 18, 4, 1, 'g');
        fill(art, cue < 0 ? 2 : 27, 18, 1, 3, 'l');
        break;
    case TIPTOE:
        fill(art, x + 5 + cue % 2, y + 22, 4, 2, 'c');
        fill(art, x + 14 - cue % 2, y + 22, 3, 1 + cue % 2, 'g');
        fill(art, 3 + cue, 27, 2, 1, 'g');
        break;
    case GRIN:
        fill(art, x + 10, y + 17, 5, 1, 'G');
        fill(art, x + 11, y + 18, 3, 1, 'e');
        if (cue)
            star(art, 26, 10 - cue * 2, 'E');
        if (cue == 2)
            star(art, 2, 11, 'l');
        break;
    case WINK_FLASH:
        fill(art, x + 11, y + 17, 3, 1, 'g');
        if (cue == 1 || cue == 2) {
            star(art, 26, 13 - cue * 2, 'A');
            if (cue == 2)
                fill(art, 28, 8, 1, 1, 'E');
        }
        break;
    case GASP:
        if (!cue)
            break;
        fill(art, x + 11, y + 17, 3, 4, 'c');
        fill(art, x + 12, y + 18, 1, 2, 'x');
        fill(art, x + 12, y + 17, 1, 1, 'e');
        if (cue < 3) {
            fill(art, 5 - cue, 6 - cue, 2, 2, 'A');
            fill(art, 23 + cue, 5 - cue, 2, 3, 'A');
        }
        break;
    case WEEP:
        fill(art, x + 11, y + 17, 3, 1, 'g');
        fill(art, x + 10, y + 18, 1, 1, 'g');
        fill(art, x + 14, y + 18, 1, 1, 'g');
        fill(art, x + 18, y + 16 + cue * 2, 1, 2, 'b');
        fill(art, x + 17, y + 17 + cue * 2, 1, 1, 'b');
        break;
    case STEAM:
        fill(art, x + 11, y + 17, 3, 2, 'p');
        fill(art, x + 11, y + 17, 3, 1, 'P');
        fill(art, 1 + cue % 2, 10 - cue * 2, 2, 2, 'P');
        fill(art, 26 + cue % 2, 11 - cue * 2, 2, 2, 'A');
        fill(art, 25 + cue % 2, 12 - cue * 2, 2, 1, 'p');
        break;
    case HANDS_ON_HIPS: {
        int palm_y = y + 22 - (cue == 2);
        fill(art, x + 1, y + 20, 4, 3, 'c');
        fill(art, x + 19, y + 20, 4, 3, 'c');
        hand(art, x + 4, palm_y);
        hand(art, x + 18, palm_y);
        if (cue >= 2)
            star(art, x + 12, y + 21, 'A');
        break;
    }
    case CHUCKLE:
        fill(art, x + 10, y + 16, 5, 2 + cue % 2, 'g');
        fill(art, x + 11, y + 17, 3, 1 + cue % 2, 'p');
        fill(art, 25, 15 - cue * 2, 2, 2, 'b');
        fill(art, 27, 14 - cue * 2, 1, 2, 'E');
        if (cue >= 2)
            fill(art, 2, 14 - cue, 2, 1, 'b');
        break;
    case PALM:
        fill(art, x + 10, y + 17, 4, 1, 'g');
        if (cue) {
            int palm_y = y + (cue == 1 ? 17 : 12);
            fill(art, x + 6, palm_y + 2, 4, y + 23 - palm_y - 2, 'c');
            hand(art, x + 7, palm_y);
            if (cue >= 2)
                fill(art, x + 9, palm_y, 2, 2, 'G');
        }
        break;
    case SIGH:
        fill(art, x + 12, y + 17, 2 + (cue == 3), 1 + (cue == 1), 'g');
        if (cue) {
            fill(art, 19 + cue, 17 - cue * 2, 4, 1, 'b');
            fill(art, 21 + cue, 18 - cue * 2, 3, 1, 'b');
            if (cue >= 2)
                fill(art, 26, 13 - cue, 3, 1, 'b');
        }
        break;
    case BRACE:
        fill(art, x + 10, y + 17, 4, 1, 'G');
        hand(art, x + 6, y + 21);
        hand(art, x + 18, y + 21 - (cue >= 2));
        if (cue) {
            fill(art, 24, 19 - cue, 5, 1, 'l');
            fill(art, 26, 17 - cue, 3, 1, 'G');
        }
        break;
    case FIDGET:
        fill(art, x + 11, y + 17, 2, 1, 'g');
        fill(art, x + 13, y + 18, 2, 1, 'g');
        fill(art, 24 + cue % 2, 9 + cue * 3, 1, 3, 'b');
        fill(art, 23 + cue % 2, 10 + cue * 3, 1, 2, 'b');
        hand(art, x + 9 + cue % 2, y + 22);
        break;
    case OPEN_ARMS: {
        int spread = cue == 2 ? 3 : cue ? 2 : 0;
        int palm_y = y + 21 - spread;
        fill(art, x + 3 - spread, palm_y + 1, 6 + spread, 2, 'c');
        fill(art, x + 15, palm_y + 1, 5 + spread, 2, 'c');
        hand(art, x + 3 - spread, palm_y);
        hand(art, x + 20 + spread, palm_y);
        if (cue >= 2) {
            fill(art, x + 10, y + 20, 1, 1, 'P');
            fill(art, x + 13, y + 20, 1, 1, 'P');
            fill(art, x + 10, y + 21, 4, 1, 'P');
            fill(art, x + 11, y + 22, 2, 1, 'P');
        }
        break;
    }
    case BREATH:
        fill(art, 10 - cue, 28, 10 + cue * 2, 1, 'b');
        fill(art, 12 - cue, 29, 6 + cue * 2, 1, 'g');
        for (int i = 0; i <= cue; ++i) {
            fill(art, 2, 15 - i * 3, 2, 1, 'b');
            fill(art, 26, 15 - i * 3, 2, 1, 'b');
        }
        break;
    case CLAP: {
        int distance = cue % 2 ? 1 : (cue ? 0 : 5);
        fill(art, x + 4, y + 21, 7, 2, 'c');
        fill(art, x + 14, y + 21, 6, 2, 'c');
        hand(art, x + 10 - distance, y + 20 - cue % 2);
        hand(art, x + 12 + distance, y + 20 - cue % 2);
        if (cue >= 2)
            star(art, x + 12, y + 16, 'A');
        if (cue == 3)
            star(art, x + 19, y + 18, 'E');
        break;
    }
    case TONGUE:
        fill(art, x + 10, y + 17, 5, 2, 'g');
        if (cue) {
            fill(art, x + 11 + cue % 2, y + 18, 3, 2 + cue % 2, 'P');
            fill(art, x + 12 + cue % 2, y + 19, 1, 1, 'p');
        }
        break;
    case EYEBROW:
        fill(art, x + 10, y + 17, 4, 1, 'c');
        fill(art, x + 16, y + 11 - (cue == 2), 3, 1, 'e');
        break;
    }
}

static int drop;
static uint16_t pad_color = 0xcfe5;
void headset(int lift, int tint) {
    drop = lift;
    pad_color = (uint16_t)tint;
}
static void compose(artwork_t art, const pose_frame_t *frame) {
    static const char sprite[ART][ART + 1] = {
#include "nullspinach.inc"
    };
    memset(art, '.', GRID * GRID);
    int x = 3 + frame->x, y = 3 + frame->y;
    for (int row = 0; row < ART; ++row) {
        int tilt = row < 10 ? frame->lean : 0;
        for (int col = 0; col < ART; ++col) {
            char ink = sprite[row][col];
            if (ink == '.')
                continue;
            if (ink == 'e' || ink == 'E')
                ink = 'f';
            fill(art, x + col + tilt, y + row, 1, 1, ink);
        }
    }
    int look = (frame->action == PEEK)
                   ? frame->accent
                   : (frame->action == THOUGHT
                          ? 1
                          : (frame->action == BLUSH || frame->action == EYEBROW ? -1 : 0));
    eye(art, x + 7 + look, y + 13, frame->eyes, false);
    eye(art, x + 16 + look, y + 13, frame->eyes, true);
    prop(art, frame, x, y);
    for (int side = 0; side < 2; side++) {
        int u = x + (side ? 20 : -1), v = y + 12 - drop;
        fill(art, u, v, 5, 7, 'x');
        fill(art, u + 1, v - 1, 3, 9, 'x');
        fill(art, u + 1, v, 3, 7, 'Z');
        fill(art, u + (side ? 3 : 1), v + 1, 1, 4, 'W');
        fill(art, u + (side ? 1 : 3), v + 1, 1, 5, 'c');
        int t = u + (side ? 1 : 2);
        fill(art, t, v - 4, 2, 4, 'c');
        fill(art, t, v - 4, 1, 4, 'W');
        fill(art, t + (side ? -2 : 1), v - 6, 2, 2, 'W');
        fill(art, t + (side ? -5 : 3), v - 7, 3, 1, 'W');
    }
    if (drop > 0)
        fill(art, x + 6, y + 5 - drop, 11, 1, 'W');
}

void buddy_render(buddy_pose_t pose, uint32_t elapsed_ms, bool reduced_motion, int x, int y, int size,
                  int stripe_y, uint16_t pixels[SCREEN_W * STRIPE_H]) {
    if (size <= 0 || size > SCREEN_W || stripe_y <= -STRIPE_H || stripe_y >= SCREEN_H || x <= -size ||
        x >= SCREEN_W || y >= SCREEN_H || y + size <= stripe_y || y >= stripe_y + STRIPE_H)
        return;
    static const uint16_t palette[128] = {
        ['x'] = RGB(3, 8, 6),       ['d'] = RGB(21, 32, 31),    ['c'] = RGB(43, 61, 57),
        ['f'] = RGB(10, 20, 16),    ['g'] = RGB(46, 123, 62),   ['G'] = RGB(88, 185, 64),
        ['l'] = RGB(159, 230, 71),  ['e'] = RGB(135, 252, 84),  ['E'] = RGB(220, 255, 182),
        ['A'] = RGB(255, 195, 80),  ['P'] = RGB(255, 114, 148), ['p'] = RGB(180, 64, 112),
        ['b'] = RGB(75, 238, 246),  ['V'] = RGB(205, 253, 45),  ['W'] = RGB(252, 250, 230),
        ['Q'] = RGB(198, 135, 255),
    };
    int top = y < stripe_y ? stripe_y : y;
    if (top < 0)
        top = 0;
    int bottom = y + size < stripe_y + STRIPE_H ? y + size : stripe_y + STRIPE_H;
    if (bottom > SCREEN_H)
        bottom = SCREEN_H;
    int left = x < 0 ? 0 : x;
    int right = x + size < SCREEN_W ? x + size : SCREEN_W;
    const buddy_pack_pose_t *external = buddy_pack_active_pose((unsigned)pose);
    if (external) {
        const uint8_t *packed = external->pixels[pack_frame(external, elapsed_ms, reduced_motion)];
        for (int row = top; row < bottom; ++row) {
            const uint8_t *line = packed + ((row - y) * BUDDY_PACK_GRID / size) * (BUDDY_PACK_GRID / 2);
            for (int col = left; col < right; ++col) {
                unsigned point = (col - x) * BUDDY_PACK_GRID / size;
                uint8_t ink = line[point / 2];
                ink = point % 2 == 0 ? ink >> 4 : ink & 15;
                if (ink)
                    pixels[(row - stripe_y) * SCREEN_W + col] = external->palette[ink];
            }
        }
        return;
    }
    artwork_t art;
    const clip_t *clip = clip_for(pose);
    compose(art, &clip->frames[buddy_motion_frame(pose, elapsed_ms, reduced_motion)]);
    for (int row = top; row < bottom; ++row) {
        const char *line = art[(row - y) * GRID / size];
        for (int col = left; col < right; ++col) {
            unsigned char ink = line[(col - x) * GRID / size];
            if (ink != '.')
                pixels[(row - stripe_y) * SCREEN_W + col] = ink == 'Z' ? pad_color : palette[ink];
        }
    }
}

void sprite30(int pose, int ms, uint16_t *out) {
    static const uint16_t palette[128] = {
        ['x'] = RGB(3, 8, 6),       ['d'] = RGB(21, 32, 31),    ['c'] = RGB(43, 61, 57),
        ['f'] = RGB(10, 20, 16),    ['g'] = RGB(46, 123, 62),   ['G'] = RGB(88, 185, 64),
        ['l'] = RGB(159, 230, 71),  ['e'] = RGB(135, 252, 84),  ['E'] = RGB(220, 255, 182),
        ['A'] = RGB(255, 195, 80),  ['P'] = RGB(255, 114, 148), ['p'] = RGB(180, 64, 112),
        ['b'] = RGB(75, 238, 246),  ['V'] = RGB(205, 253, 45),  ['W'] = RGB(252, 250, 230),
        ['Q'] = RGB(198, 135, 255),
    };
    artwork_t art;
    const clip_t *clip = clip_for(pose);
    compose(art, &clip->frames[buddy_motion_frame(pose, ms, false)]);
    for (int j = 0; j < 30; j++)
        for (int i = 0; i < 30; i++)
            out[j * 30 + i] = art[j][i] == 'Z' ? pad_color : palette[(unsigned char)art[j][i]];
}
