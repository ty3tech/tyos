from __init__ import *
from subprocess import Popen, PIPE, STDOUT
from py.utils.proc import run_cmd


size_file = GTRPAL_DIR[f"build/{GTRPAL_PRESET}/src/os/size.txt"]
port = parse_arg("port")
if not port:
    port = "esp32"

h1("POST_BUILD.py STARTING")


def update_mem_usage():
    if not size_file.exists:
        error(f"size file not found at {size_file.absolute}", print_stack=False)
        return
    
    columns = ["text", "data", "bss", "dec", "hex", "name"]
    i = 0
    totals = list(where(size_file.read_lines()[-1].replace("\n", "").split("\t"), lambda s: s != ""))
    for total in totals:
        log(f"{columns[i]}:\t{total}")
        i += 1
        
    new_mem = int(totals[2])

    mem_c = GTRPAL_DIR["src/os/core/mem.c"]

    text = mem_c.read_all()

    DEFINE_TEXT = "#define __STATIC_MEM_ALLOCD "
    start = text.find(DEFINE_TEXT) + len(DEFINE_TEXT)
    end = text.find("\n", start)

    if start < 1 or end < start:
        error(f"failed to find end of __STATIC_MEM_ALLOCD starting at {start}")
        exit(1) 
    else:
        prev_mem = int(text[start:end])
        diff_mem = new_mem - prev_mem

        h1("MEM UPDATE")
        log("prev_mem: " + str(prev_mem))
        log(f"new_mem: {new_mem}")
        log(f"diff: {('+' if diff_mem > 0 else '')}{str(diff_mem)}")



        new_text = text[:start] + str(new_mem) + text[end:]

        __bak = GTRPAL_DIR["data/__bak/__mem.c.bak"]
        info(f"backing up mem.c to {__bak.absolute}")
        __bak.write(text)
        info(f"updating mem.c at {mem_c.absolute}")

        mem_c.write(new_text)

        h1("mem.c UPDATED")
        # log(new_text)


def port_post_build():
    port_cfg_file = GTRPAL_PY_DIR[f"{port}/{port}_post_build.py"]
    if port_cfg_file.exists:
        log(f"running post build script for port: {port}")
        # Popen(["python3", port_cfg_file.absolute], stdout=PIPE, stderr=STDOUT).wait()
        run_cmd(["python3", "-Xfrozen_modules=off", port_cfg_file.absolute, f"port={port}"])



if __name__ == "__main__":
    run_tool([update_mem_usage, port_post_build])


h1("POST_BUILD.py FINISHED")

