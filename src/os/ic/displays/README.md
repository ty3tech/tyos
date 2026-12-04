# Displays (`t3/ic/displays`)

Stub. It covers how a display is put together and the per-panel settings. Open work and
known bugs are in [TODO.md](../../../../TODO.md) §10.

## The parts

| Part | File | What it is |
| --- | --- | --- |
| Driver | `st7789v2.c`, `ssd1306.c`, … | One per **controller chip**. A `display_driver_t` table: RAM size, init/reset/address-window sequences, colour modes, how D/C is signalled. |
| Display | `display.c` | One per **panel**. A `display_t`, made by `display_init` from a driver and a `display_config_t`. Owns the drawing surface, the window into the controller's RAM, inversion and the backlight. |
| Display bus | `display_bus.c` | Runs the drivers' byte-code sequences (`DBUS_*`) over SPI, I2C or a custom interface, and handles the D/C, CS and RST pins. |
| Display manager | `display_mgr.c` | Optional. Builds the bus objects and the display from pin numbers, and keeps a list of displays. |
| Frame buffer | `frame_buf.c` | Optional. Draw to memory, then send the frame. |

## Controller settings and panel settings

The same controller is sold on many different modules. Anything that depends on the
glass or the module's board is set per display in `display_config_t`, not in the driver:

| Setting | Field | Default | Notes |
| --- | --- | --- | --- |
| Resolution | `resolution` | the controller's RAM size | The panel's own size, before rotation. |
| Window offset | `win` | centred in the controller's RAM | Set it when the panel isn't centred. |
| Rotation | `rotation` | 0 | Draw calls use the rotated space: a 76x284 panel at 90 is drawn to as 284x76. `surface->rect` is kept in that space by `drawing_surface_rotate`; the unrotated one is `surface->native_rect`. |
| Colour mode | `color_mode` | the driver's default | |
| Inversion | `inversion` | `DISPLAY_INVERSION_DEFAULT` | See below. |
| Backlight | `backlight` | no pin | See below. |
| SPI or I2C clock | `bus_params.baudrate` | 0: the driver's rate, normally the controller's maximum | Lower it for long or noisy wiring. Capped at the driver's `max_speed_hz`. The port rounds down to a rate it can make (40 MHz becomes 37.5 MHz on the rp2). |
| Whole serial config | `bus_params.serial_config` | what the driver sets on the SPI slave | Replaces the driver's mode, bit order and rate. Rarely needed. |

### Inversion

`inversion` is `DISPLAY_INVERSION_DEFAULT`, `_OFF` or `_ON`. On an ST77xx controller an
IPS panel needs it on and a TN panel needs it off; with the wrong one every colour is
inverted (black shows as white).

- `_DEFAULT` sends nothing, so the panel keeps what the driver's init sequence leaves
  (off for the ST7789).
- `_OFF` and `_ON` run the driver's `invert_off_seq` / `invert_on_seq` after the init
  sequence, and again after every `display_reinit`.
- `display_set_inversion()` changes it at run time.
- A driver without those two sequences can't do either, and `display_init` fails if one
  is asked for. Only the ST7789 driver has them so far.

### Backlight

`backlight` is a `display_backlight_config_t`:

| Field | Default | Meaning |
| --- | --- | --- |
| `pin` | `NULL` | The MCU pin wired to the module's backlight input. `NULL`: no backlight control. |
| `active_mode` | `IO_PIN_ACTIVE_HIGH` | The pin level that turns the light on. |
| `level` | `1.0` | Brightness once the display is set up, 0.0 to 1.0. |
| `use_pwm` | `true` | Use a PWM output so that levels between off and full work. |
| `pwm_frequency` | 0 | 0 uses `CFG_IC_DISPLAYS_BACKLIGHT_PWM_HZ` (100 kHz). |

`display_init` handles it the same way for every driver:

1. Takes the pin as an output with the light **off**.
2. Claims a free PWM output for it if `use_pwm` is set. If none is free the pin stays a
   plain output and any level above 0 is full on. That is logged as a warning, not an
   error.
3. Resets and initialises the panel, applies inversion, colour mode and rotation.
4. Sets the light to `level`.

`display_set_backlight()` changes the level afterwards. A driver that sets brightness
some other way (a contrast command, say) can supply its own `set_backlight` in the
config, and then the pin handling above is skipped for the starting level.

Check `active_mode` on the actual module. The Eastrising ER-TFTM2.25-1 (ST7789, 76x284)
documents BLK as active high and is active low. The symptom of the wrong polarity is a
panel that is almost black but still shows a faint picture.

## Displays on I2C (SSD1306)

> Checked on 2026-12-03 with a 128x64 SSD1306 module at address 0x3c on a Pico 2, with a
> frame buffer, first without DMA and then with it (rp2: see the port README's I2C
> section for how a frame goes out by DMA). The bytes below were read back from the firmware and
> every transfer was acknowledged. Drawing without a frame buffer has not been checked
> (see "1-bit displays" below).

