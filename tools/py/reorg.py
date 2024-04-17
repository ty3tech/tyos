import pathlib
import os
import sys
from ls import PathNode, walk, cwd, path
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
silent = True

src_dir = "/home/tye/src/gtrpal_menu/t3/src/os"

tools_dir = path(__file__).dir.parent
print(f"CWD: {cwd()}")
print(f"TOOLS DIR: {tools_dir.absolute}")


git_cmd = ""
git_undo_cmd = ""
sh_cmd = ""
sh_undo_cmd = ""

spacer = "   "
def space(d: int):
    return spacer * d

def h1(msg):
    print(f"\n\n\n*********************** {msg} **************************")


def move_src_files():
    h1("MOVING SRC FILES")  
    ignore = [ 
        ".h",
        "__init__.c",
        ".txt",
        ".cmake",
    ]
    for node in walk(src_dir, ignore=ignore):
        p = node.path
        d = node.depth
    
        def log(msg):
            if not silent:
                print(f"{space(d)}{msg}")
            
        def git(todo, cmd):
            if todo:
                log(f"{{adding git cmd: {cmd}}}")
                global git_cmd
                git_cmd += f"{cmd}\n"
            else:
                log(f"{{adding git undo cmd: {cmd}}}")
                global git_undo_cmd
                git_undo_cmd += f"{cmd}\n"
                
        def sh(todo, cmd):
            if todo:
                log(f"{{adding sh cmd: {cmd}}}")
                global sh_cmd
                sh_cmd += f"{cmd}\n"
            else:
                log(f"{{adding sh undo cmd: {cmd}}}")
                global sh_undo_cmd
                sh_undo_cmd += f"{cmd}\n"

        
        if p.is_dir and node.depth == 1:
            lib_name = p.name_without_ext
            lib_dir = p.dir.absolute
            log(f"entering lib: {lib_name}")
            
        if d == 2: 
            if p.is_dir:
                continue
             
            log(f"found module src file: {p.name}")
            git(True, f"git mv {p.absolute} {p.dir.absolute}/{lib_name}_{p.name_without_ext}/{p.name}")
            git(False, f"git mv {p.absolute} {lib_dir}/{p.name}")
            
            if os.path.exists(f"{p.dir.absolute}/{lib_name}_{p.name_without_ext}"):
                sh(False, f"rmdir {lib_dir}/{lib_name}_{p.name_without_ext}")
            else:
                sh(True, f"mkdir -p {lib_dir}/{lib_name}_{p.name_without_ext}")
        
        if d > 2 and p.is_file:
            git(False, f"git mv {p.absolute} {lib_dir}/{p.name}")
            
                


def move_inc_files():
    h1("MOVING INC FILES")
    ignore = [
        ".c",
        ".txt",
        ".cmake"
    ]  
    found_include = False
    for node in walk(src_dir, ignore=ignore):
        p = node.path
        d = node.depth
        
        def log(msg):
            if not silent:
                print(f"{space(d)}{msg}")
            
        def git(todo, cmd):
            if todo:
                log(f"{{adding git cmd: {cmd}}}")
                global git_cmd
                git_cmd += f"{cmd}\n"
            else:
                log(f"{{adding git undo cmd: {cmd}}}")
                global git_undo_cmd
                git_undo_cmd += f"{cmd}\n"
        
        def sh(todo, cmd):
            if todo:
                log(f"{{adding sh cmd: {cmd}}}")
                global sh_cmd
                sh_cmd += f"{cmd}\n"
            else:
                log(f"{{adding sh undo cmd: {cmd}}}")
                global sh_undo_cmd
                sh_undo_cmd += f"{cmd}\n"
        
        if p.is_dir and node.depth == 1:
            lib_name = p.name_without_ext
            lib_dir = p.dir.absolute
            log(f"entering lib: {lib_name}")
            if lib_name == "core":
                inc_path = ""
            else:
                inc_path = f"/{lib_name}"
            
        if d == 2:
            if p.is_dir and p.name == "include":
                found_include = True
                log("found include dir")
            
        if d > 2:
            if p.is_file and found_include:
                log(f"found module inc file: {p.name}")
                git(True, f"git mv {p.absolute} {lib_dir}/{lib_name}_{p.name_without_ext}/inc/t3{inc_path}/{p.name}")
                
                if os.path.exists(f"{lib_dir}/{lib_name}_{p.name_without_ext}/inc/t3{inc_path}"):
                    sh(False, f"rmdir {lib_dir}/{lib_name}_{p.name_without_ext}")
                else:
                    sh(True, f"mkdir -p {lib_dir}/{lib_name}_{p.name_without_ext}/inc/t3{inc_path}")
            elif p.is_file:
                git(False, f"git mv {p.absolute} {lib_dir}/inc/t3{inc_path}/{p.name}")
                sh(False, f"mkdir -p {lib_dir}/inc/t3{inc_path}")
                
            # else:
            #     log(f"found invalid inc file: {p.name}, p.is_file={p.is_file}, found_include={found_include}")
        
        
        
