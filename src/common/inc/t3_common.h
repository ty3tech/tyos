#pragma once


#include "t3_config.h"
#include "types.h"


#ifndef DEBUG
#define DEBUG 1
#endif


#define __VA_OPT__SUPPORTED

#ifdef __VA_OPT__SUPPORTED
// https://www.scs.stanford.edu/~dm/blog/va-opt.html

#define PARENS ()
#define EXPAND(...) EXPAND5(EXPAND5(EXPAND5(EXPAND5(__VA_ARGS__))))
#define EXPAND5(...) EXPAND4(EXPAND4(EXPAND4(EXPAND4(__VA_ARGS__))))
#define EXPAND4(...) EXPAND3(EXPAND3(EXPAND3(EXPAND3(__VA_ARGS__))))
#define EXPAND3(...) EXPAND2(EXPAND2(EXPAND2(EXPAND2(__VA_ARGS__))))
#define EXPAND2(...) EXPAND1(EXPAND1(EXPAND1(EXPAND1(__VA_ARGS__))))
#define EXPAND1(...) __VA_ARGS__

#define CALL_MACRO_FOR_EACH(macro, ...)                                    \
    __VA_OPT__(EXPAND(FOR_EACH_HELPER(macro, __VA_ARGS__)))
#define FOR_EACH_HELPER(macro, a1, ...)                                    \
    macro(a1)                                                             \
    __VA_OPT__(FOR_EACH_AGAIN PARENS (macro, __VA_ARGS__))
#define FOR_EACH_AGAIN() FOR_EACH_HELPER

#else

// Accept any number of args >= N, but expand to just the Nth one.
// Here, N == 6.
#define _GET_NTH_ARG(_1, _2, _3, _4, _5, _6, N, ...) N

// Define some macros to help us create overrides based on the
// arity of a for-each-style macro.
#define _fe_0(_call, ...)
#define _fe_1(_call, x) _call(x)
#define _fe_2(_call, x, ...) _call(x) _fe_1(_call, __VA_ARGS__)
#define _fe_3(_call, x, ...) _call(x) _fe_2(_call, __VA_ARGS__)
#define _fe_4(_call, x, ...) _call(x) _fe_3(_call, __VA_ARGS__)
#define _fe_5(_call, x, ...) _call(x) _fe_4(_call, __VA_ARGS__)

