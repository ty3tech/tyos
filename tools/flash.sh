# openocd -f interface/raspberrypi-swd.cfg -f target/rp2040.cfg -c "program gtr_pal.elf verify reset exit"

cd build/src
# /usr/bin/avrdude -v -v -p atmega324p -c avrispmkII -C /etc/avrdude.conf

/usr/bin/avrdude -v -v -p atmega324p -c avrispmkII -C /etc/avrdude.conf -Uflash:w:/home/tye/src/gtrpal_menu/build/src/gtrpal_menu-atmega324p.elf:e