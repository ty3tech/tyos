import random
from gtrpal.__init__ import *


if (GTRPAL_DIR is None):
    error("GTRPAL_DIR env var not set")
    exit(1)

id_name = parse_arg("id_name", None)
overwrite = bool(parse_arg("overwrite", False))

log("reading ids.txt")
names = []
ids = []
ids_file = GTRPAL_DIR["data"]["ids.txt"]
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

    id_len = int(parse_arg("id_len", 32))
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

template_h = GTRPAL_DIR["data"]["templates"]["ids.h"]
template_c = GTRPAL_DIR["data"]["templates"]["ids.c"]
ids_h = GTRPAL_DIR["src"]["common"]["inc"]["ids.h"]
ids_c = GTRPAL_DIR["src"]["common"]["ids.c"]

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

log("done")