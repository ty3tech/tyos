import random
from tyos.__init__ import *
from tyos.cmd import GtrpalCommand


if (TYOS_DIR is None):
    error("TYOS_DIR env var not set")
    exit(1)


def gen_id(id_name: str, id_len = 32, overwrite: bool = False):
    log("reading ids.txt")
    names = []
    ids = []
    ids_file = TYOS_DIR["data"]["ids.txt"]
    id = None
    
    for exid in ids_file.read_lines():
        kvp = exid.split("=")
        names.append(kvp[0])
        ids.append(kvp[1].strip("\n"))
        
        
    if (id_name is not None):
        overwrite_existing = id_name in names
            
        if overwrite_existing:
            if overwrite:
                log(f"id name {id_name} already exists, overwriting")
            else:
                error(f"id name {id_name} already exists and overwrite=0")
                exit(1)

        log(f"existing ids: {ids}")

        if (id_len % 8 != 0):
            error("id_len must be a multiple of 8 and less than or equal to 256")
            exit(1)
            
        chars = id_len // 4
        id = None

        while id is None or id in ids:
            id = "".join([random.choice("0123456789ABCDEF") for i in range(chars)])

        log(f"generated id: {id} ({id_len}bit)")

        if overwrite_existing:
            idx = names.index(id_name)
            ids[idx] = id
            if ids_file.replace_line(idx, f"{id_name}={id}"):
                log(f"id {id_name} replaced with {id}")
        else:
            names.append(id_name)
            ids.append(id)
            ids_file.append(f"{id_name}={id}\n")
            log(f"{id_name}={id} appended to ids.txt")
    else:
        info("name arg is required to generate a new id, regenerating id files only...")

    # re-generate ids.h
    log("re-generating ids.h and ids.c")

    template_h = TYOS_DIR["data"]["templates"]["ids.h"]
    template_c = TYOS_DIR["data"]["templates"]["ids.c"]
    ids_h = TYOS_DIR["src"]["common"]["inc"]["ids.h"]
    ids_c = TYOS_DIR["src"]["common"]["ids.c"]

    text_h = template_h.read_all()
    text_c = template_c.read_all()

    for i in range(len(names)):
        id = ids[i]
        id_len = len(id) * 4
        
        text_h += f"extern const id{id_len}_t {names[i]};\n"
        text_h += f"#define {names[i]}_VAL 0x{ids[i]}\n"
        text_c += f"const id{id_len}_t {names[i]} = {names[i]}_VAL;\n" # 0x{ids[i]};\n"
        # text_h += f"#define {names[i]} 0x{ids[i]}\n"
        
    ids_h.write(text_h)
    ids_c.write(text_c)

    info(f"successfully generated id {id_name}: {id}")

    return id


if __name__ == "__main__":
    id_name = parse_arg("id_name", None)

    if is_null_or_empty(id_name):
        error("id_name arg is required")
        exit(1)

    overwrite = bool(parse_arg("overwrite", False))
    id_len = int(parse_arg("id_len", 32))
    
    gen_id(id_name, id_len, overwrite)
    


@click.command(cls=GtrpalCommand)
@click.option("--id_name", required=True, default=None, is_flag=False,  help="the name of the module. this will be used to create the file structure and initial scaffolding.")
@click.option("--id_len", required=False, default=32, is_flag=False,  help="mod_root: enter the root directory to create the module within. this should be the target parent directory of the module, and a dir with the name of the module can not already exist there.")
@click.option("--overwrite", required=False, default=False, is_flag=True,  help="mod_root: enter the root directory to create the module within. this should be the target parent directory of the module, and a dir with the name of the module can not already exist there.")
@click.pass_context
def tyos_gen_id(ctx: click.Context, id_name: str, id_len: int, overwrite: bool):
    try:
        result = gen_id(id_name, id_len, overwrite)
        
        if result is not None:
            log(f"id successfully generated: {result}")
        else:
            error("id generation failed")
            exit(1)
    except Exception as ex:
        error(f"id generation failed: {ex}")
        exit(1)