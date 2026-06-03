from tyos.__init__ import *
import click
from tyos.port import run_port_command
from tyos.cmd import *
from tyos.config import *
from tyos.mod import *
from tyos.manifest import *
from tyos.vscode import VSCodeSettings
from tyos.board import parse_board_code


GENERATED_HEADER = "#pragma once\n\n/* GENERATED FILE - DO NOT EDIT */\n\n"

cmake_config_file = TYOS_CMAKE_DIR["config.cmake"]
cmake_reqs_file = TYOS_CMAKE_DIR["__generated/reqs.generated.cmake"]
config_out_file = TYOS_CMAKE_DIR["__generated/config.generated.cmake"]
config_def_file = TYOS_CMAKE_DIR["__generated/config_defaults.generated.cmake"]

vscode = VSCodeSettings.load_all()

def __header_section_comment(title: str) -> str:
    return f"\n\n/******** [{title}] ********/\n\n"


def ___add_config_file(title, ext_out_file, config_file, insert = False):
    if config_file.exists:
        log(f"adding defs from: {config_file.absolute}")
        
        cfg = __header_section_comment(f"BEGIN {title}")
        cfg += config_file.read_all().replace("#pragma once", "")
        cfg += __header_section_comment(f"END {title}")
        cfg += "\n\n"
        
        if insert:
            #insert after pragma once statement
            ext_out_file.insert(cfg, line_index = 2)
        else:
            ext_out_file.append(cfg)
    else:
        warn("config file does not exist: " + config_file.absolute)


def __add_config_file(cfgr: T3Configurator, title: str, file: PathType):
    if cfgr is None:
        raise Exception("configurator is required")

    p = path(file)
    if not p or not p.exists:
        raise Exception("config file does not exist: " + str(p.absolute if p else "None"))

    cfgr.append_header_file(title, p)



# def __gen_cmake_config_in():
#     # TODO: no longer taking default values from src t3_config.h, instead using cmake defaults
#     # src_config_file = TYOS_DIR["src/common/inc/t3_config.h"]
#     # def_values = {}
    
#     # if src_config_file.exists:
#     #     for line in src_config_file.read_lines():
#     #         if (line.startswith("#define CFG_")):
#     #             line = line.replace("#define CFG_", "")
#     #             tokens = line.split(" ")
#     #             def_val = tokens[1]
#     #             tokens = tokens[0].split("_")
#     #             cfg_sect = tokens[0]
#     #             cfg_name = "_".join(tokens[1:])
                
#     #             if not cfg_sect in def_values:
#     #                 def_values[cfg_sect] = {}
                
#     #             def_values[cfg_sect][cfg_name] = def_val
        
    
#     ext_out_file = TYOS_DIR["src/common/ext/t3/t3_config.h"]
#     ext_out_file.write(GENERATED_HEADER)
    
#     out_text = ""
#     # def_text = 'beginsection("CMAKE_CONFIG_DEFAULTS")\n\n\n'
#     def_text = ""

#     # t3_option(CFG_PORT_IMPL_SLEEP_MS "does port implement sleep_ms" "0")
#     cfg_sect = ""

#     if not cmake_config_file.exists:
#         error(f"cmake config file not found: {cmake_config_file.absolute}")
#         return 1

#     log(f"reading cmake config file: {cmake_config_file.absolute}")
#     for line in cmake_config_file.read_lines():
#         if line.startswith("#!"):
#             start = 2
#             end = line.find("!#", start)
#             cfg_sect = line[start:end].replace(" ", "")
#             out_text += f"\n\n/*======== {cfg_sect} CONFIGS ========*/\n\n"
#         elif line.startswith("t3_option"):
#             start = line.find("(") + 1
#             end = line.find(")", start)
            
#             while line.find(")", end + 1) >= 0:
#                 end = line.find(")", end + 1)
                
#             tokens = parse_tokens(line[start:end], [" "])
#             # tokens = line[start:end].split(" ")
#             var_name = tokens[0]
#             var_type = tokens[1]
            
#             var_default = tokens[2] if len(tokens) > 2 else ""
#             # if cfg_sect in def_values and var_name in def_values[cfg_sect]:
#             #     if var_default:
#             #         warn(f"found default value for {cfg_sect}.{var_name} but default value is already set in src config.h")
#             #     var_default = def_values[cfg_sect][var_name]
#             #     if var_default:
#             #         log(f"found default value for {cfg_sect}.{var_name}")
                
