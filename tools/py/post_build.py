from __init__ import *
from utils.linq import *


size_file = GTRPAL_DIR[f"build/{GTRPAL_PRESET}/src/os/size.txt"]

h1("POST_BUILD.py STARTING")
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


log("creating config.h template from config_build.h")
template_file = GTRPAL_DIR["data/templates/config.h"]
build_cfg_file = GTRPAL_DIR["src/common/inc/config_build.h"]
template_file.write(build_cfg_file.read_all())

h1("POST_BUILD.py FINISHED")
