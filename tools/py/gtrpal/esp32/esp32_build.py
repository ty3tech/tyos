from sys import stdin
from gtrpal.esp32.__init__ import *
from gtrpal.utils.app import run_tool
import click


def move_binaries():
    log("moving esp32 binaries")
    elf_file = GTRPAL_BUILD_DIR["src/ports/esp32/src/gtrpal.elf"]
    if elf_file.exists:
        verbose(f"copying {elf_file} to {GTRPAL_BUILD_DIR}")
        elf_file.copy_to(GTRPAL_BUILD_DIR, overwrite=True)
    else:
        error(f"elf file not found at {elf_file.absolute}")
        


@click.command(cls=GtrpalCommand, help="moves esp-idf generated binaries to the expected location within the build directory")
def esp32_post_build():
    move_binaries()


if __name__ == "__main__":
    run_tool([move_binaries])