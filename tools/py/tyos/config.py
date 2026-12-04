import yaml
import json
from tyos.__init__ import *
from ty3.text import *
import click
from tyos.cmd import *
from tyos.vscode import *
from tyos.caps import *
from tyos.resx import *




CONFIG_IN_YAML_FILE = TYOS_CONFIG_DIR["t3/config.in.yaml"]
CFG_OPTION_PREFIX = "CFG_"



# TODO: not sure where to put this definition
class T3CompDef:
    def __init__(self, comp_def: str, value: Any = None, desc: str = None):
        if is_null_or_empty(comp_def):
            raise Exception("comp_def is required")

        if value is not None:
            self.__name = comp_def
            self.__value = value
        elif comp_def.find("=") >= 0:
            tokens = comp_def.split("=", 1)
            self.__name = tokens[0].strip()
            self.__value = tokens[1].strip()
        elif comp_def.find(" ") >= 0:
            tokens = comp_def.split(" ", 1)
            self.__name = tokens[0].strip()
            self.__value = tokens[1].strip()
        else:
            self.__name = comp_def
            self.__value = None

        self.__desc = desc if desc is not None else ""
    
    @property
    def name(self) -> str:
        return self.__name
    
    @property
    def value(self) -> Any | None:
        return self.__value

    @property
    def desc(self) -> str:
        return self.__desc



class T3ConfigType(Enum):
    BOOL = "bool"
    INT = "int"
    STR = "str"
    ENUM = "enum"
    DEF = "def"


class T3ConfigNode(yaml.YAMLObject):
    def __init__(self, name: str, parent: "T3ConfigNode" = None):
        self.__name = name
        self.__parent = parent

    @property
    def name(self) -> str:
        return self.__name

    @property
    def parent(self) -> "T3ConfigNode":
        return self.__parent
    
    @property
    def doc(self) -> "T3ConfigDoc":
        p = self.parent
        while p and p.parent:
            p = p.parent
        
        if p is not None and isinstance(p, T3ConfigDoc):
            return p
        
        return None

    def load_yaml(self, yml: dict):
        raise NotImplementedError("inheriting class must implement load_yaml")


class T3ConfigOption(T3ConfigNode):
    def __init__(self, name: str, parent: "T3ConfigSection", value_type: T3ConfigType = None, default_value: Any = None, desc: str = ""):
        super().__init__(name, parent)
        self.__type = value_type
        self.__enum_type = None
        self.__default_value = default_value
        self.__desc = desc
        self.__reqs: Caps = None
        self.__reqs_names: list[str] = None
        self.__depends: list[T3ConfigNode] = []
        self.__depends_names: list[str] = []
        self.__value = None
    
    @property
    def full_name(self) -> str:
        if self.parent:
            return self.parent.get_prefix(True) + self.name
        else:
            return self.name
        
    @property
    def section(self) -> "T3ConfigSection":
        if self.parent:
            return self.parent
        else:
            return None

    @property
    def value_type(self) -> T3ConfigType:
        return self.__type

    @property
    def default_value(self) -> Any:
        return self.__default_value

    @property
    def desc(self) -> str:
        return self.__desc
    
    @property
    def value(self):
        if self.__value is not None:
            return self.__value
        else:
            return self.__default_value
        
    @property
    def depends(self) -> list["T3ConfigNode"]:
        return self.__depends
    
    @property
    def has_value(self) -> bool:
        return self.__value is not None
    
    @property
    def has_default(self) -> bool:
        return self.__default_value is not None
    
    @property
    def enum_type(self):
        return self.__enum_type
    
    @property
    def is_enum(self):
        return self.value_type == T3ConfigType.ENUM

    def load_yaml(self, yml):
        self.__default_value = yml.get("default", self.__default_value)
        self.__desc = yml.get("desc", self.__desc)
        type = yml.get("type", self.__type)
        
        if type:
            type = str(type)
            if type.startswith("enum"):
                tokens = type.split(".")
                self.__type = T3ConfigType(tokens[0])
                self.__enum_type = tokens[1]
            else:
                self.__type = T3ConfigType(type)
        else:
            error(f"T3ConfigOption '{self.name}' is missing a type field")
        
        if "reqs" in yml:
            self.__reqs_names = []
            reqs = yml["reqs"]
            if isinstance(reqs, str):
                self.__reqs_names.append(reqs)
            elif isinstance(reqs, list):
                self.__reqs_names.extend(reqs)
            else:
                raise Exception(f"invalid reqs value for config option {self.name}, must be string or list of strings")
        
        depends = yml.get("depends", None)
        if depends:
            if isinstance(depends, str):
                self.__depends_names.append(depends)
            elif isinstance(depends, list):
                self.__depends_names.extend(depends)
            else:
                raise Exception(f"invalid depends value for config option {self.name}, must be string or list of strings")

        return self
    
    def add_dependency(self, node: "T3ConfigOption"):
        self.__depends.append(node)
        
    def load_dependencies(self):
        if self.doc is None:
            error("config doc is not set")
            return -1
        
        count = 0
        
        if self.__reqs_names is not None and len(self.__reqs_names) > 0:
            caps = Caps.load_caps_in()
            self.__reqs = Caps()
            for req in self.__reqs_names:
                cap = caps.find_cap(req)
                if cap is None:
                    error(f"failed to find required capability: {req}")
                else:
                    self.__reqs.append_cap(cap)
                    count += 1
            self.__reqs_names.clear()
            self.__reqs_names = None
        
        if self.__depends_names is not None and len(self.__depends_names) > 0:
            for d in self.__depends_names:
                opt = self.doc.get_option(d, recursive=True)
                if opt:
                    self.__depends.append(opt)
                    count += 1
                else:
                    error(f"failed to find dependency option: {d}")

            self.__depends_names.clear()
            self.__depends_names = None
            
        return count
        
    def set_value(self, value):
        if self.__value is not None:
            info(f"config option '{self.name}' value changing from '{self.__default_value}' to '{value}'")
        else:
            info(f"config option '{self.name}' value set to '{value}'")
        self.__value = value


