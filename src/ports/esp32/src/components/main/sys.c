#include "t3/esp32/sys.h"
#include "t3/esp32/net.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/projdefs.h"
#include "esp_task_wdt.h"


int hal_sys_translate_os_code(code_t os_code) {
    switch (os_code) {
        case CODE_SUCCESS:
            return ESP_OK;
        case CODE_OUT_OF_MEMORY:
            return ESP_ERR_NO_MEM;
        case CODE_TIMEOUT:
            return ESP_ERR_TIMEOUT;
        default:
            return ESP_FAIL;
    }
}

const char_t *hal_code_to_string(int native_code) {
    return esp_err_to_name((esp_err_t)native_code);
}

code_t hal_sys_translate_native_code(int native_code) {
    // src/ports/esp32/sdk/components/freertos/FreeRTOS-Kernel/include/freertos/projdefs.h

    // #define pdFALSE                                  ( ( BaseType_t ) 0 )
    // #define pdTRUE                                   ( ( BaseType_t ) 1 )

    // #define pdPASS                                   ( pdTRUE )
    // #define pdFAIL                                   ( pdFALSE )
    // #define errQUEUE_EMPTY                           ( ( BaseType_t ) 0 )
    // #define errQUEUE_FULL                            ( ( BaseType_t ) 0 )

    // /* FreeRTOS error definitions. */
    // #define errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY    ( -1 )
    // #define errQUEUE_BLOCKED                         ( -4 )
    // #define errQUEUE_YIELD                           ( -5 )

    // /* Macros used for basic data corruption checks. */
    // #ifndef configUSE_LIST_DATA_INTEGRITY_CHECK_BYTES
    //     #define configUSE_LIST_DATA_INTEGRITY_CHECK_BYTES    0
    // #endif

    // #if ( configUSE_16_BIT_TICKS == 1 )
    //     #define pdINTEGRITY_CHECK_VALUE    0x5a5a
    // #else
    //     #define pdINTEGRITY_CHECK_VALUE    0x5a5a5a5aUL
    // #endif

    // /* The following errno values are used by FreeRTOS+ components, not FreeRTOS
    // * itself. */
    // #define pdFREERTOS_ERRNO_NONE             0   /* No errors */
    // #define pdFREERTOS_ERRNO_ENOENT           2   /* No such file or directory */
    // #define pdFREERTOS_ERRNO_EINTR            4   /* Interrupted system call */
    // #define pdFREERTOS_ERRNO_EIO              5   /* I/O error */
    // #define pdFREERTOS_ERRNO_ENXIO            6   /* No such device or address */
    // #define pdFREERTOS_ERRNO_EBADF            9   /* Bad file number */
    // #define pdFREERTOS_ERRNO_EAGAIN           11  /* No more processes */
    // #define pdFREERTOS_ERRNO_EWOULDBLOCK      11  /* Operation would block */
    // #define pdFREERTOS_ERRNO_ENOMEM           12  /* Not enough memory */
    // #define pdFREERTOS_ERRNO_EACCES           13  /* Permission denied */
    // #define pdFREERTOS_ERRNO_EFAULT           14  /* Bad address */
    // #define pdFREERTOS_ERRNO_EBUSY            16  /* Mount device busy */
    // #define pdFREERTOS_ERRNO_EEXIST           17  /* File exists */
    // #define pdFREERTOS_ERRNO_EXDEV            18  /* Cross-device link */
    // #define pdFREERTOS_ERRNO_ENODEV           19  /* No such device */
    // #define pdFREERTOS_ERRNO_ENOTDIR          20  /* Not a directory */
    // #define pdFREERTOS_ERRNO_EISDIR           21  /* Is a directory */
    // #define pdFREERTOS_ERRNO_EINVAL           22  /* Invalid argument */
    // #define pdFREERTOS_ERRNO_ENOSPC           28  /* No space left on device */
    // #define pdFREERTOS_ERRNO_ESPIPE           29  /* Illegal seek */
    // #define pdFREERTOS_ERRNO_EROFS            30  /* Read only file system */
    // #define pdFREERTOS_ERRNO_EUNATCH          42  /* Protocol driver not attached */
    // #define pdFREERTOS_ERRNO_EBADE            50  /* Invalid exchange */
    // #define pdFREERTOS_ERRNO_EFTYPE           79  /* Inappropriate file type or format */
    // #define pdFREERTOS_ERRNO_ENMFILE          89  /* No more files */
    // #define pdFREERTOS_ERRNO_ENOTEMPTY        90  /* Directory not empty */
    // #define pdFREERTOS_ERRNO_ENAMETOOLONG     91  /* File or path name too long */
    // #define pdFREERTOS_ERRNO_EOPNOTSUPP       95  /* Operation not supported on transport endpoint */
    // #define pdFREERTOS_ERRNO_ENOBUFS          105 /* No buffer space available */
    // #define pdFREERTOS_ERRNO_ENOPROTOOPT      109 /* Protocol not available */
    // #define pdFREERTOS_ERRNO_EADDRINUSE       112 /* Address already in use */
    // #define pdFREERTOS_ERRNO_ETIMEDOUT        116 /* Connection timed out */
    // #define pdFREERTOS_ERRNO_EINPROGRESS      119 /* Connection already in progress */
    // #define pdFREERTOS_ERRNO_EALREADY         120 /* Socket already connected */
    // #define pdFREERTOS_ERRNO_EADDRNOTAVAIL    125 /* Address not available */
    // #define pdFREERTOS_ERRNO_EISCONN          127 /* Socket is already connected */
    // #define pdFREERTOS_ERRNO_ENOTCONN         128 /* Socket is not connected */
    // #define pdFREERTOS_ERRNO_ENOMEDIUM        135 /* No medium inserted */
    // #define pdFREERTOS_ERRNO_EILSEQ           138 /* An invalid UTF-16 sequence was encountered. */
    // #define pdFREERTOS_ERRNO_ECANCELED        140 /* Operation canceled. */ 
    


    // src/ports/esp32/sdk/components/esp_common/include/esp_err.h
    // #define ESP_OK          0       /*!< esp_err_t value indicating success (no error) */
    // #define ESP_FAIL        -1      /*!< Generic esp_err_t code indicating failure */

    // #define ESP_ERR_NO_MEM              0x101   /*!< Out of memory */
    // #define ESP_ERR_INVALID_ARG         0x102   /*!< Invalid argument */
    // #define ESP_ERR_INVALID_STATE       0x103   /*!< Invalid state */
    // #define ESP_ERR_INVALID_SIZE        0x104   /*!< Invalid size */
    // #define ESP_ERR_NOT_FOUND           0x105   /*!< Requested resource not found */
    // #define ESP_ERR_NOT_SUPPORTED       0x106   /*!< Operation or feature not supported */
    // #define ESP_ERR_TIMEOUT             0x107   /*!< Operation timed out */
    // #define ESP_ERR_INVALID_RESPONSE    0x108   /*!< Received response was invalid */
    // #define ESP_ERR_INVALID_CRC         0x109   /*!< CRC or checksum was invalid */
    // #define ESP_ERR_INVALID_VERSION     0x10A   /*!< Version was invalid */
    // #define ESP_ERR_INVALID_MAC         0x10B   /*!< MAC address was invalid */
    // #define ESP_ERR_NOT_FINISHED        0x10C   /*!< Operation has not fully completed */
    // #define ESP_ERR_NOT_ALLOWED         0x10D   /*!< Operation is not allowed */

    // #define ESP_ERR_WIFI_BASE           0x3000  /*!< Starting number of WiFi error codes */
    // #define ESP_ERR_MESH_BASE           0x4000  /*!< Starting number of MESH error codes */
    // #define ESP_ERR_FLASH_BASE          0x6000  /*!< Starting number of flash error codes */
    // #define ESP_ERR_HW_CRYPTO_BASE      0xc000  /*!< Starting number of HW cryptography module error codes */
    // #define ESP_ERR_MEMPROT_BASE        0xd000  /*!< Starting number of Memory Protection API error codes */

    // ESP_ERROR_CHECK()
    // _esp_error_check_failed


    switch (native_code) {
        case ESP_OK || pdFREERTOS_ERRNO_NONE:
            return CODE_SUCCESS;
        case ESP_ERR_NO_MEM:
        case pdFREERTOS_ERRNO_ENOMEM:
            return CODE_OUT_OF_MEMORY;
        case ESP_ERR_TIMEOUT:
        case pdFREERTOS_ERRNO_ETIMEDOUT:
            return CODE_TIMEOUT;
        default:
            return CODE_ERROR;
    }
}