#             var_desc = tokens[3] if len(tokens) > 3 else ""
            
#             cfg_name = f"CFG_{cfg_sect}_{var_name}"
            
#             def_type = "cmakedefine01" if var_type == "bool" else "cmakedefine"
            
#             out_text += f"#ifndef {cfg_name}\n"
#             out_text += f"/* [CFG_{cfg_sect}_{var_name}] */\n"
            
#             if var_desc:
#                 out_text += f"/* {var_desc} */\n"
            
#             if var_type.startswith("enum"):
#                 tokens = var_type.split(".")
#                 if len(tokens) > 1:
#                     out_text += f"/* enum: {tokens[1]} */\n"
#                     var_type = tokens[0]
            
#             if var_default:
#                 out_text += f"/* default: {var_default} */\n"
            
#             out_text += f"# {def_type} {cfg_name}"
            
#             if var_type == "str":
#                 out_text += f" \"@{cfg_name}@\"\n"
#             elif var_type == "int":
#                 out_text += f" @{cfg_name}@\n"
#             elif var_type == "def" and var_default:
#                 out_text += f" @{cfg_name}@\n"
#             elif var_type == "enum" and var_default:
#                 out_text += f" @{cfg_name}@\n"
#             else:
#                 out_text += "\n"

#             out_text += f"#endif\n\n"
            
#             if var_default:
#                 if var_type == "bool":
#                     def_text += f"set({cfg_name} {var_default} CACHE BOOL \"{var_desc if var_desc else '(no description)'}\")\n"
#                 elif var_type == "int" and var_default == "0":
#                     def_text += f"set({cfg_name} OFF CACHE BOOL \"{var_desc if var_desc else '(no description)'}\")\n"
#                 else: 
#                     def_text += f"set({cfg_name} \"{var_default}\" CACHE STRING \"{var_desc if var_desc else '(no description)'}\")\n"
            
#     log("writing build_config file: " + config_out_file.absolute)
#     config_out_file.write(out_text)
#     log("writing build_defaults file: " + config_def_file.absolute)
#     # def_text += '\n\nendsection("CMAKE_CONFIG_DEFAULTS")\n'
#     config_def_file.write(def_text)
    
#     log("finished successfully")
#     return 0



def gen_config_in():
    cfg_def = T3ConfigDoc.default()
    if not cfg_def:
        error("failed to load default config doc")
        return 1
    
    ext_out_file = TYOS_DIR["src/common/ext/t3/t3_config.h"]
    ext_out_file.write(GENERATED_HEADER)
    
    out_text = ""
    # def_text = 'beginsection("CMAKE_CONFIG_DEFAULTS")\n\n\n'
    def_text = ""

    # t3_option(CFG_PORT_IMPL_SLEEP_MS "does port implement sleep_ms" "0")
    cfg_sect = None

    opts = cfg_def.get_options_list(True)
    
    for opt in opts:
        if cfg_sect is None or opt.section != cfg_sect:
            cfg_sect = opt.section
            out_text += f"\n\n/*======== {cfg_sect.name} CONFIGS ========*/\n\n"
            
        def_type = "cmakedefine01" if opt.value_type == T3ConfigType.BOOL else "cmakedefine"
        out_text += f"#ifndef {opt.full_name}\n"
        out_text += f"/* [{opt.full_name}] */\n"
        if opt.desc:
            out_text += f"/* {opt.desc} */\n"
        if opt.value_type == T3ConfigType.ENUM:
            out_text += f"/* enum: {opt.enum_type} */\n"
            
        if opt.default_value is not None:
            out_text += f"/* default: {opt.default_value} */\n"
            
        out_text += f"# {def_type} {opt.full_name}"
        
        if opt.value_type == T3ConfigType.STR:
            out_text += f" \"@{opt.full_name}@\"\n"
        elif opt.value_type == T3ConfigType.INT:
            out_text += f" @{opt.full_name}@\n"
        elif opt.value_type in (T3ConfigType.DEF, T3ConfigType.ENUM) and opt.default_value is not None:
            out_text += f" @{opt.full_name}@\n"
        else:
            out_text += "\n"
            
        out_text += f"#endif\n\n"
        
        if opt.has_default:
            if opt.value_type == T3ConfigType.BOOL:
                def_text += f"set({opt.full_name} {opt.default_value} CACHE BOOL \"{opt.desc if opt.desc else '(no description)'}\")\n"
            elif opt.value_type == T3ConfigType.INT and opt.default_value == 0:
                def_text += f"set({opt.full_name} OFF CACHE BOOL \"{opt.desc if opt.desc else '(no description)'}\")\n"
            else:
                def_text += f"set({opt.full_name} \"{opt.default_value}\" CACHE STRING \"{opt.desc if opt.desc else '(no description)'}\")\n"


    log("writing build_config file: " + config_out_file.absolute)
    config_out_file.write(out_text)
    log("writing build_defaults file: " + config_def_file.absolute)
    # def_text += '\n\nendsection("CMAKE_CONFIG_DEFAULTS")\n'
    config_def_file.write(def_text)

    log("finished successfully")
    return 0




