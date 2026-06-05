void hal_sys_debug_break() {
    __asm volatile
    (
        "   bkpt #0                          \n"
    );
}