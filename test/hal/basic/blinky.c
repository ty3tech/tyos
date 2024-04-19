#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/time.h"
#include "t3/io/pins.h"

static io_pin_t b12;

int main(void)
{
  hal_sys_init();

  io_pin_init(&b12, NULL, 27, true);
  hal_io_pin_init(&b12);
  bool is_on = false;

  while (1)
  {
      sleep(100, TIME_PREC_MS);

      io_pin_set_value(&b12, is_on);

      is_on = !is_on;
  }
}

