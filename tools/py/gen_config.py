from __init__ import *


cmake_config_file = GTRPAL_DIR["cmake/config.cmake"]
config_out_file = GTRPAL_DIR["cmake/config_build.h.in"]

def gen_cmake_config_in():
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


if __name__ == "__main__":
    gen_cmake_config_in()