#!/usr/bin/bash

begin_cmd

minicom -b 115200 -w -o -D /dev/$COMM_PORT

end_cmd