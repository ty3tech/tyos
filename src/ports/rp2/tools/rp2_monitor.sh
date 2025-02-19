#!/usr/bin/bash

begin_cmd

verbose "Starting RP2 Monitor using minicom, port $COMM_PORT..."
minicom -b 115200 -w -o -D "$COMM_PORT"

end_cmd