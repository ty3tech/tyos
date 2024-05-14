import random
from __init__ import *

gtrpal_dir = path(os.environ["GTRPAL_DIR"])

if (gtrpal_dir is None):
    error("GTRPAL_DIR env var not set")
    exit(1)

id_name = parse_arg("id_name", None)
overwrite = bool(parse_arg("overwrite", False))

if (id_name is None):
    error("name arg is required")
    exit(1)

log("reading ids.txt")
names = []
ids = []
ids_file = gtrpal_dir["data"]["ids.txt"]
for exid in ids_file.read_lines():
    kvp = exid.split("=")
    names.append(kvp[0])
    ids.append(kvp[1].strip("\n"))
    
overwrite_existing = id_name in names
    
if overwrite_existing:
    if overwrite:
        log(f"id name {id_name} already exists, overwriting")
    else:
        error(f"id name {id_name} already exists and overwrite=0")
        exit(1)

log(f"existing ids: {ids}")

id_len = int(parse_arg("id_len", 32))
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


# re-generate ids.h
log("re-generating ids.h")

template = gtrpal_dir["data"]["templates"]["ids.h"]
ids_h = gtrpal_dir["src"]["ids.h"]

text = template.read_all()

for i in range(len(names)):
    text += f"#define {names[i]} 0x{ids[i]}\n"
    
ids_h.write(text)

log("done")