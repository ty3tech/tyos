from ty3.proc import run_proc, run_proc_async
from tyos.rp2.__init__ import *
from ty3.fs import *
import asyncio as aio

def compile_pio_program(pio_in_file, pio_out_file):
    cmd = f"pioasm {pio_in_file.absolute} {pio_out_file.absolute}"
    print(f"compiling PIO program: {pio_in_file}")
    run_proc(cmd)
    
def compile_pio_program_async(pio_in_file, pio_out_file):
    cmd = f"pioasm {pio_in_file.absolute} {pio_out_file.absolute}"
    print(f"async compiling PIO program: {pio_in_file}")
    return run_proc_async(cmd)

def compile_pio_programs(force: bool = False):
    pio_path = RP2_SRC_PATH["pio"]
    
    for node, _ in pio_path.walk(include=[".pio"]):
        if node.is_file and node.name.endswith(".pio"):
            pio_in_file = node
            pio_out_file = pio_in_file.with_suffix(".h")
            
            if force or not pio_out_file.exists or pio_out_file.stats.mtime > pio_out_file.stats.mtime:
                compile_pio_program(pio_in_file, pio_out_file)
            else:
                print(f"PIO program already compiled: {pio_in_file}")
    
    print("PIO programs compilation completed.")
        
async def compile_pio_programs_async(force: bool = False):
    pio_path = RP2_SRC_PATH["pio"]
    
    threads = []
    
    for node, _ in pio_path.walk(include=[".pio"]):
        if node.is_file and node.name.endswith(".pio"):
            pio_in_file = node
            pio_out_file = pio_in_file.with_suffix(".h")
            
            if force or not pio_out_file.exists or pio_out_file.stats.mtime > pio_out_file.stats.mtime:
                thread = compile_pio_program_async(pio_in_file, pio_out_file)
                threads.append(thread)
            else:
                print(f"PIO program already compiled: {pio_in_file}")
    
    if len(threads) > 0:
        await aio.gather(*threads)
        # aio.run(aio.gather(*threads))
        print("all PIO programs compiled in parallel.")
    else:         
        print("no PIO programs to compile.")



@click.command(cls=GtrpalCommand)
@click.option("--force", "-f", default=False, is_flag=True,  help="if true, ignore timestamps and force recompile all PIO programs")
@click.option("--multithread", "-m", default=True, is_flag=True,  help="if true, compile all PIO programs in parallel with multiple threads")
@click.pass_context
def rp2_pio_compile(ctx: click.Context, force: bool, multithread: bool):
    if multithread:
        aio.run(compile_pio_programs_async(force))
    else:
        compile_pio_programs(force)
    

if __name__ == "__main__":
    aio.run(compile_pio_programs_async(force=True))
    # compile_pio_programs(force=True, multithread=True)
    