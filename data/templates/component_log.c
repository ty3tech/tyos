static component_log_t __log;
#define __verbose(...) component_verbose(&__log, __VA_ARGS__)
#define __debug(...) component_debug(&__log, __VA_ARGS__)
#define __info(...) component_info(&__log, __VA_ARGS__)
#define __warn(...) component_warn(&__log, __VA_ARGS__)
#define __error(_code, ...) component_error(&__log, _code, __VA_ARGS__)
#define __fatal(_code, ...) component_fatal(&__log, _code, __VA_ARGS__)