An I2C display is an `i2c_slave_t` on a bus (see
[src/os/io/README.md](../../io/README.md#i2c)). With the display manager:

```c
cfg.driver_type = DISPLAY_DRIVER_SSD1306;
cfg.bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_I2C;
// assign .i2c as a whole: it shares its storage with .spi, which holds the defaults
cfg.bus_config.i2c = DISPLAY_MGR_I2C_CONFIG(.inst_num = 0, .addr = 0x3c, .scl = 21, .sda = 20);
display_mgr_add_display(&mgr, &cfg);
```

`master`, `slave` and `slave_device` in that config are optional storage: what is left
`NULL` is allocated, and a bus that is already running keeps its master. `rst` is for
modules that bring the reset pin out. The manager probes the address before it starts
the init sequence, so a display that isn't there is reported as such
(`no display answered on i2c0 at address 0x3c`).

**Clock.** The display asks for the controller's maximum (400 kHz for the SSD1306)
unless `bus_params.baudrate` or `bus_params.serial_config` says otherwise. That is the
display's own limit: the bus runs at the lowest limit among all devices on it.

**No D/C pin.** The controller is told what the bytes are by a control byte that
follows the address in every transfer: `0x00` for commands, `0x40` for pixel data. In
the driver this is `mode_change_type = DBUS_MODE_CHANGE_TYPE_BYTE` with one byte per
mode, and the display bus (`__display_bus_write_bytes`) handles it:

- **A mode with a byte** (`cmd_mode_byte`, `args_mode_byte`): the bus puts it in front
  of the bytes, by copying them. Each command byte and each argument byte goes out as a
  transfer of its own, `[0x00, byte]`. Only short writes are copied
  (`DBUS_MODE_BYTE_MAX_COPY`).
- **A mode with an empty byte** (`data_mode_byte` on the SSD1306): nothing is added. The
  buffer has to start with the control byte already. The SSD1306 driver reserves the
  first byte of its frame buffer for it (`frame_buf_config_t.buffer_offset = 1`), so a
  frame is sent as one transfer of 1025 bytes without being copied.

Before 2026-12-03 the bus put the *args* byte in front of every write, pixel data
included, so a frame was sent as commands.

**Rotation.** 0 and 180 only, set with the manager's `rotation` field or
`display_set_rotation` at any time (no re-init). The driver sends the segment remap
(`0xa0`/`0xa1`) and COM scan direction (`0xc0`/`0xc8`) pair; rotation 0 is `0xa1` +
`0xc8`, upright on the 0.96" 128x64 module with the header at the top. After a change at
runtime the picture is mirrored until the next full frame, because the segment remap only
applies to bytes written after it. 90 and 270 are refused: the controller can't swap rows
and columns, so that has to be done in the frame buffer (planned, TODO §10c). Added on
2026-12-03; rotation 0 is what was checked by eye, 180 has not been tried yet.

## Unplugging a display while running

An I2C display acknowledges what it is sent, so the code can tell when it is gone.
SPI and parallel displays only listen, so none of this applies to them.

- **Noticed** when the address window is set at the start of a draw
  (`__display_set_addr_win` in [display.c](display.c)): the commands fail and a probe of
  the address gets no answer. One warning is logged and `display->is_lost` is set.
- **While it is gone** nothing is sent to it. Setting the window returns
  `CODE_NOT_CONNECTED` without logging, and so does `frame_buf_write_to_display`. A
  caller keeps sending frames and treats that code as "not now"
  (`display_is_connected` tells the same).
- **Looking for it:** every `DISPLAY_RECOVER_INTERVAL_MS` (250) one of those calls
  probes the address, which costs a 2-byte transfer.
- **When it answers** it is set up from scratch with `display_recover`: reset, init
  sequence, inversion, colour mode, rotation, backlight level. A display that lost
  power comes back with its controller off, which is why a probe alone isn't enough.
  This blocks for the delays in the init sequence (about 0.2 s for the SSD1306), once.
  The frame that triggered it is then sent.

`display_recover` can also be called by hand, for an SPI display that is known to have
been power-cycled.

`CODE_NOT_CONNECTED` comes back on every draw while the display is gone, so don't wrap
those calls in `try()`, `if_not_try()` or `try_fail()`: the macros log every failure
with a full error block. Take the result into a variable and test it, as
`__frame_buf_write_to_display_area` and `display_test_update` do.

A driver that replaces `display->set_addr_win` with its own bypasses the check.

Tried on 2026-12-04 with the SSD1306: unplug and replug are both detected, mid-DMA
frame included, and the test carries on where it was.

## 1-bit displays: how pixels are stored

> The frame buffer part was rewritten on 2026-12-03 after the SSD1306 showed every row
> of pixels as short vertical strokes spread over the screen. It builds and runs; the
> picture is being confirmed by eye. The part without a frame buffer was fixed by
> reading the code and has not been run.

The SSD1306 family (SSD1306, SSD1309, SH1106) stores 8 pixels per byte, and the 8 are
**on top of each other**: one byte is a piece of a column, 8 rows high, with bit 0 at
the top. 8 rows are a *page*. A 128x64 display has 8 pages of 128 bytes.

So for a pixel at `(x, y)` the bit is always `y % 8` and the page is `y / 8`. The
addressing mode (command `0x20`) does not change that. It only sets the order in which
the display takes the bytes, and a frame buffer has to be in that order to be sent as
it is:

| Mode | Order | Index of the byte |
| --- | --- | --- |
| `DISPLAY_ADDRESSING_MODE_HORIZONTAL` (SSD1306 driver default) | page after page, each left to right | `page * width + x` |
| `DISPLAY_ADDRESSING_MODE_VERTICAL` | column after column, each top to bottom | `x * (height / 8) + page` |
| `DISPLAY_ADDRESSING_MODE_PAGE` | not implemented | |

In the code this is `__frame_buf_mono_index` in [frame_buf.c](frame_buf.c), used by the
frame buffer's pixel and rect functions. The horizontal case used to be
`y * (width / 8) + x / 8` with bit `x % 8`: 8 pixels next to each other per byte, which
is how a bitmap file is packed and not how this controller is.

The address window follows from the same layout: columns are pixels, rows are pages.
`__display_set_addr_win` turns rows `y0` to `y0 + h - 1` into the pages they touch.

**Without a frame buffer** (`display_draw_px`, `display_fill_rect` on the display's own
surface) a 1-bit display can only be written a byte at a time, and it can't be read
back on SPI or I2C. Drawing one pixel therefore clears the other 7 in its byte, and a
rect clears what shares its first and last page. Use a frame buffer for anything but
whole-screen fills.

## The SPI clock of a display

A display on SPI runs at its driver's `max_speed_hz` unless the caller sets
`display_config.bus_params.baudrate` or passes a `serial_config`. A caller's rate above
the driver's limit is cut to the limit with a warning. The port picks the nearest rate
it can make at or under the request (the SSD1351's 10 MHz comes out as about 7.8 MHz on
the RP2350). Lower the rate with `bus_params.baudrate` for long or loose wiring.

## SSD1309 on SPI

`ssd1309.c` and `ssd1309.h`, added through `display_mgr_add_ssd1309_spi`. Not yet seen
working on a panel (see TODO §10b). It shares the SSD1306's pixel layout, so the frame
buffer code is the same.

- **D/C pin.** `pins_cad = DBUS_CAD_001`: low for a command and for its arguments, high
  only for pixel data. (The ST77xx controllers take arguments with D/C high.) If the
  line stays low the controller reads every frame as commands, and the panel flickers,
  goes blank or lights fully at random.
- **Addressing mode.** The init sequence sets horizontal mode (`0x20 0x00`), and the
  driver's `default_addressing_mode` says the same. The two must agree, because the
  frame buffer orders its bytes for the mode the display reports.
- **Clock.** The driver's `max_speed_hz` is 4 MHz. The controller's own limit is
  10 MHz.
- **Interface selection is on the module.** A module that offers both SPI and I2C
  selects one with resistors or solder jumpers, and in I2C mode the D/C pad becomes
  the address bit. Check those when D/C does not follow the GPIO.

### Waveshare 2.42" OLED module (128x64)

From the Waveshare wiki page for the module (read 2026-12-04):

- Pins: VCC, GND, DIN (MOSI), CLK, CS (active low), DC (low = command), RST (active
  low). Data is taken on the rising clock edge, most significant bit first.
- 4-wire SPI is the factory setting: two 0R resistors at the top left of the back sit
  in the "SPI" position. Moving both to "I2C" selects I2C, where DC sets the address
  (low 0x3c, high 0x3d) and CS is unused.
- Supply 3.3 V or 5 V. At 3.3 V it draws about 196 mA with every pixel on and 7.3 mA
  with every pixel off. That is most of what the Pico's 3V3 pin can give (about
  300 mA for everything on it), so feed it from VBUS/5 V or its own supply when other
  displays share the rail, or keep the contrast (`0x81`) low.
- Waveshare warns against leaving the same picture on for a long time (burn-in).

## Bringing up a panel that shows nothing

`src/modules/tests/display_test/ssd1309_diag.c` (`CFG_MOD_SSD1309_DIAG`) does the same
for an SSD1309 and goes one step further down: it uses no SPI peripheral, and clocks
every byte out by hand on the `DISPLAY_SPI1_*` pins at about 50 kHz. Its first stage
sends only "display on" and "all pixels on" after a reset, so a panel that stays dark
there has a wiring, interface-select or drive-voltage problem, not a software one.

To check that a GPIO really moves its pin, read `IO_BANK0 GPIOn_STATUS` (`0x40028000 +
8 * n` on the RP2350) with the debug probe: bit 9 is the level the chip drives, bit 13
the output enable, bit 17 the level at the pad. Driven high with the pad low means
something outside the chip holds the line.


`src/modules/tests/display_test/st7789_diag.c` (`CFG_MOD_ST7789_DIAG` in that module's
`module.h`) drives an ST7789 with only the SPI bus and GPIO, no display code, and steps
through backlight levels, inversion, full-RAM colour fills and the assumed window. Each
stage is announced on the serial log. It tells a wiring or panel problem apart from a
problem in the display code, and it is how the two settings above were found.