// void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName ) {
//     error(CODE_STACK_OVERFLOW, "stack overflow in task %s", pcTaskName);
// }

void __reset_idle_wdt(void) {
    hal_try(esp_task_wdt_reset());
}

static void __esp_on_system_shutdown() {

}

code_t hal_sys_init() {
    esp_register_shutdown_handler(__esp_on_system_shutdown);
    nvs_flash_init();
    
    try_raise(esp_event_loop_create_default());

    hal_sys_idle_register(__reset_idle_wdt);
    
#if OS_CAPS(NET_WIFI_CLIENT)
    try_raise(t3_esp32_init_networking());
#endif
    // TODO: startup, init periphs, clocks, etc.
    return CODE_SUCCESS;
}

code_t hal_sys_update() {
    // return hal_try(esp_task_wdt_reset());

    return CODE_SUCCESS;
}

code_t hal_set_exception_handler(sys_exception_t exception, sys_handler_t handler) {
    // TODO: any IRQ exception handlers to set?
    return CODE_UNHANDLED;
}



code_t hal_sys_deinit() {
    // TODO: shutdown
    t3_esp32_dispose_networking();
    return CODE_SUCCESS;
}

void hal_sys_print_info() {
    /* Print chip information */
    esp_chip_info_t chip_info;
    uint32_t flash_size;
    esp_chip_info(&chip_info);
    printf("This is %s chip with %d CPU core(s), %s%s%s%s, ",
        CONFIG_IDF_TARGET,
        chip_info.cores,
        (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi/" : "",
        (chip_info.features & CHIP_FEATURE_BT) ? "BT" : "",
        (chip_info.features & CHIP_FEATURE_BLE) ? "BLE" : "",
        (chip_info.features & CHIP_FEATURE_IEEE802154) ? ", 802.15.4 (Zigbee/Thread)" : "");

    unsigned major_rev = chip_info.revision / 100;
    unsigned minor_rev = chip_info.revision % 100;
    printf("silicon revision v%d.%d, ", major_rev, minor_rev);
    if(esp_flash_get_size(NULL, &flash_size) != ESP_OK) {
        printf("Get flash size failed");
        return;
    }

    printf("%" PRIu32 "MB %s flash\n", flash_size / (uint32_t)(1024 * 1024),
        (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");

    printf("Minimum free heap size: %" PRIu32 " bytes\n", esp_get_minimum_free_heap_size());

}

void hal_sys_panic() {
    abort();
}
