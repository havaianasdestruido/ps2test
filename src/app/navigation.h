#ifndef PS2TEST_NAVIGATION_H
#define PS2TEST_NAVIGATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* PS2 pad button bits. These mirror the PAD_* values in PS2SDK's pad.h so a
 * raw pad button word can be passed straight to navigation_update(). */
#define PS2TEST_BTN_SELECT    0x0001u
#define PS2TEST_BTN_L3        0x0002u
#define PS2TEST_BTN_R3        0x0004u
#define PS2TEST_BTN_START     0x0008u
#define PS2TEST_BTN_UP        0x0010u
#define PS2TEST_BTN_DOWN      0x0020u
#define PS2TEST_BTN_RIGHT     0x0040u
#define PS2TEST_BTN_LEFT      0x0080u
#define PS2TEST_BTN_L2        0x0100u
#define PS2TEST_BTN_R2        0x0200u
#define PS2TEST_BTN_L1        0x0400u
#define PS2TEST_BTN_R1        0x0800u
#define PS2TEST_BTN_TRIANGLE  0x1000u
#define PS2TEST_BTN_CIRCLE    0x2000u
#define PS2TEST_BTN_X         0x4000u
#define PS2TEST_BTN_SQUARE    0x8000u

typedef enum {
    NAV_ACTION_NONE = 0,
    NAV_ACTION_EXIT,
    NAV_ACTION_PORT_PREV,
    NAV_ACTION_PORT_NEXT,
    NAV_ACTION_TOGGLE_RAW,
    NAV_ACTION_NEXT_LANGUAGE,
    NAV_ACTION_TOGGLE_TITLE_SAFE
} NavAction;

/* Kept deliberately small: navigation derives edge-triggered actions from a
 * button word and has no PS2SDK or hardware dependency. */
typedef struct {
    uint32_t previous_buttons;
} NavigationState;

void     navigation_init(NavigationState *nav);
NavAction navigation_update(NavigationState *nav, uint32_t buttons);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_NAVIGATION_H */
