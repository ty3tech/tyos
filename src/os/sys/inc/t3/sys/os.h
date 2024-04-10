#pragma once

typedef enum {
    OS_STATE_STARTING,
    OS_STATE_RUNNING,
    OS_STATE_PAUSED,
    OS_STATE_SLEEPING,
    OS_STATE_RESTARTING,
    OS_STATE_STOPPING,
    OS_STATE_STOPPED,
} os_state_t;

extern os_state_t os_state; 