# def __gen_build_config_out(inc_mods: list[str] = None, port: str = None, board_code: str = None, caps: list[str] = None, resx: list[str] = None, specs: list[str] = None, clear: bool = False):
#     if not port:
#         raise Exception("port not specified")
    
#     log("creating config.h template from t3_config_generated.h")
#     template_file = TYOS_DIR["data/templates/t3_config.h"]
#     generated_template_file = TYOS_DIR["data/templates/t3_config_generated.h"]
#     build_cfg_file = TYOS_DIR["src/common/inc/t3_config_generated.h"]
#     template_file.write(build_cfg_file.read_all())
    
#     board = parse_board_code(board_code, port)

#     # if modules is None or len(modules) == 0:
#     #     modules = parse_arg("modules", "").split(",")

#     # port = port if port else parse_arg("port")
    
#     # don't clear the file unless explicit, default values are written by cmake so it will
#     # be cleared when cmake is run, just not when this script is run standalone
#     if clear:
#         log("clearing build config file")
#         build_cfg_file.clear()
#         build_cfg_file.write(generated_template_file.read_all())

#     port_dir = TYOS_DIR[f"src/ports/{port}"]
#     ext_out_file = TYOS_DIR["src/common/ext/t3/t3_config.h"]
#     ext_out_file.write(generated_template_file.read_all())

#     configurator = T3Configurator()
#     modules = load_modules(inc_mods)

#     if modules and len(modules) > 0: 
#         for mod in modules:
#             if mod and mod.manifest:
#                 log(f"adding module manifest config: {mod.name}")
#                 configurator.append_manifest(mod.manifest)
#             else:
#                 warn(f"module manifest not found: {mod.name if mod else 'None'}")
            
#     header_file = configurator.generate_t3_config_header()
#     print(header_file)

#     if modules and len(modules) > 0: 
#         for mod in modules:
#             if mod:
#                 mod_config_file = None
#                 if mod.find("=") >= 0:
#                     # module is standalone and passed as NAME=DIR
#                     mod_name, mod_dir = mod.split("=")
#                     mod_config_file = TYOS_DIR[f"{mod_dir}/inc/t3/modules/{mod_name}/t3_config.h"]
#                 else:
#                     mod_path = path(mod)
#                     if mod_path.exists:
#                         # module is path to a standalone module?
#                         mod_config_file = mod_path.find_file("t3_config.h", find_multi=False, recursive=True)
#                     else:
#                         # module is a built-in module relative to src/modules?
#                         mod_config_file = TYOS_DIR[f"src/modules/{mod}/inc/t3/modules/{mod}/t3_config.h"]
                
#                 if mod_config_file and mod_config_file.exists:
#                     log(f"adding module t3_config.h from: {mod}")
#                     __add_config_file(configurator, f"MODULE_{mod.replace('/', '_').upper()}", mod_config_file)
#                 else:
#                     warn(f"module does not exist: {mod}")
#     else:
#         log("creating module agnostic config_ext")
        
#     search_paths = [port_dir["inc"], port_dir["src/inc/t3"]]
    
#     config_files: list[PathNode] = port_dir.find_file("t3_config.h", find_multi=True)
#     std_files: list[PathNode] = port_dir.find_file("t3_std.h", find_multi=True)
    
#     def __add_config_if_exists(file: PathNode):
#         if file and file.exists:
#             config_files.append(file)
    
#     if board and board.has_name:
#         for name in board.names:
#             __add_config_if_exists(port_dir[f"inc/boards/{name}.h"])
#             __add_config_if_exists(port_dir[f"src/inc/t3/{port}/boards/{name}.h"])
    
