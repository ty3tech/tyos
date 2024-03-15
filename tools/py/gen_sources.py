import pathlib
import os
import sys
from ls import PathNode, walk, cwd
from linq import *

def parse_arg(name: str):
    arg = first(sys.argv, lambda v: v.startswith(name))
    if (arg):
        arg = arg.split("=")[-1]
    return arg    

def bool_arg(name: str):
    return len(sys.argv) > 1 and any(sys.argv, lambda v: v == name)

src_dir = parse_arg("src")
lib_name = parse_arg("lib")

if not src_dir:
    src_dir = cwd()
    
if not lib_name:
    lib_name = "LIB_NAME"
    
print(f"src_dir={src_dir}")


src_list = f"target_sources({lib_name} INTERFACE\n"

print(f"walking src dir: {src_dir}")

for p in walk(src_dir):
    if p.is_file:
        if p.ext == "c" or p.ext == "cpp":
            print(f"found source file {p.name}")
            
            src_list += "    ${CMAKE_CURRENT_LIST_DIR}/" + f"{p.name} \n"
            
src_list += ")\n"

print("**** SOURCE LIST: ****")
print()
print(src_list)
print()

try:
    from tkinter import Tk
    r = Tk()
    r.withdraw()
    r.clipboard_clear()
    r.clipboard_append(src_list)
    r.update() # now it stays on the clipboard after the window is closed
    r.update_idletasks()
    print("Result copied to clipboard, paste it before exiting!")
    input("Press enter to exit...")
    r.destroy()
except:
    print("failed to copy to clipboard, please copy it from the terminal window before exiting!")
    input("Press enter to exit...")

