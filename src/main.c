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
#include <sifrpc.h>

#include "app/app.h"

int main(int argc, char *argv[])
{
    PS2TestAppState state;
    int sio2man_loaded;
    int padman_loaded;

    (void)argc;
    (void)argv;

    SifInitRpc(0);

    sio2man_loaded = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    padman_loaded = SifLoadModule("rom0:PADMAN", 0, NULL);

    app_init(&state);
    if ((sio2man_loaded < 0) || (padman_loaded < 0)) {
        app_set_pad_status(&state, 0u);
    }

    app_run(&state);
    app_shutdown(&state);

    return 0;
}
