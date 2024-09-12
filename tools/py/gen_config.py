from __init__ import *

GENERATED_HEADER = "#pragma once\n\n/* GENERATED FILE - DO NOT EDIT */\n\n"


cmake_config_file = GTRPAL_DIR["cmake/config.cmake"]
config_out_file = GTRPAL_DIR["cmake/config_generated.h.in"]

def gen_cmake_config_in():
    # ensure any generated files/directories exist so that compilation won't fail
    ext_out_file = GTRPAL_DIR["src/common/ext/t3/config.h"]
    ext_out_file.write(GENERATED_HEADER)
    
    out_text = ""

    # t3_option(CFG_PORT_IMPL_SLEEP_MS "does port implement sleep_ms" "0")
    cfg_sect = ""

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
            tokens = parse_tokens(line[start:end])
            # tokens = line[start:end].split(" ")
            var_name = tokens[0]
            var_type = tokens[1]
            var_default = tokens[2] if len(tokens) > 2 else ""
            var_desc = tokens[3] if len(tokens) > 3 else ""
            
            cfg_name = f"CFG_{cfg_sect}_{var_name}"
            
            def_type = "cmakedefine01" if var_type == "bool" else "cmakedefine"
            
            out_text += f"#ifndef {cfg_name}\n"
            out_text += f"/* [CFG_{cfg_sect}_{var_name}] */\n"
            
            if var_desc:
                out_text += f"/* {var_desc} */\n"
            
            if var_default:
                out_text += f"/* default: {var_default} */\n"
            
            out_text += f"# {def_type} {cfg_name}"
            
            if var_type == "str":
                out_text += f" \"@{cfg_name}@\"\n"
            elif var_type == "int":
                out_text += f" @{cfg_name}@\n"
            elif var_type == "def" and var_default:
                out_text += f" @{cfg_name}@\n"
            else:
                out_text += "\n"

            out_text += f"#endif\n\n"
            
    log("writing build_config file: " + config_out_file.absolute)
    config_out_file.write(out_text)

    log("finished successfully")


def __add_config_file(title, ext_out_file, config_file):
    if config_file.exists:
        log(f"adding config.h from: {config_file.absolute}")
        cfg = f"/*======== [{title}_CONFIG.h] ========*/\n\n"
        cfg += config_file.read_all().replace("#pragma once", "")
        cfg += "\n\n"
        
        ext_out_file.append(cfg)
    else:
        warn("config file does not exist: " + config_file.absolute)


def gen_build_config_out(modules: list[str] = None, port: str = None):
    log("creating config.h template from config_generated.h")
    template_file = GTRPAL_DIR["data/templates/config.h"]
    build_cfg_file = GTRPAL_DIR["src/common/inc/config_generated.h"]
    template_file.write(build_cfg_file.read_all())

    if modules is None or len(modules) == 0:
        modules = parse_arg("modules", "").split(",")

    port = port if port else parse_arg("port")

    ext_out_file = GTRPAL_DIR["src/common/ext/t3/config.h"]
    ext_out_file.write("#pragma once\n\n")

    if modules and len(modules) > 0: 
        for mod in modules:
            log(f"adding module config.h from: {mod}")
            mod_config_file = GTRPAL_DIR[f"src/modules/{mod}/inc/t3/modules/{mod}/config.h"]
            
            if mod_config_file.exists:
                __add_config_file(f"MODULE_{mod.replace('/', '_').upper()}", ext_out_file, mod_config_file)
            else:
                warn("module config file does not exist: " + mod_config_file.absolute)
    else:
        log("creating module agnostic config_ext")
        
    port_config_file = GTRPAL_DIR[f"src/ports/{port}/src/inc/t3/{port}/config.h"]
        
    if port_config_file.exists:
        __add_config_file(f"PORT_{port.upper()}", ext_out_file, port_config_file)
    else:
        warn("port config file does not exist: " + port_config_file.absolute)
        
    __add_config_file("BUILD_DEFAULT", ext_out_file, build_cfg_file)
    
    log(f"finished writing config_ext file: {ext_out_file.absolute}")


if __name__ == "__main__":
    gen_cmake_config_in() 