#     if len(config_files) == 0:
#         warn(f"port config file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
#     else:
#         for config_file in config_files:
#             if config_file:
#                 configurator.append_header_file(f"PORT_{port.upper()}_{config_file.name_without_ext.upper()}", config_file)

#     configurator.append_header_file("BUILD_DEFAULT", build_cfg_file)
#     log(f"finished writing config_ext file: {ext_out_file.absolute}")
    
#     log("copying config_ext to config_generated")
#     build_cfg_file = ext_out_file.save_as(build_cfg_file, overwrite=True, keep_original=True)
#     # end of ext config file
    
#     # begin os config_generated specific stuff
#     # HAL_CAPS and OS_CAPS definitions
#     # caps = parse_arg("caps", "")
    
#     if caps:
#         log(f"adding CAPS to config_generated: {caps}")
        
#         caps_text = __header_section_comment("BEGIN CAPS DEFINITIONS")
#         for cap in caps:
#             caps_text += f"\n#define CAPS_{cap} 1"
            
#         caps_text += __header_section_comment("END CAPS DEFINITIONS")
#         build_cfg_file.insert(caps_text, line_index = 2)
#     else:
#         warn("no CAPS specified, skipping CAPS generation")
        
#     if specs:
#         verbose(f"adding BOARD_SPECS to config_generated: {specs}")
#         specs_text = __header_section_comment("BEGIN BOARD_SPECS DEFINITIONS")
#         for spec in specs:
#             tokens = spec.split("=")
#             if len(tokens) > 2:
#                 error(f"invalid spec format: {spec}")
#             elif len(tokens) == 2:
#                 specs_text += f"\n#define {tokens[0]} {tokens[1]}"
#             else:
#                 specs_text += f"\n#define {spec} 1"
#         specs_text += __header_section_comment("END BOARD_SPECS DEFINITIONS")
#         build_cfg_file.insert(specs_text, line_index = 2)
#     else:
#         warn("no BOARD_SPECS specified, skipping BOARD_SPECS generation")
        
#     if resx:
#         verbose(f"adding RESX to config_generated: {specs}")
        
#         resx_text = __header_section_comment("BEGIN RESX DEFINITIONS")
#         for res in resx:
#             resx_text += f"\n#define {res} 1"
#         resx_text += __header_section_comment("END RESX DEFINITIONS")
#         build_cfg_file.insert(resx_text, line_index = 2)
        
    
#     # std includes and defs
#     if len(std_files) == 0:
#         warn(f"port std file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
#     else:
#         log(f"adding std def files to config: {str.join('\n  ', [f.name for f in std_files])}")
#         for std_file in std_files:
#             configurator.append_header_file(f"{std_file.name_without_ext.upper()} DEFS PORT_{port.upper()}", std_file)
    
#     log("gen_build_config_out finished successfully")



