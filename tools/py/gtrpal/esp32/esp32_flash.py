from sys import stdin
from gtrpal.esp32.__init__ import *
from gtrpal.utils.ls import PathNode, path
from gtrpal.utils.log import error, log
from gtrpal.cmd import *
from gtrpal.utils.proc import run_proc
import os
from subprocess import Popen, PIPE, STDOUT

flash_args = GTRPAL_BUILD_DIR["flash_args"]
esptool = IDF_PYTHON_BIN_PATH["esptool.py"]
port = os.environ.get("ESP32_PORT")

if not port:
    if GTRPAL_PRESET == "t3":
        port = "/dev/ttyACM1"
    else:
        throw(f"PORT not defined and no default port for this preset: {GTRPAL_PRESET}")

if not flash_args.exists:
    throw(f"flash_args file not found at {flash_args.absolute}")
    


def __run_cmd(cmd, cwd = None, throw_on_error = True):
    log(f"running command: {cmd}")
    
    with Popen(cmd, cwd=cwd if cwd else GTRPAL_BUILD_DIR.absolute, 
                stdout=PIPE, stderr=STDOUT) as proc:
        output = proc.stdout.readlines()
        for line in output:
            log(line.decode("utf-8").strip())
            
        returncode = proc.wait()
        
        if throw_on_error:
            if returncode != 0:
                throw(f"command exited with code: {returncode}")
            else:
                log(f"command exited normally")
        
        return returncode
        

@click.command(cls=GtrpalCommand, help="flashes the esp32 bootloader")
def flash_esp32():
    log("creating image file")
    
    cmd = [IDF_PYTHON_BIN_PATH["python"].absolute, esptool.absolute, "make_image", GTRPAL_BUILD_DIR["gtrpal.bin"].absolute]
    proc = run_proc(cmd, cwd=GTRPAL_BUILD_DIR)
    
    # __run_cmd(cmd)

    
    log("flashing esp32 bootloader...")

    cmd = [IDF_PYTHON_BIN_PATH["python"].absolute, esptool.absolute, f"-p", port, "write_flash"]
    
    # flash_args line 0 is a list of obsolete params that are no longer needed:
    # https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html#setting-flash-mode-and-size
    #   "Since esptool v2.0, these options are not often needed as the default is to 
    #   keep the flash mode and size from the .bin image file"
    args = flatten(list(map(lambda v: v.split(" "), flash_args.read_lines(strip_newlines=True)[1:])))
    
    cmd.extend(args)

    log(f"running flash command: {cmd}")

    proc = run_proc(cmd, cwd=GTRPAL_BUILD_DIR)
    if __run_cmd(cmd) == 0:
        log("flash complete")
    else:
        error("flash failed")
    
    return 0
            



# if __name__ == "__main__":
#     run_tool(flash_esp32, LOG_DUMP_FILE, ERR_DUMP_FILE)