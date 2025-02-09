#include "t3/net/wifi.h"
#include "t3/str.h"


#if OS_CAPS(NET_WIFI)

// right now these all do the same thing... but they could be different in the future
// and each would be used in a different context. 
// i.e. it would feel weird to call 'dispose' when you want to init an obj
void wifi_ap_reset(wifi_access_point_t *self) {
    strclr(&self->ssid);
    memset(self->bssid, 0, sizeof(self->bssid));
    self->rssi = 0;
    self->channel = 0;
    self->auth_caps = WIFI_AUTH_CAPS_OPEN;
}

void wifi_ap_init(wifi_access_point_t *self) {
    wifi_ap_reset(self);
}

void wifi_ap_dispose(wifi_access_point_t *self) {
    wifi_ap_reset(self);
}

#endif