#include "t3/modules/tests/unit_test/module.h"


void run_test_ansi_log() {
    
    ansi_log_t log;
    ansi_log_init(&log, NULL);
    ansi_log_reset(&log);
    ansi_log_style_begin(&log, "bold", "red", "black");
    ansi_log_style_end(&log);
    ansi_log_style_text(&log, "test", "bold", "red", "black");
}