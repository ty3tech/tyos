#include "t3/rp2/core.h"



#if OS_CAPS(IO_USB)

#include "pico/stdio/driver.h"
#include "pico/stdio.h"


#if RP2_STDIO_USB_ENABLED

#include "pico/stdio_usb.h"

code_t rp2_init_usb() {

}

#endif

#endif