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

src_dir = "/home/tye/src/gtrpal_menu/t3/src"

# if not src_dir:
#     src_dir = cwd()
    
# if not lib_name:
#     lib_name = "LIB_NAME"
    
# print(f"src_dir={src_dir}")


# src_list = f"target_sources({lib_name} INTERFACE\n"

print(f"walking src dir: {src_dir}")

#include "t3/hal/board.h"


libs = {}
mods = {}
spacer = "   "
def space(d: int):
    return spacer * d


def log(d, msg):
    print(f"{space(d)}{msg}")

def h1(msg):
    print(f"\n\n\n*********************** {msg} **************************")
    

def parse_libs():
    h1("parsing LIBS")
    # parse pnly valid lib folders with code modules in them, exclude any include only or other folders
    for r in walk(src_dir):
        p = r.path
        d = r.depth
        
        # print(f"[{p.absolute.replace(src_dir, '')}]")
        
        if (p.is_dir):
            if d == 1:
                lib_name = f"t3_{p.name}"
                
                log(d, f"entering lib: {lib_name}")
        elif (p.ext == "c"):
            is_init = p.name_without_ext == "__init__"
            if is_init:
                continue
            
            if lib_name not in libs:
                log(d, f"found valid code module: {p.name} for lib: {lib_name}")
                libs[lib_name] = {}
        # else:
        #     print(f"!! skipping file: {p.absolute} with ext: {p.ext}")
            
    # for lib_name in libs:
    #     if len(libs[lib_name]) == 0:
    #         print(f"removing non-module lib: {lib_name}")
    #         del libs[lib_name]



def parse_mods():
    h1("parsing MODS")
    for r in walk(src_dir):
        p = r.path
        d = r.depth
        
        # print(f"[{p.absolute.replace(src_dir, '')}]")

        if (p.is_dir):
            if d == 1:
                lib_name = f"t3_{p.name}"
                if lib_name not in libs:
                    print(f"skipping lib dir: {lib_name}")
                    continue
                else:
                    print(f"{space(d)}entering lib: {lib_name}")                
        elif (p.ext == "c") or (p.ext == "h"):
            if lib_name not in libs:
                # print(f"skipping lib dir: {lib_name}")
                continue
            elif d > 2 and p.absolute.find("include") < 0:
                log(d, f"skipping non-include directory file: {p.name}")
                continue
            
            is_init = p.name_without_ext == "__init__"
            if p.name_without_ext == "__init__":
                continue
            mod_name = f"{lib_name}_{p.name_without_ext}"
            if mod_name not in libs[lib_name]:
                libs[lib_name][mod_name] = { "exists": p.ext == "c", "deps": [] }
            if p.ext == "c":
                libs[lib_name][mod_name]["exists"] = True
                mods[mod_name] = mod_name
            elif not mod_name in mods:
                mods[mod_name] = lib_name
            rp = p.absolute.replace(src_dir, "")
            print(f"{space(d)}parsing {rp}")
            for line in p.read_lines():
                if line.startswith("#include"):
                    tokens =  line.replace("#include ", "").replace('"', "").replace(".h", "").replace("\n", "").split("/")
                    if tokens[0] == "t3":
                        print(f"{space(d + 1)}found include tokens: {tokens}")
                        if len(tokens) < 3: 
                            print(f"{space(d + 2)}adjusting core include: {tokens}")
                            tokens.insert(1, "core")
                        dep_name = "_".join(tokens)
                        if dep_name != mod_name and dep_name not in libs[lib_name][mod_name]["deps"]:
                            libs[lib_name][mod_name]["deps"].append(dep_name)
                            print(f"{space(d + 1)}found dep: {mod_name}->{dep_name}")
        # else:
        #     print(f"!! skipping file: {p.absolute} with ext: {p.ext}")






# for r in walk(src_dir):
#     p = r.path
#     d = r.depth
    
#     print(f"[{p.absolute.replace(src_dir, '')}]")
    
#     if (p.is_dir):
#         if d == 1:
#             lib_name = f"t3_{p.name}"
#             if lib_name not in libs:
#                 libs[lib_name] = {}
#             print(f"{space(d)}entering lib: {lib_name}")
#     elif (p.ext == "c") or (p.ext == "h"):
#         is_init = p.name_without_ext == "__init__"
#         if p.name_without_ext == "__init__":
#             continue
#         mod_name = f"{lib_name}_{p.name_without_ext}"
#         if mod_name not in libs[lib_name]:
#             libs[lib_name][mod_name] = { "exists": p.ext == "c", "deps": [] }
#         if p.ext == "c":
#             libs[lib_name][mod_name]["exists"] = True
#             mods[mod_name] = mod_name
#         elif not mod_name in mods:
#             mods[mod_name] = lib_name
#         rp = p.absolute.replace(src_dir, "")
#         print(f"{space(d)}parsing {rp}")
#         for line in p.read_lines():
#             if line.startswith("#include"):
#                 tokens =  line.replace("#include ", "").replace('"', "").replace(".h", "").replace("\n", "").split("/")
#                 if tokens[0] == "t3":
#                     print(f"{space(d + 1)}found include tokens: {tokens}")
#                     if len(tokens) < 3: 
#                         print(f"{space(d + 2)}adjusting core include: {tokens}")
#                         tokens.insert(1, "core")
#                     dep_name = "_".join(tokens)
#                     if dep_name != mod_name and dep_name not in libs[lib_name][mod_name]["deps"]:
#                         libs[lib_name][mod_name]["deps"].append(dep_name)
#                         print(f"{space(d + 1)}found dep: {mod_name}->{dep_name}")
#     else:
#         print(f"!! skipping file: {p.absolute} with ext: {p.ext}")
        
        
        
parse_libs()

parse_mods()


h1("MODS LIST")
print(mods)



h1("PROCESSING DEPS")

lib_text = ""
mod_text = ""
all_mods_text = ""


def mod_dep_name(dep_name: str):
    if dep_name.startswith("t3_lib") or dep_name.startswith("t3_shared"):
        return dep_name
    elif dep_name in mods:
        return mods[dep_name]
    else:
        return None

def mod_exists(dep_name: str):
    return mod_dep_name(dep_name) != None
    

for lib_name in libs:
    lib_text = ""
    mod_text = ""
    all_mods_text = ""
    
    folder_name = lib_name.replace("t3_", "")
    lib_text = f"t3_target_link_libraries({lib_name}\n"
    dep_file_path = f"{src_dir}/{folder_name}/deps.cmake"
    # dep_file = open(f"{src_dir}/{lib_name}/deps.cmake", "x")
    # print(f"{space(0)}{lib_name}")
    for mod_name in libs[lib_name]:
        # print(f"{space(1)}{mod_name}")
        mod_text = f"t3_target_link_libraries({mod_name}\n"
        lib_text += f"    {mod_name}\n"
        
        if len(libs[lib_name][mod_name]["deps"]) > 0 and libs[lib_name][mod_name]["exists"] == True:
            for dep_name in libs[lib_name][mod_name]["deps"]:
                # print(f"{space(2)}{dep_name}")
                if mod_exists(dep_name):
                    mod_text += f"    {mod_dep_name(dep_name)}\n"
                else:
                    print(f"ERROR: dep/mod not found: {dep_name}")
            
            mod_text += ")\n\n"
            all_mods_text += mod_text
    
    lib_text += ")\n\n"
    
    dep_file = open(dep_file_path, "w+")
    
    dep_file.write(lib_text)
    dep_file.write(all_mods_text)
    dep_file.flush()
    print(lib_text)
    print(all_mods_text)
    dep_file.close()
    
    
    