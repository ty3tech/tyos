from urllib import request
from gtrpal.__init__ import *
import click
from gtrpal.cmd import *
from gtrpal.port import run_port_command
from gtrpal.board import parse_board_code


GENERATED_HEADER = "#pragma once\n\n/* GENERATED FILE - DO NOT EDIT */\n\n"


cmake_config_file = GTRPAL_CMAKE_DIR["config.cmake"]
config_out_file = GTRPAL_CMAKE_DIR["__generated/config.generated.cmake"]
config_def_file = GTRPAL_CMAKE_DIR["__generated/config_defaults.generated.cmake"]

def __header_section_comment(title: str) -> str:
    return f"\n\n/******** [{title}] ********/\n\n"

def gen_cmake_config_in():
    # TODO: no longer taking default values from src t3_config.h, instead using cmake defaults
    # src_config_file = GTRPAL_DIR["src/common/inc/t3_config.h"]
    # def_values = {}
    
    # if src_config_file.exists:
    #     for line in src_config_file.read_lines():
    #         if (line.startswith("#define CFG_")):
    #             line = line.replace("#define CFG_", "")
    #             tokens = line.split(" ")
    #             def_val = tokens[1]
    #             tokens = tokens[0].split("_")
    #             cfg_sect = tokens[0]
    #             cfg_name = "_".join(tokens[1:])
                
    #             if not cfg_sect in def_values:
    #                 def_values[cfg_sect] = {}
                
    #             def_values[cfg_sect][cfg_name] = def_val
        
    
    ext_out_file = GTRPAL_DIR["src/common/ext/t3/t3_config.h"]
    ext_out_file.write(GENERATED_HEADER)
    
    out_text = ""
    # def_text = 'beginsection("CMAKE_CONFIG_DEFAULTS")\n\n\n'
    def_text = ""

    # t3_option(CFG_PORT_IMPL_SLEEP_MS "does port implement sleep_ms" "0")
    cfg_sect = ""

    if not cmake_config_file.exists:
        error(f"cmake config file not found: {cmake_config_file.absolute}")
        return 1

    log(f"reading cmake config file: {cmake_config_file.absolute}")
    for line in cmake_config_file.read_lines():
        if line.startswith("#!"):
            start = 2
            end = line.find("!#", start)
            cfg_sect = line[start:end].replace(" ", "")
            out_text += f"\n\n/*======== {cfg_sect} CONFIGS ========*/\n\n"
        elif line.startswith("t3_option"):
            start = line.find("(") + 1
            end = line.find(")", start)
            
            while line.find(")", end + 1) >= 0:
                end = line.find(")", end + 1)
                
            tokens = parse_tokens(line[start:end], [" "])
            # tokens = line[start:end].split(" ")
            var_name = tokens[0]
            var_type = tokens[1]
            
            var_default = tokens[2] if len(tokens) > 2 else ""
            # if cfg_sect in def_values and var_name in def_values[cfg_sect]:
            #     if var_default:
            #         warn(f"found default value for {cfg_sect}.{var_name} but default value is already set in src config.h")
            #     var_default = def_values[cfg_sect][var_name]
            #     if var_default:
            #         log(f"found default value for {cfg_sect}.{var_name}")
                
            var_desc = tokens[3] if len(tokens) > 3 else ""
            
            cfg_name = f"CFG_{cfg_sect}_{var_name}"
            
            def_type = "cmakedefine01" if var_type == "bool" else "cmakedefine"
            
            out_text += f"#ifndef {cfg_name}\n"
            out_text += f"/* [CFG_{cfg_sect}_{var_name}] */\n"
            
            if var_desc:
                out_text += f"/* {var_desc} */\n"
            
            if var_type.startswith("enum"):
                tokens = var_type.split(".")
                if len(tokens) > 1:
                    out_text += f"/* enum: {tokens[1]} */\n"
                    var_type = tokens[0]
            
            if var_default:
                out_text += f"/* default: {var_default} */\n"
            
            out_text += f"# {def_type} {cfg_name}"
            
            if var_type == "str":
                out_text += f" \"@{cfg_name}@\"\n"
            elif var_type == "int":
                out_text += f" @{cfg_name}@\n"
            elif var_type == "def" and var_default:
                out_text += f" @{cfg_name}@\n"
            elif var_type == "enum" and var_default:
                out_text += f" @{cfg_name}@\n"
            else:
                out_text += "\n"

            out_text += f"#endif\n\n"
            
            if var_default:
                if var_type == "bool":
                    def_text += f"set({cfg_name} {var_default} CACHE BOOL \"{var_desc if var_desc else '(no description)'}\")\n"
                elif var_type == "int" and var_default == "0":
                    def_text += f"set({cfg_name} OFF CACHE BOOL \"{var_desc if var_desc else '(no description)'}\")\n"
                else: 
                    def_text += f"set({cfg_name} \"{var_default}\" CACHE STRING \"{var_desc if var_desc else '(no description)'}\")\n"
            
    log("writing build_config file: " + config_out_file.absolute)
    config_out_file.write(out_text)
    log("writing build_defaults file: " + config_def_file.absolute)
    # def_text += '\n\nendsection("CMAKE_CONFIG_DEFAULTS")\n'
    config_def_file.write(def_text)
    
    log("finished successfully")
    return 0

