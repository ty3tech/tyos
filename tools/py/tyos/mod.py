from os import PathLike
from tyos.__init__ import *
from tyos.cmd import GtrpalCommand


def create_module(name: str, root_dir: PathLike = None, gen_id: bool = True) -> PathNode | None:
    if root_dir is None:
        root_dir = T3_DIR
    else:
        root_dir = path(root_dir)

    mod_root = root_dir[name]
    
    if mod_root.exists:
        error(f"module path: {mod_root} already exists")
        return None
    
    template = TYOS_TEMPLATES_DIR["module_template"]
    template.copy_to(mod_root, overwrite=False, recursive=True, keep_root_dir=False)

    for node, _ in mod_root.walk(ignore=[".gitignore"]):
        info(f"processing node: {node}")
        if node.is_file:
            text = node.read_all()
            text = text.replace("template", name)
            text = text.replace("TEMPLATE", name.upper())
            node.write(text)

            if node.name == "template.c":
                node.rename(f"{name}.c")

    inc_dir = mod_root["src/inc/t3/modules/TEMPLATE"]
    
    if inc_dir.exists:
        inc_dir.rename(name)
    else:
        error(f"unable to locate src/inc/t3/modules/TEMPLATE in new module at {mod_root}")

    if gen_id:
        id_name = f"ID_MOD_{name.upper()}"
        info(f"generating new unique id: {id_name}")
        from tyos.gen_id import gen_id as _gen_id
        _gen_id(id_name)

    return mod_root



@click.command(cls=GtrpalCommand)
@click.argument("name", required=True, default=None)
@click.option("--root_dir", required=False, default=None, is_flag=False,  help="mod_root: enter the root directory to create the module within. this should be the target parent directory of the module, and a dir with the name of the module can not already exist there.")
@click.option("--gen_id", required=False, default=True, is_flag=True,  help="generate a new unique identifier for the module.")
@click.pass_context
def tyos_mod_create(ctx: click.Context, name: str, root_dir: str | None, gen_id: bool):
    try:
        result = create_module(name, root_dir, gen_id)
        
        if result is not None:
            log(f"module successfully created at: {result}")
        else:
            error("module creation failed")
            exit(1)
    except Exception as ex:
        error(f"module creation failed: {ex}")
        exit(1)


if __name__ == "__main__":
    try:
        mod_name = parse_arg("name")
        
        if is_null_or_empty(mod_name):
            error("name arg is required")
            exit(1)
            
        root_dir = parse_arg("root_dir", None)
        gen_id = parse_arg("gen_id", True)
        
        if not is_null_or_empty(root_dir):
            root_dir = path(root_dir)

        result = create_module(mod_name, root_dir, gen_id)
        
        if result is not None:
            if root_dir is not None and result.absolute != root_dir.absolute:
                error(f"module creation failed: {mod_name} at {root_dir} - result dir is: {result}")
            else:
                log(f"module successfully at: {result}")
    except Exception as ex:
        error(f"module creation failed: {ex}")
        exit(1)