class T3ConfigSection(T3ConfigNode):    
    def __init__(self, name: str, parent: "T3ConfigSection" = None):
        super().__init__(name, parent)
        self.__sections: dict[str, T3ConfigSection] = {}
        self.__options: dict[str, T3ConfigOption] = {}
        self.__desc: str = ""

    @property
    def sections(self) -> dict[str, "T3ConfigSection"]:
        return self.__sections
    
    @property
    def options(self) -> dict[str, T3ConfigOption]:
        return self.__options
    
    @property
    def desc(self) -> str:
        return self.__desc
    
    def get_prefix(self, upper: bool) -> str:
        names: list[str] = []
        current: T3ConfigNode | None = self
        while current:
            names.append(current.name.upper() if upper else current.name.lower())
            current = current.parent
            
        names.reverse()
        if upper:
            return "_".join(names) + "_"
        else:
            return ".".join(names) + "."

    def load_yaml(self, yml: dict):
        if not yml:
            return
        
        for key, value in yml.items():
            if key == "desc":
                self.__desc = value
            elif is_lower(key):
                section = T3ConfigSection(key, self)
                section.load_yaml(value)
                self.sections[key] = section
            elif is_upper(key):
                option = T3ConfigOption(key, self)
                option.load_yaml(value)
                self.options[key] = option
            else:
                raise Exception(f"invalid config key: {key}, must be all lower or upper case")
        return self
    
    def load_dependencies(self, recursive: bool = True):
        for _, opt in self.options.items():
            opt.load_dependencies()
        if recursive:
            for _, sect in self.sections.items():
                sect.load_dependencies(True)
    
    def add_option(self, name: str, value):
        self.options[name] = value
        
    def get_value(self, name: str, recursive=False, default=None):
        opt = self.get_option(name, recursive=recursive)
        if opt:
            return opt.value
        else:
            return default
        
    def get_option(self, name: str, recursive=False):
        opt: T3ConfigOption | None = None
        
        if name.startswith(CFG_OPTION_PREFIX):
            opts = where(self.options.values(), lambda o: o.full_name == name)
            if opts and len(opts) > 0:
                if len(opts) > 1:
                    warn(f"multiple config options found with name '{name}', returning first")
                opt = opts[0]
        else:
            opt = self.options.get(name, None)
            
        if not opt and recursive:
            for section in self.sections.values():
                opt = section.get_option(name, recursive=True)
                if opt:
                    break
        return opt

    def get_options_list(self, recursive: bool = False, only_modified: bool = False) -> list[T3ConfigOption]:
        opts = list(self.options.values())
        if recursive:
            for section in self.sections.values():
                opts.extend(section.get_options_list(True, only_modified))
        if only_modified:
            opts = [opt for opt in opts if opt.has_value]
        return opts

    def get_options_dict(self, recursive: bool = False, only_modified: bool = False, opts: dict[str, T3ConfigOption] = None) -> dict[str, T3ConfigOption]:
        if opts is None:
            opts = {}
        
        for opt in self.get_options_list(recursive=False, only_modified=only_modified):
            opts[opt.full_name] = opt
        
        if recursive:
            for sect in self.sections.values():
                sect.get_options_dict(recursive=True, only_modified=only_modified, opts=opts)
        return opts

    def find_section(self, name: str) -> "T3ConfigSection":
        if name in self.sections:
            return self.sections[name]
        else:
            for section in self.sections.values():
                found = section.find_section(name)
                if found:
                    return found
        return None
    
    def apply_cfg(self, cfg: "T3ConfigDoc", overwrite_modified: bool = False):
        if not cfg:
            return
        
        for opt in cfg.get_options_list(recursive=True, only_modified=True):
            cfg_opt = self.get_option(opt.full_name, recursive=True)
            if cfg_opt is not None:
                if not overwrite_modified and cfg_opt.has_value:
                    warn(f"config option '{opt.full_name}' already has a value '{cfg_opt.value}', not overwriting with '{opt.value}'")
                    continue
                log(f"applying config option '{opt.full_name}' value '{opt.value}'")
                opt.set_value(cfg_opt.value)
            else:
                warn(f"config option '{opt.full_name}' not found in section '{self.name}', creating new option")
                self.add_option(opt.name, opt.value)
        
        return self
    
    def apply_values(self, values: dict):
        if not values:
            return
        
        for key, value in values.items():
            key = str(key)
            if key.startswith(CFG_OPTION_PREFIX):
                # absolute config option at root level
                tokens = key.replace(self.get_prefix(True), "").lower().split("_")
                if len(tokens) < 2:
                    warn(f"invalid absolute config option name: {key}, must be in format CFG_SECTION_OPTION")
                    continue
                
                sect = self
                for _ in range(len(tokens) - 1):
                    token = tokens[0]
                    tmp = sect.find_section(token)
                    if tmp:
                        sect = tmp
                        tokens.pop(0)
                    else:
                        break
                opt_name = "_".join(tokens).upper()
                opt = sect.get_option(opt_name)
                if not opt:
                    warn(f"config option '{opt_name}' not found in section '{sect.name}', skipping")
                    continue         
                opt.set_value(value)
                continue
            elif is_lower(key):
                sect = self.find_section(key)
                if not sect:
                    warn(f"config section '{key}' not found, skipping")
                    continue
                sect.apply_values(value)
                continue
            elif is_upper(key):
                opt = self.get_option(key)

                if not opt:
                    warn(f"config option '{key}' not found in section '{self.name}', skipping")
                    continue
                opt.set_value(value)
                continue
            else:
                warn(f"config option or section '{key}' not found in section '{self.name}', skipping")
        return self
    
    def apply_values_file(self, cfg_file: PathType):
        cfg_file = path(cfg_file)
        if not cfg_file or not cfg_file.exists:
            raise Exception("config values file does not exist: " + str(cfg_file.absolute if cfg_file else "None"))
        
        with cfg_file.open_read() as f:
            if cfg_file.ext in (".yaml", ".yml"):
                cfg_doc = yaml.load(f, Loader=yaml.FullLoader)
            elif cfg_file.ext == ".json":
                cfg_doc = json.load(f)
            else:
                raise Exception("unsupported config file type: " + cfg_file.ext)

        if not cfg_doc:
            raise Exception("failed to parse config values file: " + str(cfg_file.absolute))
        
        cfg_root = None
        
        if "t3" in cfg_doc:
            if "cfg" in cfg_doc["t3"]:
                cfg_root = cfg_doc["t3"]["cfg"]
            else:
                raise Exception("invalid config values file, missing 'cfg' element")
        elif "cfg" in cfg_doc:
            cfg_root = cfg_doc["cfg"]
        else:
            raise Exception("invalid config values file, missing root 'cfg' or 't3' element")
        
        if cfg_root is not None:
            self.apply_values(cfg_root)
        return self
            
    