def __add_config_file(title, ext_out_file, config_file, insert = False):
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



def gen_build_config_out(modules: list[str], port: str, board_code: str, caps: list[str], resx: list[str], specs: list[str], clear: bool):
    log("creating config.h template from t3_config_generated.h")
    template_file = GTRPAL_DIR["data/templates/t3_config.h"]
    generated_template_file = GTRPAL_DIR["data/templates/t3_config_generated.h"]
    build_cfg_file = GTRPAL_DIR["src/common/inc/t3_config_generated.h"]
    template_file.write(build_cfg_file.read_all())
    
    board = parse_board_code(board_code, port)

    # if modules is None or len(modules) == 0:
    #     modules = parse_arg("modules", "").split(",")

    # port = port if port else parse_arg("port")
    
    if not port:
        raise Exception("port not specified")
    
    # don't clear the file unless explicit, default values are written by cmake so it will
    # be cleared when cmake is run, just not when this script is run standalone
    if clear:
        log("clearing build config file")
        build_cfg_file.clear()
        build_cfg_file.write(generated_template_file.read_all())

    port_dir = GTRPAL_DIR[f"src/ports/{port}"]
    ext_out_file = GTRPAL_DIR["src/common/ext/t3/t3_config.h"]
    ext_out_file.write(generated_template_file.read_all())

    if modules and len(modules) > 0: 
        for mod in modules:
            if mod:
                mod_config_file = None
                if mod.find("=") >= 0:
                    # module is standalone and passed as NAME=DIR
                    mod_name, mod_dir = mod.split("=")
                    mod_config_file = GTRPAL_DIR[f"{mod_dir}/inc/t3/modules/{mod_name}/t3_config.h"]
                else:
                    mod_path = path(mod)
                    if mod_path.exists:
                        # module is path to a standalone module?
                        mod_config_file = mod_path.find_file("t3_config.h", find_multi=False, recursive=True)
                    else:
                        # module is a built-in module relative to src/modules?
                        mod_config_file = GTRPAL_DIR[f"src/modules/{mod}/inc/t3/modules/{mod}/t3_config.h"]
                
                if mod_config_file and mod_config_file.exists:
                    log(f"adding module t3_config.h from: {mod}")
                    __add_config_file(f"MODULE_{mod.replace('/', '_').upper()}", ext_out_file, mod_config_file)
                else:
                    warn(f"module does not exist: {mod}")
    else:
        log("creating module agnostic config_ext")
        
    search_paths = [port_dir["inc"], port_dir["src/inc/t3"]]
    
    config_files: list[PathNode] = port_dir.find_file("t3_config.h", find_multi=True)
    std_files: list[PathNode] = port_dir.find_file("t3_std.h", find_multi=True)
    
    def __add_config_if_exists(file: PathNode):
        if file and file.exists:
            config_files.append(file)
    
    if board and board.has_name:
        for name in board.names:
            __add_config_if_exists(port_dir[f"inc/boards/{name}.h"])
            __add_config_if_exists(port_dir[f"src/inc/t3/{port}/boards/{name}.h"])
    
    if len(config_files) == 0:
        warn(f"port config file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
    else:
        for config_file in config_files:
            if config_file:
                __add_config_file(f"PORT_{port.upper()}_{config_file.name_without_ext.upper()}", ext_out_file, config_file)
                
    __add_config_file("BUILD_DEFAULT", ext_out_file, build_cfg_file)
    log(f"finished writing config_ext file: {ext_out_file.absolute}")
    
    log("copying config_ext to config_generated")
    build_cfg_file = ext_out_file.save_as(build_cfg_file, overwrite=True, keep_original=True)
    # end of ext config file
    
    # begin os config_generated specific stuff
    # HAL_CAPS and OS_CAPS definitions
    # caps = parse_arg("caps", "")
    
    if caps:
        log(f"adding CAPS to config_generated: {caps}")
        
        caps_text = __header_section_comment("BEGIN CAPS DEFINITIONS")
        for cap in caps:
            caps_text += f"\n#define CAPS_{cap} 1"
            
        caps_text += __header_section_comment("END CAPS DEFINITIONS")
        build_cfg_file.insert(caps_text, line_index = 2)
    else:
        warn("no CAPS specified, skipping CAPS generation")
        
    if specs:
        verbose(f"adding BOARD_SPECS to config_generated: {specs}")
        specs_text = __header_section_comment("BEGIN BOARD_SPECS DEFINITIONS")
        for spec in specs:
            tokens = spec.split("=")
            if len(tokens) > 2:
                error(f"invalid spec format: {spec}")
            elif len(tokens) == 2:
                specs_text += f"\n#define {tokens[0]} {tokens[1]}"
            else:
                specs_text += f"\n#define {spec} 1"
        specs_text += __header_section_comment("END BOARD_SPECS DEFINITIONS")
        build_cfg_file.insert(specs_text, line_index = 2)
    else:
        warn("no BOARD_SPECS specified, skipping BOARD_SPECS generation")
        
    if resx:
        verbose(f"adding RESX to config_generated: {specs}")
        
        resx_text = __header_section_comment("BEGIN RESX DEFINITIONS")
        for res in resx:
            resx_text += f"\n#define {res} 1"
        resx_text += __header_section_comment("END RESX DEFINITIONS")
        build_cfg_file.insert(resx_text, line_index = 2)
        
    
    # std includes and defs
    if len(std_files) == 0:
        warn(f"port std file does not exist at any path:\n{str.join('  \n', [path(f).absolute for f in search_paths])}")
    else:
        log(f"adding std def files to config: {str.join('\n  ', [f.name for f in std_files])}")
        for std_file in std_files:
            __add_config_file(f"{std_file.name_without_ext.upper()} DEFS PORT_{port.upper()}", build_cfg_file, std_file, insert=True)
    
    log("gen_build_config_out finished successfully")


def gen_config_all():
    op = parse_arg("operation", "all")

    if op == "all" or op == "config_in":
        gen_cmake_config_in()
    if op == "all" or op == "config_out":
        gen_build_config_out()
        
        
        
@click.command(cls=GtrpalCommand, help="generates cmake config file from config.cmake inputs and build vars")
@click.option("--port", required=False, help="port being configured")
@click.pass_context
def pre_config(ctx, port: str):
    GtrpalCommand.default_cli_return_mode(False)
    result = gen_cmake_config_in()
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
    gen_build_config_out(parse_list_arg(modules), 
        port, 
        board, 
        parse_list_arg(caps), 
        parse_list_arg(resx), 
        parse_list_arg(specs), 
        False)
    run_port_command(port, ctx)


if __name__ == "__main__":
    run_cmd("pre_config", named_args=[("--port", "rp2")])
    # GtrpalCommand.default_cli_return_mode(False)
    # run_cmd("post_config", named_args=[("--modules", "/home/tye/src/digihell"), ("--port", "rp2"), 
    #                             ("--board", "rp2040")])

