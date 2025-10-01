from os import PathLike
from tyos.__init__ import *
from tyos.cmd import GtrpalCommand
from tyos.config import *


class T3Module:
    def __init__(self, mod_dir: PathType, cfg_file: PathLike = None):
        if mod_dir is None:
            raise Exception("mod_dir is required")
        
        # super().__init__("t3")
        self.cfg: T3Config = T3Config.default()
        self.resx = []
        self.caps = []

        mod_dir = path(mod_dir)
        self.name = mod_dir.name
        self.path = mod_dir
        self.cfg_file = cfg_file
        
        if self.cfg_file is None:
            self.cfg_file = mod_dir["t3_mod.yaml"]

        if self.cfg_file is not None and self.cfg_file.exists:
            self.load_config(self.cfg_file)
        else:
            warn(f"module '{self.name}' config file does not exist: {self.cfg_file}, loading empty config")

    def load_config(self, cfg_file: PathType = None):
        if cfg_file is None:
            cfg_file = self.cfg_file
        if cfg_file is None:
            raise Exception("cfg_file is required")
        
        config_file = path(cfg_file)
        
        if config_file is None or not config_file.exists:
            raise Exception(f"module config file does not exist: {config_file}")
        
        if config_file.ext in (".yaml", ".yml"):
            self.load_yaml_file(config_file)
        elif config_file.ext == ".json":
            self.load_json_file(config_file)
        else:
            raise Exception("unsupported module config file type: " + config_file.ext)
        
    def load_yaml(self, yml):
        if not "t3" in yml:
            raise Exception("invalid module config, missing root 't3' element")

        if not "cfg" in yml["t3"]:
            raise Exception("invalid module config, missing 'cfg' element")
        else:
            self.cfg.apply_values(yml["t3"]["cfg"])
        
        return self

    def load_yaml_file(self, config_file: PathNode):
        if not config_file or not config_file.exists:
            raise Exception("config file does not exist: " + str(config_file.absolute if config_file else "None"))
        
        with config_file.open_read() as f:
            cfg_yml = yaml.load(f, Loader=yaml.FullLoader)
        
        if not cfg_yml:
            raise Exception("failed to parse yaml config file: " + str(config_file.absolute))
        
        return self.load_yaml(cfg_yml)
    
    def load_json_file(self, config_file: PathNode):
        raise NotImplementedError("json config file loading not yet implemented")
    
    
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


def load_modules(mods: list[str] = None):
    vscode_settings = VSCodeSettings(raise_errors=False).load_all_settings(mods)
    loaded_mods: list[T3Module] = []
    
    if mods is None or len(mods) == 0:
        mods = vscode_settings.get_array("t3.modulesIncluded")
        if mods is not None and isinstance(mods, list):
            mods = [str(m) for m in mods if isinstance(m, str)]
    
    if mods is None or len(mods) == 0:
        warn("no modules specified to load")
        return loaded_mods
    
    mod_paths = vscode_settings.get_array("t3.modulesPaths")

    for mod in mods:
        mod_cfg = None
        for mod_path in mod_paths:
            mod_root = path(mod_path)[mod]
            if not mod_root.exists:
                continue
            # mod_cfg_file = path(mod_path)[mod]["t3_config.yaml"]
            # if mod_cfg_file.exists:
            info(f"loading module {mod} from {mod_root.absolute}")
            try:
                mod_cfg = T3Module(mod_root)
            except Exception as e:
                error(f"failed to load module config for {mod} from {mod_root.absolute}: {e}")
        if mod_cfg is None:
            error(f"failed to find module config for {mod} in any of the module paths: {str.join(', ', mod_paths)}")
        else:
            loaded_mods.append(mod_cfg)
            
    return loaded_mods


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
        mods = load_modules()
        for mod in mods:
            log(f"loaded module: {mod.name} at {mod.path}")
        
        
        # mod_name = parse_arg("name")
        
        # if is_null_or_empty(mod_name):
        #     error("name arg is required")
        #     exit(1)
            
        # root_dir = parse_arg("root_dir", None)
        # gen_id = parse_arg("gen_id", True)
        
        # if not is_null_or_empty(root_dir):
        #     root_dir = path(root_dir)

        # result = create_module(mod_name, root_dir, gen_id)
        
        # if result is not None:
        #     if root_dir is not None and result.absolute != root_dir.absolute:
        #         error(f"module creation failed: {mod_name} at {root_dir} - result dir is: {result}")
        #     else:
        #         log(f"module successfully at: {result}")
    except Exception as ex:
        error(f"module creation failed: {ex}")
        exit(1)