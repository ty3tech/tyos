#include "t3/core.h"
#include "t3/io.h"


typedef struct {
    output_pin_t clock;
    output_pin_t cs;
    output_pin_t mosi;
    
} sn74hc595_t;


void sn74hc595_dispose(sn74hc595_t *self);