class T3ConfigDoc(T3ConfigSection):
    @staticmethod
    def default():
        return T3ConfigDoc(CONFIG_IN_YAML_FILE)
        
    def __init__(self, config_file: PathType = None, cfg_node = None, cfg_node_type: DataFileType = DataFileType.UNKNOWN):
        super().__init__("cfg", None)
        self.__sections: dict[str, T3ConfigSection] = {}

        if config_file:
            self.load(config_file)
        elif cfg_node:
            if cfg_node_type == DataFileType.UNKNOWN:
                error("cfg_node_type must be specified when cfg_node is provided")
            elif cfg_node_type == DataFileType.YAML:
                self.load_yaml(cfg_node)
            elif cfg_node_type == DataFileType.JSON:
                self.load_json(cfg_node)
            else:
                raise Exception("unsupported config node type: " + str(cfg_node_type))

    @property
    def sections(self) -> dict[str, T3ConfigSection]:
        return self.__sections
    
    def load(self, from_file: PathType):
        config_file = path(from_file)
        
        if config_file is None or not config_file.exists:
            raise Exception(f"module config file does not exist: {config_file}")

        if config_file.ext in (".yaml", ".yml"):
            self.load_yaml_file(config_file)
        elif config_file.ext == ".json":
            self.load_json_file(config_file)
        else:
            raise Exception("unsupported config file type: " + config_file.ext)
    
    def load_yaml(self, yml):
        for key, value in yml.items():
            section = self.find_section(key)
            if section:
                warn(f"config section '{key}' already exists, overwriting")
            section = T3ConfigSection(key, self)
            section.load_yaml(value)
            self.sections[key] = section
        
        self.load_dependencies()
        
        return self

    def load_yaml_file(self, config_file: PathNode):
        if not config_file or not config_file.exists:
            raise Exception("config file does not exist: " + str(config_file.absolute if config_file else "None"))
        
        with config_file.open_read() as f:
            cfg_yml = yaml.load(f, Loader=yaml.FullLoader)
        
        if not cfg_yml:
            raise Exception("failed to parse yaml config file: " + str(config_file.absolute))
        
        if not "cfg" in cfg_yml:
            raise Exception("invalid config file, missing root 'cfg' element: " + str(config_file.absolute))

        cfg_yml = cfg_yml["cfg"]

        return self.load_yaml(cfg_yml)
    
    def load_json_file(self, cfg_file: PathType):
        raise NotImplementedError("json config file loading not yet implemented")
    
    def load_json(self, jnode):
        raise NotImplementedError("json config loading not yet implemented")
    
    def load_json_file(self, config_file: PathNode):
        raise NotImplementedError("json config file loading not yet implemented")
        
    def __repr__(self):
        # return json.dumps(self)
        return yaml.dump(self, sort_keys=False)



@click.command(cls=GtrpalCommand, help="generates system config files from t3_config.yaml")
@click.pass_context
def tyos_gen_config(ctx):
    # TODO: this doesn't actually generate the config files, it just prints the default config
    # TODO: implement actual config file generation instead of just printing the default config
    cfg = T3ConfigDoc.default()
    print(cfg)
    return 0


if __name__ == "__main__":
    print(T3ConfigDoc.default())
    
    # run_cmd("pre_config", named_args=[("--port", "rp2")])
    # GtrpalCommand.default_cli_return_mode(False)
    # run_cmd("post_config", named_args=[("--modules", "/home/tye/src/digihell"), ("--port", "rp2"), 
    #                             ("--board", "rp2040")])

