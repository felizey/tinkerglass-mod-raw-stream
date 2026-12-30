/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "../autostart.h"
#include <assert.h>
int main(void) {
    const char *session = "mode=boot tgd=321 ui=801 started=1234 healthy=0 dir=v0.5.0 version=0.5.0\n";
    assert(raw_boot_ui(session, 801));
    assert(!raw_boot_ui(session, 802));
    assert(!raw_boot_ui("mode=start tgd=321 ui=801 started=1234 healthy=0 dir=v1",801));
    assert(!raw_boot_ui("mode=boot tgd=321 ui=801 started=1234 healthy=1 dir=v1",801));
    assert(!raw_boot_ui("mode=boot tgd=321 ui=801 started=1234 healthy=0",801));
    assert(!raw_boot_ui("",801));
    char dir[] = "boot-test-XXXXXX";
    assert(mkdtemp(dir));
    const char *first = "11111111-aaaa-4444-bbbb-222222222222";
    const char *next = "22222222-aaaa-4444-bbbb-222222222222";
    assert(!raw_claim_boot(dir, "broadcast.boot", ""));
    assert(raw_claim_boot(dir, "broadcast.boot", first));
    assert(!raw_claim_boot(dir, "broadcast.boot", first));
    assert(raw_claim_boot(dir, "broadcast.boot", next));
    assert(!raw_claim_boot(dir, "broadcast.boot", next));
    char path[256];
    snprintf(path,sizeof path,"%s/broadcast.boot",dir);
    assert(!unlink(path) && !rmdir(dir));
    puts("boot/session + one-shot tests passed");
}
