/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef RAW_CAPTURE_H
#define RAW_CAPTURE_H

#include <stdatomic.h>
#include <stdint.h>
#include <time.h>

#define RAW_FRAMES 8u
#define RAW_MAX_AU (8u << 20)
#define RAW_FD_ENV "TG_RAW_STREAM_FD"
#define RAW_RING_MAGIC 0x31574152u

struct raw_frame {
    uint64_t time_us;
    uintptr_t decoder;
    unsigned len;
    uint8_t data[RAW_MAX_AU];
};

struct raw_ring {
    uint32_t magic;
    _Atomic unsigned read_at, write_at, dropped;
    struct raw_frame frames[RAW_FRAMES];
};

static inline uint64_t raw_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000 + (uint64_t)ts.tv_nsec / 1000;
}

#endif
