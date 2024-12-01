from  __init__ import *
# import pathlib
# import os
# import sys
# from ls import PathNode, walk, cwd
# from linq import *

def parse_arg(name: str):
    arg = first(sys.argv, lambda v: v.startswith(name))
    if (arg):
        arg = arg.split("=")[-1]
    return arg    

def bool_arg(name: str):
    return len(sys.argv) > 1 and any(sys.argv, lambda v: v == name)

clean = bool_arg("clean")
gen = bool_arg("gen")
src_dir = parse_arg("src")
h_dir = parse_arg("h")
lib_name = parse_arg("lib")

if not clean and not gen:
    print(f"must specify clean and/or gen")
    exit(-1)

if not src_dir and not h_dir:
    print("must provide src= and/or h= directories")
    exit(-1)
elif not src_dir:
    src_dir = get_cwd()
    h_dir = PathNode(h_dir)
elif not h_dir:
    h_dir = get_cwd()
    src_dir = PathNode(src_dir)
else:
    src_dir = PathNode(src_dir)
    h_dir = PathNode(h_dir)
    
if lib_name:
    lib_name = f"{lib_name}/"
    
print(f"src_dir={src_dir}")
print(f"h_dir={h_dir}")
print(f"cleaning redir files")
print(f"generating redir files")


for p in walk(h_dir):
    if p.is_file:
        if p.ext == "h":
            print(f"found header {p.name}")
            out_file = src_dir.sub(p.name)
            
            if clean:
                if out_file.exists:
                    os.remove(out_file.path)
                    print(f"removed redir file: {out_file.path}")
            if gen:
                redir_file = "#pragma once\n" \
                    "\n" \
                    f"#include \"t3/lib/{lib_name}{p.name}\"\n"
                
                with open(out_file.path, "+w" if out_file.exists else "x") as f:
                    f.write(redir_file)
                    f.flush()
                    f.close()
                print(f"redir file written: {out_file}")
            
            

