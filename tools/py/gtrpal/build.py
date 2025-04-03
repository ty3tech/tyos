from gtrpal.__init__ import *
import click
from gtrpal.port import run_port_command
from gtrpal.cmd import *


def copy_headers(inc_dirs: list[str]):
    begin_section("COPY_HEADERS")
    for inc_dir in inc_dirs:
        inc_path = path(inc_dir, root_dir=GTRPAL_DIR)
        
        if not inc_path.exists:
            error(f"include directory not found: {inc_path.absolute}")
            continue
        else:
            verbose(f"copying inc dir: {inc_path}")
            for child, depth in inc_path.walk(include=[".h"]):
                if child.is_file and child.ext == ".h":
                    dest = path(GTRPAL_DIR["build/gtrpal/inc"], child.relative_to(inc_path))
                    verbose(f"copying {child} to {dest}")
                    child.copy_to(dest, overwrite=True)
                else:
                    error(f"got invalid walk node: {child}")
    end_section("COPY_HEADERS")


def __update_mem_usage(text, define_text, new_size):
    start = text.find(define_text) + len(define_text)
    end = text.find("\n", start)

    if start < 1 or end < start:
        error(f"failed to find end of {define_text} starting at {start}")
    else:
        prev_mem = int(text[start:end])
        diff_mem = new_size - prev_mem

        h1(f"MEM UPDATE ({define_text})")
        log("prev_mem: " + str(prev_mem))
        log(f"new_mem: {new_size}")
        log(f"diff: {('+' if diff_mem > 0 else '')}{str(diff_mem)}")

        new_text = text[:start] + str(new_size) + text[end:]

        return new_text
    
        
def update_mem_usage():
    log("UPDATING MEM USAGE")
    
    size_file = GTRPAL_BUILD_DIR.find_file("size.txt", find_multi=False, recursive=True)
    # size_file = GTRPAL_BUILD_DIR[f"{GTRPAL_PRESET}/src/os/size.txt"]

    # if not size_file.exists:
    #     error(f"size file not found at {size_file.absolute}")
    #     return
    
    if not size_file or not size_file.exists:
        error(f"size file not found in {GTRPAL_BUILD_DIR.absolute}")
        return
    
    columns = ["text", "data", "bss", "dec", "hex", "filename"]
    i = 0
    totals = list(where(size_file.read_lines()[-1].replace("\n", "").split("\t"), lambda s: s != ""))
    for total in totals:
        log(f"{columns[i]}:\t{total}")
        i += 1
        
    # https://mcuoneclipse.com/2013/04/14/text-data-and-bss-code-and-data-size-explained/
    # .text is what ends up in flash
    text_size = int(totals[0])
    # .data is pre-initialized data stored in RAM
    data_size = int(totals[1])
    # .bss is uninitialized data stored in RAM
    bss_size = int(totals[2])
    # .dec is the total size of the program, .text + .data + .bss
    dec_size = int(totals[3])
    
    static_ram_size = data_size + bss_size
    static_flash_size = text_size

    mem_c = GTRPAL_DIR["src/os/core/mem.c"]

    text = mem_c.read_all()

    text = __update_mem_usage(text, "#define __STATIC_MEM_ALLOCD ", static_ram_size)
    text = __update_mem_usage(text, "#define __STATIC_FLASH_ALLOCD ", static_flash_size)
    
    __bak = GTRPAL_DIR["data/__bak/__mem.c.bak"]
    info(f"backing up mem.c to {__bak.absolute}")
    __bak.write(text)
    info(f"updating mem.c at {mem_c.absolute}")

    mem_c.write(text)

    h1("mem.c UPDATED")

    # DEFINE_TEXT = "#define __STATIC_MEM_ALLOCD "
    # start = text.find(DEFINE_TEXT) + len(DEFINE_TEXT)
    # end = text.find("\n", start)

    # if start < 1 or end < start:
    #     error(f"failed to find end of __STATIC_MEM_ALLOCD starting at {start}")
    # else:
    #     prev_mem = int(text[start:end])
    #     diff_mem = static_ram_size - prev_mem

    #     h1("MEM UPDATE")
    #     log("prev_mem: " + str(prev_mem))
    #     log(f"new_mem: {static_ram_size}")
    #     log(f"diff: {('+' if diff_mem > 0 else '')}{str(diff_mem)}")

    #     new_text = text[:start] + str(static_ram_size) + text[end:]

    #     __bak = GTRPAL_DIR["data/__bak/__mem.c.bak"]
    #     info(f"backing up mem.c to {__bak.absolute}")
    #     __bak.write(text)
    #     info(f"updating mem.c at {mem_c.absolute}")

    #     mem_c.write(new_text)

    #     h1("mem.c UPDATED")
        # log(new_text)







@click.command(cls=GtrpalCommand)
@click.option("--inc_dirs", required=False, help="comma-separated list of include directories")
@click.option("--port", required=True, help="port to include in config_ext")
@click.pass_context
def pre_build(ctx: click.Context, inc_dirs: str | None, port: str):
    if inc_dirs:
        copy_headers(parse_list_arg(inc_dirs))
    run_port_command(port, ctx)
    # h1("PRE_BUILD.py FINISHED")


@click.command(cls=GtrpalCommand)
@click.option("--port", required=True, help="port to include in config_ext")
@click.pass_context
def post_build(ctx: click.Context, port: str):
    # h1("POST_BUILD.py STARTING")
    
    update_mem_usage()
    run_port_command(port, ctx)
    
    # h1("POST_BUILD.py FINISHED")
    

if __name__ == "__main__":
    # inc_dirs = "/home/tye/src/gtrpal/src/common/inc,/home/tye/src/gtrpal/src/lib/kissfft/inc,/home/tye/src/gtrpal/src/lib/pocketfft/inc,/home/tye/src/gtrpal/src/lib/shared/fft/inc,/home/tye/src/gtrpal/src/lib/spectrum/inc,/home/tye/src/gtrpal/src/os/hal/inc,/home/tye/src/gtrpal/src/os/core/inc,/home/tye/src/gtrpal/src/os/io/inc,/home/tye/src/gtrpal/src/os/gui/inc,/home/tye/src/gtrpal/src/os/ic/inc,/home/tye/src/gtrpal/src/os/audio/inc,/home/tye/src/gtrpal/src/os/sys/inc,/home/tye/src/gtrpal/src/os/net/inc,/home/tye/src/gtrpal/config/env/t3,/home/tye/src/gtrpal/src/modules/tests/blink/inc"
    # run_cmd("pre_build", args=["--inc_dirs", inc_dirs, "--port", "esp32"])
    update_mem_usage()

