#include "t3/modules/ina219_test/module.h"
#include "t3/io/i2c.h"
#include "t3/ic/voltage/ina219.h"
#include "t3/convert.h"


i2c_bus_t *i2c;
i2c_master_t i2c_master;
ina219_t ina219;
float shunt_voltage;
float current;
float power;
float bus_voltage;
float load_voltage;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t ina219_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    i2c = board_get_i2c(sys.board, 1);
    // on rp2, I2C1's SCL is on an odd pin (GPIO % 4 == 3) and its SDA on the one below
    i2c_bus_activate_master(i2c, &i2c_master,
        board_get_pin(sys.board, 15, PIN_NUM_SCHEME_GPIO),
        board_get_pin(sys.board, 14, PIN_NUM_SCHEME_GPIO),
        I2C_MASTER_FLAG_AUTO_SET_TARGET);
    // ina219_config_t cfg = ina219_default_config(0.1, 0.1);
    ina219_init(&ina219, i2c, 0b1000000, ina219_default_config(0.1, 1.1));
    ina219_set_pga(&ina219, INA219_PGA_DIV1_40MV);
    ina219_set_brng(&ina219, INA219_BRNG_16V_FSR);
    
    __init_comm();
    return CODE_SUCCESS;
}

code_t ina219_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

code_t ina219_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

static void __read_ina219_values() {
    bus_voltage = ina219_get_bus_voltage(&ina219, SI_FACTOR_BASE);
    shunt_voltage = ina219_get_shunt_voltage(&ina219, SI_FACTOR_BASE);
    load_voltage = ina219_get_load_voltage(&ina219, SI_FACTOR_BASE);
    current = ina219_get_current(&ina219, SI_FACTOR_BASE);
    power = ina219_get_power(&ina219, SI_FACTOR_BASE);

    debug("Bus Voltage: %.6fV", bus_voltage);
    debug("Shunt Voltage: %.6fV", shunt_voltage);
    debug("Load Voltage: %.6fV", load_voltage);
    debug("Current: %.6fA", current);
    debug("Power: %.6fW\r\n", power);
}

ticks_t last_update = 0;

code_t ina219_test_update() {
    // TODO: called every frame while the module is still running
    if (sys.clk.ticks - last_update > time_convert(1, TIME_PREC_S, TIME_PREC_TICKS)) {
        __read_ina219_values(&ina219);
        last_update = sys.clk.ticks;
    }
    
    return CODE_SUCCESS;
}

code_t ina219_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}