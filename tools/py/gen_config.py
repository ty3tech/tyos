from __init__ import *

GENERATED_HEADER = "#pragma once\n\n/* GENERATED FILE - DO NOT EDIT */\n\n"


src_config_file = GTRPAL_DIR["src/common/inc/config.h"]
cmake_config_file = GTRPAL_DIR["cmake/config.cmake"]
config_out_file = GTRPAL_DIR["cmake/__generated/config.generated.cmake"]
config_def_file = GTRPAL_DIR["cmake/__generated/config_defaults.generated.cmake"]

def gen_cmake_config_in():
    def_values = {}
    
    if src_config_file.exists:
        for line in src_config_file.read_lines():
            if (line.startswith("#define CFG_")):
                line = line.replace("#define CFG_", "")
                tokens = line.split(" ")
                def_val = tokens[1]
                tokens = tokens[0].split("_")
                cfg_sect = tokens[0]
                cfg_name = "_".join(tokens[1:])
                
                if not cfg_sect in def_values:
                    def_values[cfg_sect] = {}
                
                def_values[cfg_sect][cfg_name] = def_val
        
    
    ext_out_file = GTRPAL_DIR["src/common/ext/t3/config.h"]
    ext_out_file.write(GENERATED_HEADER)
    
    out_text = ""
    def_text = 'beginsection("CMAKE_CONFIG_DEFAULTS")\n\n\n'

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
    def_text += '\n\nendsection("CMAKE_CONFIG_DEFAULTS")\n'
    config_def_file.write(def_text)
    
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
            if mod:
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
    
    log("copying config_ext to config_generated")
    ext_out_file.save_as(build_cfg_file, overwrite=True, keep_original=True)
    
    log("gen_build_config_out finished successfully")


if __name__ == "__main__":
    app_run(gen_cmake_config_in, 
            log_file = LOG_DUMP_FILE, 
            err_file = ERR_DUMP_FILE)