from gtrpal.__init__ import *
import click
from gtrpal.port import run_port_command
from gtrpal.cmd import *



class MemRegionUsage:
    def __init__(self, name: str, used: int, size: int, pct_used: float):
        self.name = name
        self.used = used
        self.size = size
        self.pct_used = pct_used

    def __str__(self):
        return f"{self.name}: {self.used}/{self.size} ({self.pct_used}%)"


def copy_headers(inc_dirs: list[str]):
    begin_section("COPY_HEADERS")
    for inc_dir in inc_dirs:
        inc_path = path(inc_dir, root_dir=GTRPAL_DIR)
        
        if not inc_path.exists:
            error(f"include directory not found: {inc_path.absolute}")
            continue
        else:
            verbose(f"copying inc dir: {inc_path}")
            for child, _ in inc_path.walk(include=[".h"]):
                if child.is_file and child.ext == ".h":
                    dest = path(GTRPAL_BUILD_DIR["gtrpal/inc"], child.relative_to(inc_path))
                    verbose(f"copying {child} to {dest}")
                    child.copy_to(dest, overwrite=True)
                else:
                    error(f"got invalid walk node: {child}")
    end_section("COPY_HEADERS")


def __update_mem_usage(text, define_text, new_size):
    start = text.find(define_text) + len(define_text)
    end = text.find(";", start)
    # end = text.find("\n", start)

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

        return new_text, diff_mem
    
        
def update_mem_usage(static_ram_size: int = 0, static_flash_size: int = 0):
    log("UPDATING MEM USAGE")
    
    mem_c = GTRPAL_DIR["src/os/core/mem.c"]

    text = mem_c.read_all()

    text, mem_diff = __update_mem_usage(text, "static const size_t __STATIC_MEM_ALLOCD = ", static_ram_size)
    text, flash_diff = __update_mem_usage(text, "static const size_t __STATIC_FLASH_ALLOCD = ", static_flash_size)
    # text = __update_mem_usage(text, "#define __STATIC_MEM_ALLOCD ", static_ram_size)
    # text = __update_mem_usage(text, "#define __STATIC_FLASH_ALLOCD ", static_flash_size)
    
    __bak = GTRPAL_DIR["data/__bak/__mem.c.bak"]
    info(f"backing up mem.c to {__bak.absolute}")
    __bak.write(text)
    info(f"updating mem.c at {mem_c.absolute}")

    mem_c.write(text)

    h1("mem.c UPDATED")
    
    return mem_diff, flash_diff



def __parse_size_file():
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

    mem_diff, flash_diff = update_mem_usage(static_ram_size, static_flash_size)


def __parse_cmake_output(output: str):
#     Memory region         Used Size  Region Size  %age Used
#            FLASH:      327956 B      4080 KB      7.85%
# FLASH_PERSISTENT:           0 B        16 KB      0.00%
#              RAM:       51804 B       512 KB      9.88%
#        SCRATCH_X:          2 KB         4 KB     50.00%
#        SCRATCH_Y:           0 B         4 KB      0.00%

    info("parsing cmake output...")
    start = 0

    start = output.find("Memory region", start)
    mem_regions: list[MemRegionUsage] = []
    
    while start > -1:
        output = output[start:]
        lines = output.split("\n")
        lines: list[str] = list(where(lines, lambda s: s != ""))
    
        for line in lines[1:]:
            try:
                tokens = line.strip().split()
                used = int(tokens[1].strip())
                size = int(tokens[3].strip())
                pct_used = float(tokens[5].strip().replace("%", ""))
                
                region = MemRegionUsage(tokens[0].replace(":", ""), used, size, pct_used)
                info(f"found memory region: {region}")
                mem_regions.append(region)
            except ValueError:
                verbose(f"found end line of memory regions: {line}")
                break
            
        start = output.find("Memory region", start)
    
    static_ram_size = 0
    static_flash_size = 0
    
    for region in mem_regions:
        if region.name == "RAM":
            static_ram_size += region.used
        elif region.name == "FLASH":
            static_flash_size += region.used
    
    if static_ram_size == 0:
        error("static_ram_size is 0")
        return 0, 0
    if static_flash_size == 0:
        error("static_flash_size is 0")
        return 0, 0
    
    mem_diff, flash_diff = update_mem_usage(static_ram_size, static_flash_size)
    
    if mem_diff != 0 or flash_diff != 0:
        info("MEMORY USAGE CHANGED, A REBUILD IS REQUIRED")
    
    return mem_diff, flash_diff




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
    


@click.command(cls=CliReturnCommand)
@click.argument("output")
@click.option("--cli", default=False, is_flag=True,  help="if set, will only return the result of the operation and not log anything")
@click.pass_context
def parse_build_output(ctx: click.Context, output: str, cli: bool):
    # GtrpalCommand.cli_return_mode(cli)
    info("PARSE_BUILD_OUTPUT")
    mem_diff, flash_diff = __parse_cmake_output(output)
    if mem_diff != 0 or flash_diff != 0:
        log("REBUILD")
        return "REBUILD"
    else:
        return "NO_REBUILD"
    

if __name__ == "__main__":
    # run_cmd("pre_build", args=["--inc_dirs", inc_dirs, "--port", "esp32"])
    # update_mem_usage()
    
    cmake_output_snippet = """[ 94%] Building ASM object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_float/float_common_m33.S.o
[ 95%] Building ASM object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_crt0/crt0.S.o
[ 96%] Building CXX object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_cxx_options/new_delete.cpp.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_atomic/atomic.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_printf/printf.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_standard_binary_info/standard_binary_info.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_clib_interface/newlib_interface.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_stdio/stdio.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_stdio_uart/stdio_uart.c.o
[ 96%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_async_context/async_context_threadsafe_background.c.o
[ 97%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_exception/exception.c.o
[ 97%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_async_context/async_context_base.c.o
[ 97%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_rand/rand.c.o
[ 98%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_unique_id/unique_id.c.o
[ 98%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_xip_cache/xip_cache.c.o
[ 98%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_flash/flash.c.o
[ 98%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_spi/spi.c.o
[ 98%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_dma/dma.c.o
[100%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/hardware_adc/adc.c.o
[100%] Building C object src/CMakeFiles/gtrpal.dir/ports/rp2/sdk/src/rp2_common/pico_multicore/multicore.c.o
[100%] Linking C executable gtrpal.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:      327956 B      4080 KB      7.85%
FLASH_PERSISTENT:           0 B        16 KB      0.00%
             RAM:       51804 B       512 KB      9.88%
       SCRATCH_X:          2 KB         4 KB     50.00%
       SCRATCH_Y:           0 B         4 KB      0.00%
[100%] Built target gtrpal
begin_section depth: 0"""

    __parse_cmake_output(cmake_output_snippet)

