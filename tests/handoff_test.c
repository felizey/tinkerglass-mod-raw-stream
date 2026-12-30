/* SPDX-License-Identifier: AGPL-3.0-or-later */
/* Replay independent Annex B sequences into the real stream selection logic.
 * Usage: handoff_test old.au new.au pause_us [new_decoder, default 2]
 * stdout: bytes observed on one socket. Exit 2 = server closed the client,
 * 3 = socket open but no new picture was forwarded. */
#include "../stream.c"
#include <assert.h>

static int play(struct stream *s, struct raw_frame *f, int peer, const char *path,
                uintptr_t id, uint64_t start) {
    FILE *in = fopen(path, "rb");
    assert(in);
    int count = 0;
    while (fread(&f->len, sizeof f->len, 1, in) == 1) {
        assert(f->len && f->len < 50000);
        assert(fread(f->data, 1, f->len, in) == f->len);
        f->decoder = id;
        f->time_us = start;
        received(s, f, start);
        if (s->clients[0].fd < 0) { count = -2; break; }
        uint8_t bytes[65536];
        ssize_t n = recv(peer, bytes, sizeof bytes, MSG_DONTWAIT);
        if (n < 0) {
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
            count = -3; break;
        }
        assert(n > 0 && fwrite(bytes, 1, (size_t)n, stdout) == (size_t)n);
        count++;
        start += 20000;
    }
    fclose(in);
    return count;
}

int main(int argc, char **argv) {
    assert(argc == 4 || argc == 5);
    int pair[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0);
    int capacity = 128 << 10;
    assert(!setsockopt(pair[0], SOL_SOCKET, SO_SNDBUF, &capacity, sizeof capacity));
    assert(!setsockopt(pair[1], SOL_SOCKET, SO_RCVBUF, &capacity, sizeof capacity));
    struct stream s = {.active = -1, .format = STREAM_ANNEXB};
    for (unsigned i = 0; i < CLIENTS; i++) s.clients[i].fd = -1;
    s.clients[0] = (struct client){.fd=pair[0],.connected=1};
    s.out = malloc(MAX_AU_OUT + PS_CAP * PS_COUNT);
    struct raw_frame *f = calloc(1, sizeof(*f));
    assert(s.out && f);
    int first = play(&s, f, pair[1], argv[1], 1, 2000000);
    assert(first > 0);
    int next = play(&s, f, pair[1], argv[2], argc == 5 ? atoi(argv[4]) : 2,
                    s.last_picture + strtoull(argv[3], NULL, 10));
    fprintf(stderr, "old=%d new=%d\n", first, next);
    close_client(&s.clients[0]);
    close(pair[1]);
    free(s.out);
    free(f);
    return next < 0 ? -next : 0;
}
