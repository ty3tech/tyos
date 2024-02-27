cd ~/src/t3/build/src/gtr_pal
make
openocd -f interface/raspberrypi-swd.cfg -f target/rp2040.cfg -c "program gtr_pal.elf verify reset exit"
