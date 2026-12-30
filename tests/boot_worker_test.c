/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Exercise the real boot worker with a simulated monotonic clock, UI, USB
 * profile and menu. Never binds or writes the real Tinkerglass paths. */
#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <arpa/inet.h>
#include "capture.h"
#include "autostart.h"
#include "tg.h"
#include "tg_request.h"
#include "tg_raw_stream_contract.h"
#include <sys/system_properties.h>
#ifndef SOCK_CLOEXEC
#define SOCK_CLOEXEC 0
#endif
static bool boot = true, usb = true, screen = true, enabled = true, annex = true;
static bool ui_first = true;
static int mock_path(int k, const char *m, char *out, int len) {
    assert(k==TG_PATH_KIND_RUN && m==NULL);
    return snprintf(out,len,"test");
}
static int launches;
static uint64_t usecs, cancel_at;
static unsigned long frames(void) { return screen; }
static const tg_display_api display = { .frames=frames };
static const void *service(const char *n, int v) {
    assert(!strcmp(n, TG_SERVICE_DISPLAY) && v==1);
    return &display;
}
static void logger(char level, const char *component, const char *fmt, ...) {
    (void)level; (void)component; (void)fmt;
}
static int cfg(const char *mod, const char *key, char *out, int len) {
    assert(!mod);
    if (!strcmp(key,"output")) return snprintf(out,len,"%s",annex ? "USB Annex B" : "MPEG-TS");
    assert(!strcmp(key,"auto_broadcast"));
    return snprintf(out,len,"%d", enabled && (!cancel_at || usecs<cancel_at));
}
static int send_request(const char *prefix, const char *writer, const char *req, size_t n) {
    char expected[96];
    snprintf(expected,sizeof expected,"raw_stream --boot %d\n",getpid());
    assert(!strcmp(prefix,TG_PATH_RUN "/" TG_FILE_LAUNCH));
    assert(!strcmp(writer,"raw_stream") && n==strlen(expected) && !strcmp(req,expected));
    launches++;
    return 0;
}
int __system_property_get(const char *key, char *val) {
    assert(!strcmp(key,"sys.usb.config"));
    return snprintf(val, PROP_VALUE_MAX,"%s",usb ? TG_USB_CONFIG_MODE : TG_USB_CONFIG_STOCK);
}
static int delay_us(unsigned us) { usecs+=us; return 0; }
static int simulated_bind(int fd, const struct sockaddr *addr, size_t len) {
    assert(fd>=0 && len==sizeof(struct sockaddr_in));
    const struct sockaddr_in *v4=(const struct sockaddr_in *)addr;
    assert(!v4->sin_port && v4->sin_addr.s_addr==inet_addr(TG_RAW_STREAM_RNDIS_IP));
    return 0;
}
#define raw_first_action(dir,name) (!strcmp((dir),"test") && !strcmp((name),"startup.boot") && ui_first)
#define bind simulated_bind
#define raw_time_us() (usecs)
#define usleep delay_us
#define raw_session(ui) (boot && (ui) == getpid())
#define tg_request_put(prefix,writer,req,n,path,size) ((void)(size),send_request(prefix,writer,req,n))
#include "../tap.c"
static int attempt(void) {
    tg_host h = {.path=mock_path,.log=logger,.mod_id="raw_stream",.cfg_get=cfg,.service_get=service};
    launches=0; usecs=0;
    boot_worker(&h);
    return launches;
}
int main(void) {
    assert(attempt()==1 && usecs>=2500000 && usecs<3000000);
    ui_first=false; assert(!attempt()); ui_first=true;
    boot=false; assert(!attempt()); boot=true;
    enabled=false; assert(!attempt()); enabled=true;
    annex=false; assert(!attempt()); annex=true;
    screen=false; assert(!attempt() && usecs<12500000); screen=true;
    usb=false; assert(!attempt() && usecs<12500000); usb=true;
    cancel_at=2000000; assert(!attempt());
    puts("boot request, UI, USB, MPEG-TS, manual startup and cancellation checks passed");
}
