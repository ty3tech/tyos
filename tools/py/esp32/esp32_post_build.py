from sys import stdin
from py.esp32.__init__ import *
# from py.utils.ls import PathNode, path
# from py.utils.log import error, log
# import os
from subprocess import Popen, PIPE, STDOUT
from py.utils.app import run_tool
from py.utils.proc import Cmd, run_cmd
from py.utils.log import log, error



def move_binaries():
    if parse_arg("port") == "esp32":
        log("moving esp32 binaries")
        elf_file = GTRPAL_BUILD_DIR["src/ports/esp32/src/gtrpal.elf"]
        if elf_file.exists:
            elf_file.copy_to(GTRPAL_BUILD_DIR, overwrite=True)
        else:
            error(f"elf file not found at {elf_file.absolute}")
        
        
def esp32_post_build():
    move_binaries()


if __name__ == "__main__":
    run_tool([move_binaries])