
#if __RP2040__


// TODO: implement lower level systick?

// code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval) {
//     time_base_t interval_ms = time_convert(interval, TIME_PREC_TICKS, TIME_PREC_MS);
//     if (interval_ms < 1) {
//         error(CODE_INVALID_ARGS, "systick interval too low, must be at least 1ms");
//         interval_ms = 1;
//     }
//     if (interval_ms > 1000) {
//         error(CODE_INVALID_ARGS, "systick interval too high, must be at most 1000ms");
//         interval_ms = 1000;
//     }

//     uint32_t rvr_value = (uint32_t)(interval_ms * 125000) - 1;
//     if (rvr_value > 0x00FFFFFF) {
//         error(CODE_INVALID_ARGS, "systick interval too high, rvr value %lu exceeds max of 0x00FFFFFF", rvr_value);
//         rvr_value = 0x00FFFFFF;
//     }

//     systick_hw->csr = 0; 	    //Disable 
// 	systick_hw->rvr = rvr_value; //Standard System clock (125Mhz)/ (rvr value + 1) = 1ms 
// 	systick_hw->cvr = 0;        //clear the count to force initial reload
//     systick_hw->csr = 0x7;      //Enable Systic, Enable Exceptions	

//     // systick_hw->csr = 0x5;
//     // systick_hw->rvr = 0x00FFFFFF; // TODO: calculate interval value
//     // hw_set_bits(&systick_hw->csr, 0x5);
//     // hw_set_bits(&systick_hw->rvr, M0PLUS_SYST_CALIB_TENMS_BITS);
//     // hw_set_bits(&systick_hw->csr, M0PLUS_SYST_CSR_CLKSOURCE_BITS | M0PLUS_SYST_CSR_ENABLE_BITS | M0PLUS_SYST_CSR_TICKINT_BITS);
//     // TODO: calculate interval value
//     // hw_set_bits(&systick_hw->rvr, M0PLUS_SYST_CALIB_TENMS_BITS);

//     hal_set_exception_handler(SYS_EXCEPTION_SYSTICK, systick_handler);
//     return CODE_SUCCESS;
// }

#else
#error "rp2040_sys.c is only for RP2040 chipset"
#endif