openocd -c "gdb_port 50000" -c "tcl_port 50001" -c "telnet_port 50002" -s /home/tye/src/openocd/tcl -f /home/tye/.vscode-server/extensions/marus25.cortex-debug-1.12.1/support/openocd-helpers.tcl -f /home/tye/src/gtrpal_menu/t3/config/stm32/stm32f103c8_debug.cfg -c CDLiveWatchSetup

target extended-remote localhost:50000
file /home/tye/src/gtrpal_menu/t3/build/stm32/src/os/sys/gtrpal.elf
break HardFault_Handler
load

monitor reset halt

c