def gen_build_manifest(inc_mods: list[str] = None, port: str = None, board_code: str = None, caps: list[str] = None, resx: list[str] = None, specs: list[str] = None, clear: bool = False):
    if is_null_or_empty(port):
        port = ENV.get_str("T3_PORT")
        if not port:
            raise Exception("port not specified")
    
    if is_null_or_empty(board_code):
        board_code = ENV.get_str("HAL_BOARD")
        if not board_code:
            raise Exception("board code not specified")
    
    info("creating config.h template from t3_config_generated.h")
    template_file = TYOS_DIR["data/templates/t3_config.h"]
    generated_template_file = TYOS_DIR["data/templates/t3_config_generated.h"]
    build_cfg_file = TYOS_DIR["src/common/inc/t3_config_generated.h"]
    template_file.write(build_cfg_file.read_all())
    
    board = parse_board_code(board_code, port)

    # if modules is None or len(modules) == 0:
    #     modules = parse_arg("modules", "").split(",")

    # port = port if port else parse_arg("port")
    
    # don't clear the file unless explicit, default values are written by cmake so it will
    # be cleared when cmake is run, just not when this script is run standalone
    if clear:
        info("clearing build config file")
        build_cfg_file.clear()
        # build_cfg_file.write(generated_template_file.read_all())

    port_dir = TYOS_DIR[f"src/ports/{port}"]
    ext_out_file = TYOS_DIR["src/common/ext/t3/t3_config.h"]
    ext_out_file.write(generated_template_file.read_all())
    
    if inc_mods is None:
        inc_mods = []
    
    inc_mods = set(inc_mods)
    inc_mods.update(vscode.get_array("t3.modulesIncluded"))

    configurator = T3Configurator()
    modules = load_modules(inc_mods)

    if modules and len(modules) > 0:
        for mod in modules:
            if mod and mod.manifest:
                info(f"adding module manifest config: {mod.name}")
                configurator.append_manifest(mod.manifest)
            else:
                warn(f"module manifest not found: {mod.name if mod else 'None'}")

    search_paths = [port_dir["inc"], port_dir["src/inc/t3"]]
    
    # man_files: list[PathNode] = port_dir.find_file("t3_port.yaml", find_multi=True)
    std_files: list[PathNode] = port_dir.find_file("t3_std.h", find_multi=True)
    
    def __add_manifest_if_exists(file: PathNode):
        if file and file.exists:
            try:
                man = T3Manifest()
                if man.load_file(file):
                    info(f"adding port manifest config from: {file.absolute}")
                    configurator.append_manifest(man)
                    return True
                else:
                    warn(f"failed to load port manifest from: {file.absolute}")
            except Exception as ex:
                error(f"exception occurred while loading port manifest from: {file.absolute}\n{ex}", ex)
        return False
    
    if not __add_manifest_if_exists(port_dir["t3_port.yaml"]):
        warn(f"port config file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")

    if board is not None and board.has_name:
        for name in board.names:
            __add_manifest_if_exists(port_dir[f"boards/t3_board_{name}.yaml"])
    
    # if len(man_files) == 0:
    #     warn(f"port config file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
    # else:
    #     for config_file in man_files:
    #         if config_file and config_file.exists:
    #             man = T3Manifest(config_file)
    #             configurator.append_manifest(man)

    if specs:
        configurator.append_specs(specs, port=port)

    # std includes and defs
    if len(std_files) == 0:
        warn(f"port std file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
    else:
        info(f"adding std def files to config: {str.join('\n  ', [f.name for f in std_files])}")
        for std_file in std_files:
            configurator.prepend_header_file(f"{std_file.name_without_ext.upper()} DEFS PORT_{port.upper()}", std_file, ext=False)

    info("generating t3 header file")
    header_file = configurator.generate_t3_config_header()
    build_cfg_file.write(header_file)

    info("generating ext header file")
    header_file = configurator.generate_t3_ext_header()
    ext_out_file.write(header_file)
    
    info("generating cmake config file")
    cmake_cfg = configurator.generate_cmake_config()
    config_def_file.write(cmake_cfg)
    
    info("generating cmake reqs file")
    cmake_reqs = configurator.generate_cmake_reqs()
    cmake_reqs_file.write(cmake_reqs)

    info("gen_build_manifest finished successfully")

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
        inc_path = path(inc_dir, root_dir=TYOS_DIR)
        
        if not inc_path.exists:
            error(f"include directory not found: {inc_path.absolute}")
            continue
        else:
            verbose(f"copying inc dir: {inc_path}")
            for child, _ in inc_path.walk(include=[".h"]):
                if child.is_file and child.ext == ".h":
                    dest = path(TYOS_BUILD_DIR["tyos/inc"], child.relative_to(inc_path))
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
    
    mem_c = TYOS_DIR["src/os/core/mem.c"]

    text = mem_c.read_all()

    text, mem_diff = __update_mem_usage(text, "static const size_t __STATIC_MEM_ALLOCD = ", static_ram_size)
    text, flash_diff = __update_mem_usage(text, "static const size_t __STATIC_FLASH_ALLOCD = ", static_flash_size)
    # text = __update_mem_usage(text, "#define __STATIC_MEM_ALLOCD ", static_ram_size)
    # text = __update_mem_usage(text, "#define __STATIC_FLASH_ALLOCD ", static_flash_size)
    
    __bak = TYOS_DIR["data/__bak/__mem.c.bak"]
    info(f"backing up mem.c to {__bak.absolute}")
    __bak.write(text)
    info(f"updating mem.c at {mem_c.absolute}")

    mem_c.write(text)

    h1("mem.c UPDATED")
    
    return mem_diff, flash_diff



def __parse_size_file():
    log("UPDATING MEM USAGE")
    
    size_file = TYOS_BUILD_DIR.find_file("size.txt", find_multi=False, recursive=True)
    # size_file = TYOS_BUILD_DIR[f"{TYOS_PRESET}/src/os/size.txt"]

    # if not size_file.exists:
    #     error(f"size file not found at {size_file.absolute}")
    #     return
    
    if not size_file or not size_file.exists:
        error(f"size file not found in {TYOS_BUILD_DIR.absolute}")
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


def gen_config_all():
    op = parse_arg("operation", "all")

    if op == "all" or op == "config_in":
        gen_config_in()
    if op == "all" or op == "config_out":
        gen_build_manifest()
        
        
        
@click.command(cls=GtrpalCommand, help="generates cmake config file from config.cmake inputs and build vars")
@click.option("--port", required=False, help="port being configured")
@click.pass_context
def pre_config(ctx, port: str):
    GtrpalCommand.default_cli_return_mode(False)
    result = gen_config_in()
    gen_build_manifest()
    if port:
        run_port_command(port, ctx)
    return result
    
    
@click.command(cls=GtrpalCommand, help="generates runtime t3_config_generated.h file by merging together default, port, module, and user configs.")
@click.option("--modules", "-m", required=True, help="comma separated list of modules to include in config_ext")
@click.option("--port", required=True, help="port to include in config_ext")
@click.option("--board", required=True, help="board code to search for board specific config files")
@click.option("--caps", required=False, help="comma separated list of OS/HAL CAPS to include in config_generated")
@click.option("--resx", required=False, help="comma separated list of RESX definitions to include in config_generated")
@click.option("--specs", required=False, help="comma separated list of BOARD_SPECS to include in config_generated")
# @click.option("--clear", "-c", is_flag=True, default=False, help="clear the build config file before writing")
@click.option("--add_inc", required=False, help="optional list of additional header files to include in config")
@click.pass_context
def post_config(ctx, modules: str, port: str, board: str, caps: str, resx: str, specs: str, add_inc: str):
    log("beginning post_config with args:")
    log(f"modules: {modules}")
    log(f"port: {port}")
    log(f"board: {board}")
    log(f"caps: {caps}")
    log(f"resx: {resx}")
    log(f"specs: {specs}")
    # log(f"clear: {clear}")
    log(f"add_inc: {add_inc}")
    gen_build_manifest(parse_list_arg(modules), 
        port, 
        board, 
        parse_list_arg(caps), 
        parse_list_arg(resx), 
        parse_list_arg(specs), 
        False)
    run_port_command(port, ctx)
    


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
    
    cmake_output_snippet = """[ 94%] Building ASM object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_float/float_common_m33.S.o
[ 95%] Building ASM object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_crt0/crt0.S.o
[ 96%] Building CXX object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_cxx_options/new_delete.cpp.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_atomic/atomic.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_printf/printf.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_standard_binary_info/standard_binary_info.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_clib_interface/newlib_interface.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_stdio/stdio.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_stdio_uart/stdio_uart.c.o
[ 96%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_async_context/async_context_threadsafe_background.c.o
[ 97%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_exception/exception.c.o
[ 97%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_async_context/async_context_base.c.o
[ 97%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_rand/rand.c.o
[ 98%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_unique_id/unique_id.c.o
[ 98%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_xip_cache/xip_cache.c.o
[ 98%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_flash/flash.c.o
[ 98%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_spi/spi.c.o
[ 98%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_dma/dma.c.o
[100%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/hardware_adc/adc.c.o
[100%] Building C object src/CMakeFiles/tyos.dir/ports/rp2/sdk/src/rp2_common/pico_multicore/multicore.c.o
[100%] Linking C executable tyos.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:      327956 B      4080 KB      7.85%
FLASH_PERSISTENT:           0 B        16 KB      0.00%
             RAM:       51804 B       512 KB      9.88%
       SCRATCH_X:          2 KB         4 KB     50.00%
       SCRATCH_Y:           0 B         4 KB      0.00%
[100%] Built target tyos
begin_section depth: 0"""

    __parse_cmake_output(cmake_output_snippet)



def generate_config_header():
    configurator = T3Configurator()
    modules = load_modules()

    if modules and len(modules) > 0: 
        for mod in modules:
            info(f"appending module config: {mod.name}")
            configurator.append_config_doc(mod.cfg)
            
    info("generating header file...")
    header_file = configurator.generate_t3_config_header()
    print(header_file)
    info("done")
    
    
if __name__ == "__main__":
    gen_config_in()
    gen_build_manifest()
    # gen_build_manifest(["srsense"], "rp2", "pico", [], [], [], True)
    