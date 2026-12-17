/* PS2 EE entry point.
 *
 * Boots straight into the live dual-analog-stick diagnostic screen: no splash
 * and no menu. Pad subsystem initialization happens here; diagnostics and
 * rendering are owned by their respective modules and reached through the
 * weak hooks declared in app/app.h.
 */

#include <stddef.h>
#include <stdint.h>

#include <loadfile.h>
#include <pad.h>
#include <sifrpc.h>

#include "app/app.h"

/* Pad transfer areas must be aligned and stable for the lifetime of PADMAN. */
static uint8_t pad_area[2][256] __attribute__((aligned(64)));

int main(int argc, char *argv[])
{
    PS2TestAppState state;
    int sio2man_loaded;
    int padman_loaded;
    int pad_ready = 0;

    (void)argc;
    (void)argv;

    SifInitRpc(0);

    sio2man_loaded = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    padman_loaded = SifLoadModule("rom0:PADMAN", 0, NULL);

    if ((sio2man_loaded >= 0) && (padman_loaded >= 0)) {
        if (padInit(0) > 0) {
            pad_ready = 1;
            (void)padPortOpen(0, 0, pad_area[0]);
            (void)padPortOpen(1, 0, pad_area[1]);
        }
    }

    app_init(&state);
    app_set_pad_status(&state, (uint8_t)(pad_ready ? 1u : 0u));

    app_run(&state);
    app_shutdown(&state);

    return 0;
}
