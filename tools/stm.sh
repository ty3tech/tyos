
cd ./build/src
arm-none-eabi-objcopy -O binary gtrpal_menu.elf gtrpal_menu.bin
st-flash write gtrpal_menu.bin 0x8000000
cd ../..

# reset=23
# boot=24

# reset.low = active
# boot.high = active

# -24,23,:24,-23,


# echo "resetting gpio"
# gpio -g mode 24 output
# sleep .1
# gpio -g write 24 0
# sleep .1
# gpio -g mode 23 output
# sleep .1
# gpio -g write 23 1
# sleep 1

# echo "writing boot sequence"
# gpio -g write 23 0
# sleep 1
# gpio -g write 24 1
# sleep 1
# gpio -g write 23 1
# sleep 1

# echo "sending init cmd"
# echo -ne \x7f > /dev/serial0
# sleep 1

# # echo "sending get"
# # echo -ne \x00 > /dev/serial0
# # sleep 1
# # echo -ne \x01 > /dev/serial0
# # sleep 1


# # echo "waiting for ack..."
# # cat -A /dev/serial0

# # sleep 1


# echo "flashing"
# stm32flash /dev/serial0

# echo "resetting boot"
# sleep .1
# gpio -g write 24 0
# sleep .1
# gpio -g write 23 1
# sleep .1

# echo "finished"
