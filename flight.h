/* SPDX-License-Identifier: AGPL-3.0-or-later
 * DJI OSD status getters as used by Tinkerglass mods/analog/stock_ui.c.
 * No FC commands or network listener. All DJI calls stay on the UI thread.
 */
static struct {
    void *object, *klass;
    void *(*get)(void *,void *);
    int (*connected)(void *), (*motors)(void *);
    atomic_bool pending;
    atomic_uint state;
} flight_status;

static void read_motors(void *unused) {
    (void)unused;
    void *s = flight_status.get(flight_status.object,flight_status.klass);
    unsigned value = 0;
    if (s && (flight_status.connected(s) & 255))
        value = (flight_status.motors(s) & 255) ? 2 : 1;
    atomic_store(&flight_status.state,value);
    atomic_store(&flight_status.pending,false);
}

static bool broadcast_ready(const char *path) {
    char text[512];
    tg_status info;
    if(tg_status_read(path,text,sizeof text) || !strstr(text,"USB Annex B")) return false;
    tg_status_parse(text,&info);
    return info.pid>1 && tg_status_writer_alive(&info);
}

static void *flight_worker(void *arg) {
    const tg_host *host=arg;
    const char *const keys[]=TG_INIT_BUILD_PROPERTIES;
    char value[PROP_VALUE_MAX],run[256],path[320];
    const tg_display_api *display=host->service_get(TG_SERVICE_DISPLAY,2);
    if(!display || !display->ui_post ||
       __system_property_get(keys[0],value)<=0 || strcmp(value,TG_RAW_STREAM_FIRMWARE_BUILD) ||
       host->path(TG_PATH_KIND_RUN,NULL,run,sizeof run)<0) return NULL;
    snprintf(path,sizeof path,"%s/" TG_HOME_STATUS,run);
    flight_status.object=dlsym(RTLD_DEFAULT,"DuOSDgCommonStatus");
    flight_status.klass=dlsym(RTLD_DEFAULT,"__vmt_DuOSDCommonStatus");
    *(void **)&flight_status.get=dlsym(RTLD_DEFAULT,"EwGetAutoObject");
    *(void **)&flight_status.connected=dlsym(RTLD_DEFAULT,"DuOSDCommonStatus_OnGetIsUavConnectedProp");
    *(void **)&flight_status.motors=dlsym(RTLD_DEFAULT,"DuOSDCommonStatus_OnGetIsMotorUpProp");
    if(!flight_status.object || !flight_status.klass || !flight_status.get ||
       !flight_status.connected || !flight_status.motors) {
        TG_LOG(host,TG_WARN,"DJI motor status missing"); return NULL;
    }
    struct sockaddr_in local={.sin_family=AF_INET,.sin_port=htons(TG_RAW_STREAM_ARM_PORT)};
    struct sockaddr_in dest=local;
    if(inet_pton(AF_INET,TG_RAW_STREAM_RNDIS_IP,&local.sin_addr)!=1 ||
       inet_pton(AF_INET,TG_RAW_STREAM_ARM_HOST,&dest.sin_addr)!=1)return NULL;
    TG_LOG(host,TG_INFO,"DJI motor status available");
    int fd=-1;
    unsigned seq=0;
    for(;;) {
        usleep(200000);
        if(!display->frames() || !broadcast_ready(path) ||
           __system_property_get("sys.usb.config",value)<=0 || strcmp(value,TG_USB_CONFIG_MODE)) {
            if(fd>=0){close(fd);fd=-1;}
            continue;
        }
        if(fd<0) {
            fd=socket(AF_INET,SOCK_DGRAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);
            if(fd<0)continue;
            if(bind(fd,(struct sockaddr *)&local,sizeof local)<0 ||
               connect(fd,(struct sockaddr *)&dest,sizeof dest)<0){close(fd);fd=-1;continue;}
        }
        if(atomic_exchange(&flight_status.pending,true)) continue;
        if(display->ui_post(read_motors,NULL)<0){atomic_store(&flight_status.pending,false);continue;}
        for(int i=0;i<20 && atomic_load(&flight_status.pending);i++)usleep(5000);
        if(atomic_load(&flight_status.pending))continue;
        uint32_t packet[3]={htonl(0x41563141u),htonl(++seq),htonl(atomic_load(&flight_status.state))};
        if(send(fd,packet,sizeof packet,MSG_NOSIGNAL)!=(ssize_t)sizeof packet){close(fd);fd=-1;}
    }
    return NULL;
}
