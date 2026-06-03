void hal_sys_debug_break() {
    __asm volatile
    (
        "       .section .text.hal_sys_debug_break, \"ax\" \n"
        "       .global hal_sys_debug_break          \n"
        "hal_sys_debug_break:                      \n"
        "       bkpt #0                          \n"
        "       bx lr                            \n"
    );
}