def generate_config_file(mod_name, mod_dir):
    return f'echo -e "\
# lib/mod config file for: {lib_name}/{mod_name}\\n\
\\n\
macro(pre_configure_target target)\\n\
\\n\
endmacro()\\n\
\\n\
macro(post_configure_target target)\\n\
\\n\
endmacro()\\n\
\\n\
# use to override which source files are added to lib\\n\
# function(get_target_sources out_var)\\n\
# endfunction(get_target_sources)\\n" > {mod_dir}/config.cmake'
        
        
def generate_configs():
    h1("GENERATING CONFIGS")  
    ignore = [ 
        ".h",
        "__init__.c",
        ".txt",
        ".cmake",
    ]
    for node in walk(src_dir, ignore=ignore):
        p = node.path
        d = node.depth
    
        def log(msg):
            if not silent:
                print(f"{space(d)}{msg}")
            
        def git(cmd):
            log(f"{{adding git cmd: {cmd}}}")
            global git_cmd
            git_cmd += f"{cmd}\n"
            
        def sh(todo, cmd):
            if todo:
                log(f"{{adding sh cmd: {cmd}}}")
                global sh_cmd
                sh_cmd += f"{cmd}\n"
            else:
                log(f"{{adding sh undo cmd: {cmd}}}")
                global sh_undo_cmd
                sh_undo_cmd += f"{cmd}\n"
        
        if node.depth == 1:
            if p.is_dir:
                lib_name = p.name_without_ext
                log(f"config entering lib: {lib_name}")
            
        if node.depth == 2:
            if p.is_dir and p.name == "include":
                # old inc dir
                continue
            elif p.is_dir and p.name.startswith(lib_name):
                #post-reorg module file 
                mod_name = p.name
                mod_dir = f"{p.absolute}"
                log(f"config found post-reorg module: {mod_name}")
                sh(True, generate_config_file(mod_name, mod_dir))
                
                if os.path.exists("{mod_dir}/inc/config.cmake"):
                    sh(True, f"rm {mod_dir}/inc/config.cmake")
                
            elif p.is_file:
                # pre-reorg module file
                mod_name = f"{lib_name}_{p.name_without_ext}"
                mod_dir = f"{p.dir.absolute}/{mod_name}"
                log(f"config found pre-reorg module: {mod_name}")
                sh(True, generate_config_file(mod_name, mod_dir))
        
        
            
            
            
move_src_files()
move_inc_files()
# generate_configs()

# h1("SH OUTPUT")
# print(sh_cmd)

# h1("SH UNDO OUTPUT")
# print(sh_undo_cmd)

# h1("GIT OUTPUT")
# print(git_cmd)

# h1("GIT UNDO OUTPUT")
# print(git_undo_cmd)


path(tools_dir.absolute, "reorg_sh.sh").write(sh_cmd)
path(tools_dir.absolute, "reorg_sh_undo.sh").write(sh_undo_cmd)
path(tools_dir.absolute, "reorg_git.sh").write(git_cmd)
path(tools_dir.absolute, "reorg_git_undo.sh").write(git_undo_cmd)