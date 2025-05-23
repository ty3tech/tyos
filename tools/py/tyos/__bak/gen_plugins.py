from __init__ import *

print("entered gen_plugins")

from __init__ import *

src_dir = path("/home/tye/src/tyos/src/os")
# out_dir = path(get_arg(0, "/home/tye/src/tyos/src"))
out_dir = path(parse_arg("out_dir", "/home/tye/src/tyos/src"))
plugins = parse_arg("plugins", "rando")

log(out_dir)
log(plugins)

file = src_dir.create_file("plugins.c")
text = ""


#for (plugin in plugins.split())