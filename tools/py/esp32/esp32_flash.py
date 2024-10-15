from sys import stdin
from py.esp32.__init__ import *
from py.utils.ls import PathNode, path
from py.utils.log import error, log
import os
from subprocess import Popen, PIPE, STDOUT

build_dir = GTRPAL_DIR["build"]
flash_args = build_dir["flash_args"]
esptool = IDF_PYTHON_BIN_DIR["esptool.py"]
port = os.environ.get("ESP32_PORT")

if not port:
    if GTRPAL_PRESET == "t3":
        port = "/dev/ttyACM1"
    else:
        throw(f"PORT not defined and no default port for this preset: {GTRPAL_PRESET}")

if not flash_args.exists:
    throw(f"flash_args file not found at {flash_args.absolute}")
    


def run_cmd(cmd, cwd = None, throw_on_error = True):
    log(f"running command: {cmd}")
    
    with Popen(cmd, cwd=cwd if cwd else build_dir.absolute, 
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
        


def flash_esp32():
    log("creating image file")
    
    cmd = ["python3", esptool.absolute, "make_image", build_dir["gtrpal.bin"].absolute]
    run_cmd(cmd)

    
    log("flashing esp32 bootloader...")

    cmd = ["python3", IDF_PYTHON_BIN_DIR["esptool.py"].absolute, 
        f"-p", port, "write_flash"]
    
    # flash_args line 0 is a list of obsolete params that are no longer needed:
    # https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html#setting-flash-mode-and-size
    #   "Since esptool v2.0, these options are not often needed as the default is to 
    #   keep the flash mode and size from the .bin image file"
    args = flatten(list(map(lambda v: v.split(" "), flash_args.read_lines(strip_newlines=True)[1:])))
    
    cmd.extend(args)

    log(f"running flash command: {cmd}")

    with Popen(cmd, cwd=build_dir.absolute, 
                stdout=PIPE, stderr=STDOUT) as proc:
        output = proc.stdout.readlines()
        for line in output:
            log(line.decode("utf-8").strip())
            
        returncode = proc.wait()
        
        if returncode != 0:
            throw(f"esptool exited with code: {returncode}")
        else:
            log(f"esptool exited normally")
            log("flash complete")
            



if __name__ == "__main__":
    app_run(flash_esp32, LOG_DUMP_FILE, ERR_DUMP_FILE)