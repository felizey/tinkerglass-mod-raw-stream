/* SPDX-License-Identifier: AGPL-3.0-or-later
 * Test real mode handshake, stable decoder release, stock PID polling and
 * LIVEVIEW retries. /proc and Android init are local fixtures. */
#define _GNU_SOURCE
#include <dirent.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#ifdef __APPLE__
#define SOCK_CLOEXEC 0
#define prctl(...) (-1)
#define syscall(...) (-1)
#endif
static DIR *fixture_dir(const char *path) {
    assert(!strncmp(path,"/proc",5));
    char name[256];
    snprintf(name, sizeof name, "mock%s", path+5);
    return opendir(name);
}
static ssize_t fixture_link(const char *path, char *out, size_t cap) {
    assert(!strncmp(path,"/proc/",6));
    return readlink(path+6,out,cap);
}
#define opendir fixture_dir
#define readlink fixture_link
#define main unused_launcher_main
#include "launcher.c"
#undef main
#undef opendir
#undef readlink
int __system_property_get(const char *name,char *value) {
    (void)name; (void)value; abort();
}
int __system_property_set(const char *name,const char *value) {
    assert(!strcmp(name,TG_RAW_STREAM_MEDIA_PROP) && !strcmp(value,"1"));
    assert(mkdir("mock/23",0700)==0);
    return 0;
}
struct stream *stream_open(const char *ip,bool fix,enum stream_format f) {
    (void)ip; (void)fix; (void)f; abort();
}
void stream_set_log(struct stream *s,const char *path) { (void)s; (void)path; abort(); }
void stream_close(struct stream *s) { (void)s; abort(); }
enum codec stream_step(struct stream *s,struct raw_ring *r) { (void)s; (void)r; abort(); }
static void marker(const char *name) {
    int fd = open(name,O_WRONLY|O_CREAT|O_TRUNC,0600);
    assert(fd>=0);
    close(fd);
}
static void handoff(const char *label, int sig, bool buffered, bool retry, bool legacy) {
    marker("requests");
    if (buffered) marker("buffered");
    if (retry) marker("retry");
    stopping=stopped_by_toggle=session_stopping=0;
    uint64_t start=raw_time_us();
    stop(sig);
    assert(quiesce_media(12));
    assert(raw_time_us()-start>=300000);
    assert(rmdir("mock/12/fd")==0 && rmdir("mock/12")==0);
    /* Fixed teardown + init delay, independent of the two PID/FD checks. */
    sleep_ms(550);
    int pid=restore_stock();
    assert(pid==23 && resume_media(pid,NULL,NULL));
    uint64_t elapsed=raw_time_us()-start;
    char requests[64]={0};
    FILE *f=fopen("requests","r");
    assert(f && fread(requests,1,sizeof requests-1,f)>0);
    fclose(f);
    assert(!strcmp(requests,retry?"0\n1\n1\n":"0\n1\n"));
    printf("%s %s %.1f ms\n",legacy?"arm.1":"arm.2",label,elapsed/1000.);
    fflush(stdout);
    if(sig==SIGUSR1 || legacy) assert(elapsed>3000000);
    else assert(elapsed<3000000);
    if(buffered) assert(unlink("buffered")==0);
    assert(rmdir("mock/23")==0 && mkdir("mock/12",0700)==0 && mkdir("mock/12/fd",0700)==0);
}
int main(int argc,char **argv) {
    assert(argc==2);
    assert(mkdir("12",0700)==0 && mkdir("23",0700)==0);
    assert(symlink(TG_RAW_STREAM_MEDIA,"12/exe")==0 && symlink(TG_RAW_STREAM_MEDIA,"23/exe")==0);
    bool old=!strcmp(argv[1],"legacy");
    handoff("session",SIGTERM,false,false,old);
    handoff("session-buffered-retry",SIGTERM,true,true,old);
    if (!old) {
        handoff("manual",SIGUSR1,false,false,false);
        stop(SIGTERM);
        marker("wrong");
        assert(!quiesce_media(12));
        assert(unlink("wrong")==0);
        assert(symlink("/dev/hantrodec","mock/12/fd/7")==0);
        assert(!quiesce_media(12));
        assert(!resume_media(99,NULL,NULL));
        puts("PASS rejected incorrect IDLE, open decoder and missing media");
    }
}