#define CALL_MACRO_FOR_EACH(_macro, ...) \
    _GET_NTH_ARG("ignored", ##__VA_ARGS__, \
    _fe_5, _fe_4, _fe_3, _fe_2, _fe_1, _fe_0)(_macro, ##__VA_ARGS__)

#endif


#define XSTR( _str ) #_str
#define STR(_str) XSTR(_str)
#define MAKE_STR( _str_func, _str ) _str_func(_str)
#define OPT_VARGS(...) , ## __VA_ARGS__ 
#define __NL__ \
    
#define CONFIG(_type, _defaults, ...) \
((_type){ \
    _defaults \
    OPT_VARGS(__VA_ARGS__) \
})
#define BASE_CONFIG(_TYPE) __CONCAT(_TYPE, _CONFIG_DEFAULT)

#define ARRAY_LEN(_a) (_a == NULL ? 0 : (sizeof(_a) / sizeof(_a[0])))



// Statements like:
 // #pragma message(Reminder "Fix this problem!")
 // Which will cause messages like:
 // C:/Source/Project/main.cpp(47): Reminder: Fix this problem!
 // to show up during compiles. Note that you can NOT use the
 // words "error" or "warning" in your reminders, since it will
 // make the IDE think it should abort execution. You can double
 // click on these messages and jump to the line in question.

#define LINE_NUM_STR MAKE_STR( STR, __LINE__ )
#define MAKE_MSG(_msg_type, _msg) __FILE__ "(" LINE_NUM_STR ") : " #_msg_type ": " _msg
#define MSG_TODO(_msg) MAKE_MSG(TODO, _msg)
#define MSG_FIXME(_msg) MAKE_MSG(FIXME, _msg)
#define MSG_NOTE(_msg) MAKE_MSG(NOTE, _msg)
#define MSG_TRACE(_msg) MAKE_MSG(TRACE, _msg)

typedef struct __ex ex_t;

extern const char STR_TERM;


extern equality_comparer_t compare_by_ref;
extern equality_comparer_t compare_by_val;

typedef struct __ex {
    code_t os_code;
    const char *os_code_str;
    int native_code;
    const char *native_code_str;
    void *stack_ptr;
    const char *file;
    int line;
    const char *function;
    const char *expression;
    const char *msg;
    ex_t *base;
    ex_t **inner;
} ex_t;

typedef code_t (*catch_t)(ex_t *ex);

extern void nop(void);
extern void hal_nop(void);
// extern int set_error_handler(jmp_buf *buf);
// void raise_error_msg(char *msg, ...);
extern const char *code_to_string(code_t code);
// extern code_t handle_code(code_t code);
// extern bool try(code_t code);
code_t _try_os(code_t os_code, void *stack_ptr, const char *file, int line, const char *function, const char *expression);
code_t _try_hal(int hal_code, void *stack_ptr, const char *file, int line, const char *function, const char *expression);
// extern bool try_catch(ex_handler_t catch, code_t code);
// extern bool try_raise(code_t code);

// TODO: these are not necessarily thread-safe, should we use a mutex?
extern code_t _os_code;
extern int _native_code;

// TODO: should success be defined as == CODE_SUCCESS, or >= CODE_SUCCESS? 
// anythong >CODE_SUCCESS is a non-failure code, to technically success?
#define TRY_SUCCESS _os_code >= CODE_SUCCESS
#define TRY_FAILURE _os_code < CODE_SUCCESS

// TODO: should try consider a non-zero _os_code as a failure? or should anything non-negative be success??
#define if_try(_expr) \
    _os_code = _try_os(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr); \
    if (TRY_SUCCESS) 
#define hal_if_try(_expr) \
    _os_code = _try_hal(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr); \
    if (TRY_SUCCESS) 
#define if_not_try(_expr) \
    _os_code = _try_os(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr); \
    if (TRY_FAILURE) 
#define hal_if_not_try(_expr) \
    _os_code = _try_hal(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr); \
    if (TRY_FAILURE) 
#define try(_expr) \
    _try_os(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr)
#define try_fail(_expr) \
    if_not_try(_expr) return _os_code
#define hal_try_fail(_expr) \
    hal_if_not_try(_expr) return _os_code
#define hal_try(_expr) \
    _try_hal(_expr, __builtin_return_address(0), __FILE__, __LINE__, __ASSERT_FUNC, #_expr)
// try_cleanup evaluates the expression and if it fails, sets the result to the current _os_code and jumps to the cleanup label.
// expects a variable named 'result' to be defined in the current scope and a 'cleanup' label to jump to on failure.
#define try_cleanup(_expr) \
    result = _os_code; \
    if_not_try(_expr) { \
        goto cleanup; \
    }
#define try_catch(_expr, _catch) \
    _os_code = _expr;  \
    _native_code = hal_sys_translate_os_code(_os_code);  \
    do {                                                \
        handle_error_code(_os_code, _native_code, false, _catch, __builtin_return_address(0),  __FILE__, __LINE__,    \
                                __ASSERT_FUNC, #_expr);     \
    } while(0)
#define hal_try_catch(_expr, _catch) \
    _native_code = _expr;  \
    _os_code = hal_sys_translate_native_code(_native_code);  \
    do {                                                \
        handle_error_code(_os_code, _native_code, false, _catch, __builtin_return_address(0), __FILE__, __LINE__,    \
                                __ASSERT_FUNC, #_expr);     \
    } while(0)
#define try_raise(_expr) \
    _os_code = _expr;  \
    _native_code = hal_sys_translate_os_code(_os_code);  \
    do {                                                \
        handle_error_code(_os_code, _native_code, true, NULL, __builtin_return_address(0), __FILE__, __LINE__,    \
                                __ASSERT_FUNC, #_expr);     \
    } while(0)
#define hal_try_raise(_expr) \
    _native_code = _expr;  \
    _os_code = hal_sys_translate_native_code(_native_code);  \
    do {                                                \
        handle_error_code(_os_code, _native_code, true, NULL, __builtin_return_address(0), __FILE__, __LINE__,    \
                                __ASSERT_FUNC, #_expr);     \
    } while(0)
#define __try_fail_seq_member(_expr) if_not_try(_expr) { return _os_code; }
#define try_fail_seq(...) do { CALL_MACRO_FOR_EACH(__try_fail_seq_member, ##__VA_ARGS__) } while(0)

#define __try_seq_member(_expr) try(_expr);
#define try_seq(...) do { CALL_MACRO_FOR_EACH(__try_seq_member, ##__VA_ARGS__) } while(0)

#define __if_try_seq_member(_expr) if_not_try(_expr) { break; }
#define if_try_seq(...) do { CALL_MACRO_FOR_EACH(__if_try_seq_member, ##__VA_ARGS__) } while(0); if (_os_code == CODE_SUCCESS) 

#define __if_not_try_seq_member(_expr) if_not_try(_expr) { break; }
#define if_not_try_seq(...) do { CALL_MACRO_FOR_EACH(__if_not_try_seq_member, ##__VA_ARGS__) } while(0); if (_os_code < CODE_SUCCESS)

#define __try_partial_seq_member(_expr) if_try(_expr) { if (_os_code < CODE_SUCCESS) { _os_code = CODE_PARTIAL_SUCCESS; } } else { if (_os_code == CODE_SUCCESS) { _os_code = CODE_PARTIAL_SUCCESS; } }
#define try_partial_seq(...) do { _os_code = CODE_SUCCESS; CALL_MACRO_FOR_EACH(__try_partial_seq_member, ##__VA_ARGS__) } while(0)


extern bool datatype_is_null(datatype_t datatype);
extern bool datatype_is_len(datatype_t datatype);
extern bool datatype_is_int(datatype_t datatype);
extern bool datatype_is_signed(datatype_t datatype);
extern bool datatype_is_tuple(datatype_t datatype);
extern bool datatype_is_decimal(datatype_t datatype);
extern bool datatype_is_bool(datatype_t datatype);
extern bool datatype_is_str(datatype_t datatype);
extern bool datatype_is_ptr(datatype_t datatype);
extern bool datatype_is_obj(datatype_t datatype);
extern bool datatype_is_buf(datatype_t datatype);
extern bool datatype_is_time(datatype_t datatype);
extern bool datatype_is_scalar(datatype_t datatype);
extern bool datatype_is_valid(datatype_t datatype);
extern bool datatype_is_container(datatype_t datatype);
// get the size of a single instance, or the provided instance, of the datatype. size_hint is used to calculate the size of variable length datatypes such as strings or arrays.
extern len_t datatype_get_size(datatype_t datatype, len_t size_hint, void *pvalue);
// used to measure tje size of special "length" datatypes, such as DATATYPE_LEN8, DATATYPE_LEN16, etc. which are used to serialize variable length data.
extern len_t datatype_get_len(datatype_t len_datatype, void *plen_value);
extern len_t datatype_calc_size(datatype_t len_datatype, void *plen_value, len_t member_size);
extern char *datatype_to_string(datatype_t datatype, void *pvalue, len_t size);

extern int datatype_compare(datatype_t datatype, void *a, void *b);
extern bool datatype_compare_predicate(void *item, void *args);

extern void raise_error_type(int err_type);
extern void raise_error_type_msg(int err_type, char *msg, ...);


#define __DEFAULT_VALUE_bool (bool)0
#define __DEFAULT_VALUE__Bool __DEFAULT_VALUE_bool
#define __DEFAULT_VALUE_char (char)0
#define __DEFAULT_VALUE_short (short)0
#define __DEFAULT_VALUE_int (int)0
#define __DEFAULT_VALUE_long (long)0
#define __DEFAULT_VALUE_float (float)0.0f
#define __DEFAULT_VALUE_double (double)0.0
#define __DEFAULT_VALUE_int8 (int8_t)0
#define __DEFAULT_VALUE_int16 (int16_t)0
#define __DEFAULT_VALUE_int32 (int32_t)0
#define __DEFAULT_VALUE_int64 (int64_t)0
#define __DEFAULT_VALUE_uint8 (uint8_t)0
#define __DEFAULT_VALUE_uint16 (uint16_t)0
#define __DEFAULT_VALUE_uint32 (uint32_t)0
#define __DEFAULT_VALUE_uint64 (uint64_t)0
#define __DEFAULT_VALUE_inst_num_t (inst_num_t)0
#define __DEFAULT_VALUE_ticks_t (ticks_t)0
#define __DEFAULT_VALUE_number 0
#define __DEFAULT_VALUE_num __DEFAULT_VALUE_number
#define __DEFAULT_VALUE_ptr NULL
#define __DEFAULT_VALUE_string __DEFAULT_VALUE_ptr
#define __DEFAULT_VALUE_str __DEFAULT_VALUE_string

#define DEFAULT_VALUE(_type) (__DEFAULT_VALUE_##_type)


// TODO: add NOTICE level betweeb INFO and WARN?
typedef enum {
    LOG_VERBOSE = 0,
    LOG_DEBUG = 1,
    LOG_INFO = 2,
    LOG_WARN = 3,
    LOG_ERROR = 4,
    LOG_FATAL = 5,
    LOG_NONE = 6
} log_severity_t;

// TODO: should these be macros that can be turned off in release?
extern void debug(char *msg, ...);
extern void info(char *msg, ...);
extern void warn(char *msg, ...);
extern code_t error(code_t code, char *msg, ...);
extern code_t fatal(code_t code, char *msg, ...);

#define LEN(_array) (sizeof(_array) / sizeof(*_array))
extern len_t len(void *parray, size_t item_size);

// TODO: should these be turned off in release?
// validation macros check one or more conditions each and return an error code if the condition fails
// these macros require that the calling function returns a code_t value.
#define fail(_cond) if (_cond) return error(CODE_VALIDATION_FAILURE, "assert failed: "#_cond)
#define validateq(_cond) if (!(_cond)) return CODE_VALIDATION_FAILURE
#define validate(_cond) if (!(_cond)) return error(CODE_VALIDATION_FAILURE, "assert failed: "#_cond)
#define __validate_not_null(_cond) if ((_cond) == NULL) return error(CODE_NULL_REF, "null reference assert failed: "#_cond);
#define validate_not_null(...) do { CALL_MACRO_FOR_EACH(__validate_not_null, ##__VA_ARGS__) } while(0)
#define __validate_null(_cond) if ((_cond) != NULL) return error(CODE_NULL_REF, "not-null reference assert failed: "#_cond);
#define validate_null(...) do { CALL_MACRO_FOR_EACH(__validate_null, ##__VA_ARGS__) } while(0)
#define __if_any_null(_cond) if ((_cond) == NULL) { _os_code = error(CODE_NULL_REF, "null reference assert failed: "#_cond); break; }
#define if_any_null(...) do { CALL_MACRO_FOR_EACH(__if_any_null, ##__VA_ARGS__) } while(0); if (_os_code < CODE_SUCCESS) 
#define __if_all_null(_cond) if ((_cond) != NULL) { _os_code = CODE_NULL_REF; } else { _os_code = CODE_SUCCESS; }
#define if_all_null(...) do { CALL_MACRO_FOR_EACH(__if_all_null, ##__VA_ARGS__) } while(0); if (_os_code < CODE_SUCCESS) 
#define validates(_cond, _msg) if (!(_cond)) return error(CODE_VALIDATION_FAILURE, _msg)
#define validatesf(_cond, _msg, ...) if (!(_cond)) return error(CODE_VALIDATION_FAILURE, _msg, __VA_ARGS__)
#define validatec(_cond, _code) if (!(_cond)) return error(_code, "assert failed: "#_cond)
#define validatecs(_cond, _code, _msg) if (!(_cond)) return error(_code, _msg)
#define validatecsf(_cond, _code, _msg, ...) if (!(_cond)) return error(_code, _msg, __VA_ARGS__)
#define validate_alloc(_ptr) if (_ptr == NULL) return error(CODE_ALLOC_FAIL, "failed to allocate memory for "#_ptr)
#define validate_allocn(_ptr) if (_ptr == NULL) { error(CODE_ALLOC_FAIL, "failed to allocate memory for "#_ptr); return NULL; }
#define __validate(_cond) if (_cond) { _os_code = CODE_SUCCESS; } else { _os_code = CODE_VALIDATION_FAILURE; }
#define if_validate(_cond) __validate(_cond) if (_os_code >= CODE_SUCCESS)
#define if_not_validate(_cond) __validate(_cond) if (_os_code < CODE_SUCCESS)
#define __if_not_validate_seq_member(_cond) if_validate(_cond) { break; }
#define if_not_validate_seq(...) do { CALL_MACRO_FOR_EACH(__if_not_validate_seq_member, ##__VA_ARGS__) break; } while(0); if (_os_code < CODE_SUCCESS)
#define __if_validate_seq_member(_cond) if_not_validate(_cond) { break; }
#define if_validate_seq(...) do { CALL_MACRO_FOR_EACH(__if_validate_seq_member, ##__VA_ARGS__) break; } while(0); if (_os_code >= CODE_SUCCESS)
#define __validate_seq_member(_cond) validate(_cond);
#define validate_seq(...) do { CALL_MACRO_FOR_EACH(__validate_seq_member, ##__VA_ARGS__) } while(0)
#define __validate_one_member(_cond) if_validate(_cond) { break; }
#define validate_one(...) do { CALL_MACRO_FOR_EACH(__validate_one_member, ##__VA_ARGS__); return error(_os_code, "validate_one failed for all members."); } while(0)
#define if_validate_one(...) validate_one(__VA_ARGS__); if (_os_code >= CODE_SUCCESS)
#define __if_not_validate_one_member(_cond) if_not_validate(_cond) { break; }
#define if_not_validate_one(...) do { CALL_MACRO_FOR_EACH(__if_not_validate_one_member, ##__VA_ARGS__) break; } while(0); if (_os_code < CODE_SUCCESS)
#define __validate_one_not_null_member(_cond) if ((_cond) != NULL) { break; }
#define validate_one_not_null(...) do { CALL_MACRO_FOR_EACH(__validate_one_not_null_member, ##__VA_ARGS__); return error(_os_code, "validate_one_not_null failed for all members."); } while(0)
#define __validate_one_null_member(_cond) if ((_cond) == NULL) { break; }
#define validate_one_null(...) do { CALL_MACRO_FOR_EACH(__validate_one_null_member, ##__VA_ARGS__); return error(_os_code, "validate_one_null failed for all members."); } while(0)
#define __if_one_member(_cond) if_validate(_cond) { break; }
// if_one checks if at least one of the given conditions is true, and executes the following block if so.
#define if_one(...) do { CALL_MACRO_FOR_EACH(__if_one_member, ##__VA_ARGS__); } while(0); if (_os_code >= CODE_SUCCESS)
#define __if_none_member(_cond) if_not_validate(_cond) { break; }
// if_none checks if none of the given conditions are true, and executes the following block if so.
#define if_none(...) do { CALL_MACRO_FOR_EACH(__if_none_member, ##__VA_ARGS__); } while(0); if (_os_code < CODE_SUCCESS)
#define __if_all_member(_cond) if_not_validate(_cond) { break; }
// if_all checks if all of the given conditions are true, and executes the following block if so.
#define if_all(...) do { CALL_MACRO_FOR_EACH(__if_all_member, ##__VA_ARGS__); } while(0); if (_os_code >= CODE_SUCCESS)


// check macros work like validation macros, but return true/false instead of setting _os_code 
// and/or returning error codes so they can be used in conditional statements.
#define check(_cond) ((_cond) ? true : error(CODE_VALIDATION_FAILURE, "assert failed: "#_cond) == CODE_SUCCESS)
#define checks(_cond, _msg) ((_cond) ? true : error(CODE_VALIDATION_FAILURE, _msg) == CODE_SUCCESS)
#define checksf(_cond, _msg, ...) ((_cond) ? true : error(CODE_VALIDATION_FAILURE, _msg, __VA_ARGS__) == CODE_SUCCESS)
#define checkc(_cond, _code) ((_cond) ? true : error(_code, "assert failed: "#_cond) == CODE_SUCCESS)
#define checkcs(_cond, _code, _msg) ((_cond) ? true : error(_code, _msg) == CODE_SUCCESS)
#define checkcsf(_cond, _code, _msg, ...) ((_cond) ? true : error(_code, _msg, __VA_ARGS__) == CODE_SUCCESS)


#define has_all_flags(flags, mask) ((flags & (mask)) == (mask))
#define has_any_flags(flags, mask) ((flags & (mask)) > 0)
#define has_no_flags(flags, mask) ((flags & (mask)) == 0)
// TODO: has_flags default behavior is "has_any_flags", should we change this to be more explicit?
#define has_flags(flags, mask) has_any_flags(flags, mask)
// convenience macro for checking a single flag so it reads clearer whencalled, 
// it still uses the has_any_flags logic but is intended for single flags.
#define has_flag(flags, mask) has_any_flags(flags, mask)
#define set_flags(flags, mask, on) flags = (on) ? (flags | (mask)) : (flags & ~(mask))
#define toggle_flags(flags, mask) flags ^= (mask)
#define count_flags(flags) __builtin_popcount(flags)
#define clear_flags(flags, mask) set_flags(flags, mask, 0)





#ifdef DEBUG
#define DEBUG_NAME_LEN 32
#define DEBUG_NAME_FIELD debug_name
typedef char debug_name_t[DEBUG_NAME_LEN];
typedef char *debug_name_ref_t;
#define debug_name() debug_name_t DEBUG_NAME_FIELD;
#define debug_name_init_base(_base, _name) _base.DEBUG_NAME_FIELD = _name,
#define debug_name_init(_name) .DEBUG_NAME_FIELD = _name,
#define debug_name_init_empty() .DEBUG_NAME_FIELD = {0},
#define debug_name_setf(_obj, _name, ...) snprintf((_obj)->DEBUG_NAME_FIELD, DEBUG_NAME_LEN, _name, __VA_ARGS__)
#define debug_name_set(_obj, _name) strncpy((_obj)->DEBUG_NAME_FIELD, _name, DEBUG_NAME_LEN)
#define debug_name_get(_obj) ((_obj)->DEBUG_NAME_FIELD != NULL ? (_obj)->DEBUG_NAME_FIELD : "(noname)")
#define debug_name_clear(_obj) memset((_obj)->DEBUG_NAME_FIELD, 0, DEBUG_NAME_LEN)

#define debug_name_ref() debug_name_ref_t DEBUG_NAME_FIELD;
#define debug_name_ref_init(_ref) .DEBUG_NAME_FIELD = (_ref)->DEBUG_NAME_FIELD,
#define debug_name_ref_set(_obj, _ref) (_obj)->DEBUG_NAME_FIELD = (_ref)->DEBUG_NAME_FIELD
#define debug_name_ref_get(_obj) ((_obj)->DEBUG_NAME_FIELD != NULL ? (_obj)->DEBUG_NAME_FIELD : "(noname)")

#else // RELEASE
#define debug_name_init(_name) 
#define debug_name_init_empty() 
#define debug_name_init_base(_base, _name)
#define debug_name(_name) 
#define debug_name_setf(_obj, _name, ...) 
#define debug_name_set(_obj, _name) 
#define debug_name_get(_obj) "(noname)"
#define debug_name_ref() 
#define debug_name_ref_set(_obj, _ref) 
#define debug_name_ref_get(_obj) "(noname)"
#endif



#define __AND_HW_ARG(_cap) && CAPS_HW_##_cap
#define __AND_HAL_ARG(_cap) && CAPS_HAL_##_cap
#define __AND_OS_ARG(_cap) && CAPS_OS_##_cap
#define __OR_HW_ARG(_cap) || CAPS_HW_##_cap
#define __OR_HAL_ARG(_cap) || CAPS_HAL_##_cap
#define __OR_OS_ARG(_cap) || CAPS_OS_##_cap

#define __HAL_ARGS(_1, _2, _3, _4, _5, N, ...) N

// TODO: CAPS should no longer be necessary, HAL dependencies should already
// be set up in the caps config files
#define CAPS(_lib, _name) (CAPS_HAL_##_name && CAPS_OS_##_lib##_##_name)

#define HW_CAPS_AND(_cap1, ...) ( CAPS_HW_##_cap1 CALL_MACRO_FOR_EACH(__AND_HW_ARG, ##__VA_ARGS__))
#define HW_CAPS_OR(_cap1, ...) ( CAPS_HW_##_cap1 CALL_MACRO_FOR_EACH(__OR_HW_ARG, ##__VA_ARGS__))
#define HW_CAPS(_cap1) (CAPS_HW_##_cap1)
// #define HW_CAPS(_cap1, ...) (HW_CAPS_AND(_cap1, ##__VA_ARGS__))

#define HAL_CAPS_AND(_cap1, ...) ( CAPS_HAL_##_cap1 CALL_MACRO_FOR_EACH(__AND_HAL_ARG, ##__VA_ARGS__))
#define HAL_CAPS_OR(_cap1, ...) ( CAPS_HAL_##_cap1 CALL_MACRO_FOR_EACH(__OR_HAL_ARG, ##__VA_ARGS__))
#define HAL_CAPS(_cap1) (CAPS_HAL_##_cap1)
// #define HAL_CAPS(_cap1, ...) (HAL_CAPS_AND(_cap1, ##__VA_ARGS__))

#define OS_CAPS_AND(_cap1, ...) ( CAPS_OS_##_cap1 CALL_MACRO_FOR_EACH(__AND_OS_ARG, ##__VA_ARGS__))
#define OS_CAPS_OR(_cap1, ...) ( CAPS_OS_##_cap1 CALL_MACRO_FOR_EACH(__OR_OS_ARG, ##__VA_ARGS__))
#define OS_CAPS(_cap1) (CAPS_OS_##_cap1)
// #define OS_CAPS(_cap1, ...) (OS_CAPS_AND(_cap1, ##__VA_ARGS__))

#define SYS_CFG(_name) CFG_SYS_##_name
#define PORT_CFG(_name) CFG_PORT_##_name
#define USR_CFG(_name) CFG_USR_##_name
#define MOD_CFG(_name) CFG_MOD_##_name

// #define CFG(_name) ((CFG_ ## _name) || USR_CFG(_name) || MOD_CFG(_name) || PORT_CFG(_name) || SYS_CFG(_name))
#define CFG(_name) (CFG_ ## _name)
#define CFGD(_name, _default) ((CFG_ ## _name) || USR_CFG(_name) || MOD_CFG(_name) || PORT_CFG(_name) || SYS_CFG(_name) || _default)



// TODO: settle on a simple consistent naming scheme for these macros
// that isn't likely to collide or conflict with other libraries or user code.
// maybe something like _OR_() or AORB() (a or b) or VALUE

#define __AND_NOT_ARG(_value) && !(_value)
#define __AND_ARG(_value) && (_value)
#define __OR_ARG(_value) || (_value)
#define __OR_NOT_ARG(_value) || !(_value)

// returns the first value if it's not null, otherwise returns the second value as a default.
#define _OR_(_value, _default) ((_value) ? (_value) : (_default))
#define SET_IF_NULL(_value, _default) do { if ((_value) == NULL) { (_value) = (_default); } } while(0)
// returns the first value if it's not null, otherwise returns the second value as a default.
#define VAL_OR_DEF(_value, _default) ((_value) ? (_value) : (_default))
// returns A if it's not null, otherwise returns B.
#define AORB(_a, _b) ((_a) ? (_a) : (_b))

#define try_fail_seq(...) do { CALL_MACRO_FOR_EACH(__try_fail_seq_member, ##__VA_ARGS__) } while(0)

#define __FIRST_HELPER(a1, ...) (a1) __VA_OPT__(? (a1) : __FIRST_AGAIN PARENS (__VA_ARGS__))
#define __FIRST_AGAIN() __FIRST_HELPER
#define _FIRST_(...) (EXPAND(__FIRST_HELPER(__VA_ARGS__)))

#define _ANY_(_value1, ...) ((_value1) CALL_MACRO_FOR_EACH(__OR_ARG, ##__VA_ARGS__))
#define _ALL_(_value1, ...) ((_value1) CALL_MACRO_FOR_EACH(__AND_ARG, ##__VA_ARGS__))
#define _NONE_(_value1, ...) ((_value1) CALL_MACRO_FOR_EACH(__AND_NOT_ARG, ##__VA_ARGS__))



#ifndef DEBUG
#ifndef likely
#define likely(x)      __builtin_expect(!!(x), 1)
#endif
#ifndef unlikely
#define unlikely(x)    __builtin_expect(!!(x), 0)
#endif
#else
#ifndef likely
#define likely(x)      (x)
#endif
#ifndef unlikely
#define unlikely(x)    (x)
#endif
#endif


#define TASK_PRIORITY_MAX 0
#define TASK_PRIORITY_MIN 255
#define TASK_PRIORITY_DEFAULT 128

typedef void(*startup_task_handler_t)(void *args);

extern void add_startup_task(startup_task_handler_t task_handler, priority_t priority, char *name, void *args);

#define INITIALIZER __attribute__((constructor)) static

#define STARTUP_TASK(_task, _pri, _args) \
INITIALIZER void __add_startup_task_##_task() { \
    add_startup_task(_task, _pri, #_task, _args); \
}

// TODO: name these macro types consistently 
// (.i.e. all in CAPS, or all as __attributes__, or...)
#define __is_initialized__(_name) \
    __##_name##is_initialized

#define __initializer__(_name, _action) \
static bool __##_name##is_initialized = false; \
INITIALIZER void __initialize_##_name() { \
    if (__is_initialized__(_name)) return; \
    __##_name##is_initialized = true; \
    _action \
}

#define __decl_initializer__(_name) \
void __initialize_##_name()

#define __initialize__(_name) \
    __initialize_##_name()


#ifndef WEAK
#define WEAK __attribute__((weak))
#endif

