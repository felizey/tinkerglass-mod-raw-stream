/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef RAW_AUTOSTART_H
#define RAW_AUTOSTART_H
#include <stdbool.h>
#include <time.h>
#include "tg_status.h"
#include <stdbool.h>
#include <time.h>

/* Session belongs to Tinkerglass, which also starts the UI on updates.
 * Only the boot path is eligible, only before its initial health check. */
static inline bool raw_boot_ui(const char *text, int ui) {
    int tgd = 0, child = 0, healthy = -1;
    long long started;
    int pos = 0;
    return ui > 1 && sscanf(text, "mode=boot tgd=%d ui=%d started=%lld healthy=%d dir=%n",
                            &tgd, &child, &started, &healthy, &pos) == 4 &&
           pos > 0 && text[pos] && tgd > 1 && child == ui && healthy == 0;
}
static inline bool raw_early_boot(void) {
    struct timespec now;
#ifdef __APPLE__
    const clockid_t clk = CLOCK_MONOTONIC;
#else
    const clockid_t clk = CLOCK_BOOTTIME;
#endif
    return !clock_gettime(clk, &now) && now.tv_sec >= 0 && now.tv_sec < 40;
}
static inline bool raw_session(int ui) {
    char text[320];
    return raw_early_boot() &&
        !tg_status_read(TG_PATH_RUN "/" TG_FILE_SESSION, text, sizeof text) &&
        raw_boot_ui(text, ui);
}

/* The UI owns the worker marker, the launcher owns the action marker
 * under launch.lock. A UI reload must not start another wait for USB.
 * A manual launch consumes the action without being blocked itself. */
static inline bool raw_claim_boot(const char *run, const char *name, const char *id) {
    char path[PATH_MAX], old[64];
    if (strlen(id) != 36 || strspn(id, "0123456789abcdefABCDEF-") != 36 ||
        snprintf(path, sizeof path, "%s/%s", run, name) >= (int)sizeof path)
        return false;
    if (tg_status_read(path, old, sizeof old) == 0) {
        if (!strcmp(old, id)) return false;
    } else if (errno != ENOENT) return false;
    return tg_status_store(path, id) == 0;
}
static inline bool raw_first_action(const char *run, const char *name) {
    char id[64];
    if (tg_status_read("/proc/sys/kernel/random/boot_id", id, sizeof id)) return false;
    id[strcspn(id, "\r\n")] = 0;
    return raw_claim_boot(run, name, id);
}
#endif
