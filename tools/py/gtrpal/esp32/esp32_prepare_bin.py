import re
from gtrpal.esp32.__init__ import *
from gtrpal.utils.ls import PathNode, path
from gtrpal.utils.log import error, log
import os

log("checking for ESP32 binaries...")

tools_dir = IDF_TOOLS_PATH["tools"]

IDF_COMPILERS_PATH.mkdir()
log(f"IDF_COMPILERS_PATH has {len(IDF_COMPILERS_PATH.children)} children")

IDF_COMPILERS_PATH.clear(recursive=True)
log(f"IDF_COMPILERS_PATH has been cleared")
log(f"IDF_COMPILERS_PATH has {len(IDF_COMPILERS_PATH.children)} children")


def copy_bins(bin_dir: PathNode):
    result: PathNode = None
    for bin in bin_dir:
        if bin.ext == "elf":
            log(f"found ESP32 rom: {bin}")
            result = bin.copy_to(IDF_BIN_PATH)
        else:
            log(f"found tool exe: {bin}")
            result = bin.copy_to(IDF_BIN_PATH)
        
        if result is None:
            error(f"failed to copy {bin.name} to {IDF_BIN_PATH}, maybe it already exists?")
        else:
            log(f"copied bin {result.name} to {IDF_BIN_PATH}")
            os.chmod(result.absolute, 0o775)
            log(f"updated permissions to 775 for {result}")
        log()

def copy_lib(lib_dir: PathNode):
    if lib_dir.exists:
        log(f"copying lib dir {lib_dir.relative} to {IDF_COMPILERS_PATH}")
        lib_dir.copy_to(IDF_COMPILERS_PATH, overwrite=True, recursive=True)
    
for tool_dir in tools_dir:
    log(f"found tool dir: {tool_dir}")
    
    for v_dir in tool_dir:
        log(f"found version dir: {v_dir}")
        
        for next in v_dir:
            log(f"copying tool {tool_dir.name} version {v_dir.name} to {IDF_BIN_PATH}")
            indent(1)
            if next.name == tool_dir.name:
                # this structure goes tools/<tool_name>/<tool_version>/<tool_name>/bin/<...binaries...>
                for sub in next:
                    if sub.name == "bin":
                        copy_bins(sub)
                    else:
                        copy_lib(sub)
            else:
                # this structure goes tools/<tool_name>/<tool_version>/<...binaries...>
                copy_bins(next)
            indent(-1)
            log()
