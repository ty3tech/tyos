#pragma once


#include "t3/core.h"
#include "t3/net/ip.h"


void wifi_ap_reset(wifi_access_point_t *self);
void wifi_ap_init(wifi_access_point_t *self);
void wifi_ap_dispose(wifi_access_point_t *self);