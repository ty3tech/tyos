from tyos import vscode
from tyos.__init__ import *
from ty3.text import *
import click
from tyos.cmd import *
from tyos.port import *
from tyos.vscode import *
from tyos.config import *
from tyos.caps import *
from tyos.resx import *
import yaml
import json



class T3ConfiguratorOrder(Enum):
    ASC = "asc"
    DESC = "desc"
    
    
class T3ManifestType(Enum):
    MOD = "mod"
    PORT = "port"
    LIB = "lib"
    APP = "app"
    FW = "fw"
    USR = "usr"
    UNKNOWN = "unknown"
    
    
class T3Manifest:
    def __init__(self, file_path: PathType = None):
        self.__name: str = None
        self.__version: str = None
        self.__author: str = None
        self.__desc: str = None
        self.__port: str = None
        self.__type: T3ManifestType = T3ManifestType.UNKNOWN
        self.__inherits: list[T3Manifest] = []
        self.__components: list[T3Component] = []
        self.__includes: list[T3Manifest] = []
        self.__cfg: T3ConfigDoc = None
        self.__caps: Caps = None
        self.__reqs: Caps = None
        self.__resx: T3ResxDoc = None
        self.__specs: T3PortSpecs = None
        self.__defs: list[T3CompDef] = []
        self.__file_path = path(file_path)
        self.__is_loaded = False
        
        if self.file_path is not None:
            self.load_file(file_path)
            
    @property
    def file_path(self) -> PathNode:
        return self.__file_path
    
    @property
    def type(self) -> T3ManifestType:
        return self.__type
    
    @property
    def name(self) -> str:
        return self.__name
    
    @property
    def version(self) -> str:
        return self.__version
    
    @property
    def author(self) -> str:
        return self.__author
    
    @property
    def desc(self) -> str:
        return self.__desc

    @property
    def port(self) -> str:
        return self.__port
    
    @property
    def inherits(self) -> list["T3Manifest"]:
        return self.__inherits

    @property
    def cfg(self) -> T3ConfigDoc:
        return self.__cfg
    
    @property
    def caps(self) -> Caps:
        return self.__caps
    
    @property
    def reqs(self) -> Caps:
        return self.__reqs

    @property
    def resx(self) -> T3ResxDoc:
        return self.__resx
    
    @property
    def specs(self) -> T3PortSpecs:
        return self.__specs
    
    @property
    def defs(self) -> list[T3CompDef]:
        return self.__defs

    @property
    def is_loaded(self) -> bool:
        return self.__is_loaded
    
    def load_file(self, file_path: PathType):
        file = path(file_path)
        if not file or not file.exists:
            raise Exception("manifest file does not exist: " + str(file.absolute if file else "None"))

        self.__file_path = file
        manifest, datatype = file.load_data_doc()
        
        if not manifest:
            raise Exception("failed to load manifest file: " + str(file.absolute))

        if self.is_loaded:
            warn(f"manifest {self.name} is already loaded, reloading from file: " + str(file.absolute))

        if datatype == DataFileType.YAML:
            self.load_yaml(manifest)
        elif datatype == DataFileType.JSON:
            self.load_json(manifest)
        else:
            raise Exception("unsupported manifest file type: " + str(file.ext))
        
        return self.is_loaded

    def __load_caps_node(self, caps_node, is_reqs: bool):
        caps_in = Caps.load_caps_in()
        caps_out: Caps = None
        if isinstance(caps_node, dict):
            hw_caps, hal_caps, os_caps = [], [], []
            if "hw" in caps_node:
                hw_caps = caps_in.find_caps(caps_node["hw"], T3CapsType.HW)
            if "hal" in caps_node:
                hal_caps = caps_in.find_caps(caps_node["hal"], T3CapsType.HAL)
            if "os" in caps_node:
                os_caps = caps_in.find_caps(caps_node["os"], T3CapsType.OS)
            if len(hw_caps) == 0 and len(hal_caps) == 0 and len(os_caps) == 0:
                error("no valid caps found in manifest")
            else:
                caps_out = Caps(hw_caps=hw_caps, hal_caps=hal_caps, os_caps=os_caps)
        elif isinstance(caps_node, list):
            caps = caps_in.find_caps(caps_node)
            hw_caps, hal_caps, os_caps = Caps.group_caps(caps)
            if len(hw_caps) == 0 and len(hal_caps) == 0 and len(os_caps) == 0:
                error("no valid caps found in manifest")
            else:
                caps_out = Caps(hw_caps=hw_caps, hal_caps=hal_caps, os_caps=os_caps)
        else:
            raise Exception("invalid caps node in manifest, must be a list")
        
        # if caps_out is not None and is_reqs:
        caps_out.create_implicit_caps()
        
        return caps_out
        

    def load_json(self, json):
        raise Exception("T3Manifest.load_json() not implemented")

    def load_yaml(self, yml):
        if not yml:
            raise Exception("invalid yaml manifest data, None")
        
        if not "t3" in yml:
            raise Exception("invalid manifest data, missing 't3' root element")

        manifest = yml["t3"]

        self.__type = T3ManifestType(manifest.get("type", "unknown").lower())
        self.__name = manifest.get("name", None)
        self.__version = manifest.get("version", None)
        self.__author = manifest.get("author", None)
        self.__desc = manifest.get("desc", None)
        self.__port = manifest.get("port", None)
        
        if is_null_or_empty(self.name):
            if self.file_path is None:
                raise Exception("manifest name is required, and file path is not set")
            self.__name = self.file_path.name_without_ext

        self.__cfg = T3ConfigDoc.default()
        
        if "inherits" in manifest:
            inherits = manifest["inherits"]
            inherits_files: list[str] = []
            if isinstance(inherits, list):
                for inherit in inherits:
                    inherits_files.append(inherit)
            elif isinstance(inherits, str):
                inherits_files.append(inherits)
            else:
                raise Exception("invalid inherits node in manifest, must be a list or string")
            
            # TODO: load inherited manifests and merge cfg, caps, resx, etc.
            # this manifest should override any inherited values
            
            for inherit_path in inherits_files:
                inherits_file = path(inherit_path)
                if inherits_file is None or not inherits_file.exists:
                    if self.file_path is not None and self.file_path.parent is not None:
                        inherits_file = self.file_path.parent[inherit_path]
                    
                if inherits_file is None or not inherits_file.exists:
                    inherits_file = TYOS_DIR[inherit_path]
                    
                if inherits_file is None or not inherits_file.exists:
                    raise Exception("inherited manifest file does not exist at any known location: " + str(inherit_path))
                    
                inherit_manifest = T3Manifest(inherits_file)

                if inherit_manifest is not None and inherit_manifest.is_loaded:
                    self.inherit_from(inherit_manifest)
                else:
                    raise Exception("failed to load inherited manifest: " + str(inherit_path.absolute if inherit_path else "None"))

        if "cfg" in manifest:
            cfg_node = manifest["cfg"]
            self.__cfg.apply_values(cfg_node)

        if "caps" in manifest:
            caps_node = manifest["caps"]
            self.__caps = self.__load_caps_node(caps_node, False)
            
        if "reqs" in manifest:
            reqs_node = manifest["reqs"]
            self.__reqs = self.__load_caps_node(reqs_node, True)

        if "resx" in manifest:
            if not self.__resx:
                self.__resx = T3ResxDoc()
            resx_node = manifest.get("resx", None)
            if resx_node:
                resx_in = T3ResxDoc.load_resx_in()
                if isinstance(resx_node, list):
                    resxs = resx_in.find_resxs(resx_node)
                    self.__resx.add_resxs(list(filter(lambda r: r is not None, resxs)))
                elif isinstance(resx_node, dict):
                    raise NotImplementedError("loading resx from dict not implemented yet")
                else:
                    raise Exception("invalid resx node in manifest, must be a list or dict")
        
        if "specs" in manifest:
            specs_node = manifest.get("specs", None)
            if specs_node:
                if is_null_or_empty(self.port):
                    raise Exception("port is required to load specs from manifest")
                
                if self.__specs is None:
                    self.__specs = T3PortSpecs(self.port)

                if isinstance(specs_node, dict):
                    for spec_name, spec_value in specs_node.items():
                        self.__specs.add_spec(T3PortSpec(self.port, spec_name, spec_value))
                        
                        # if isinstance(spec_value, int) or isinstance(spec_value, str):
                        #     self.__specs.add_spec(T3PortSpec(self.port, spec_name, str(spec_value)))
                        # else:
                        #     raise Exception(f"invalid spec value type for '{spec_name}', must be int or str")
                elif isinstance(specs_node, list):
                    for spec_node in specs_node:
                        if isinstance(spec_node, dict) and "name" in spec_node and "value" in spec_node:
                            name = spec_node["name"]
                            value = spec_node["value"]
                            desc = spec_node.get("desc", None)
                            self.__specs.add_spec(T3PortSpec(self.port, name, value=value, desc=desc))
                        elif isinstance(spec_node, str):
                            self.__specs.add_spec(T3PortSpec(self.port, spec_node))
                        else:
                            raise Exception("invalid spec node in manifest, must be a dict with 'name' and 'value'")
                else:
                    raise Exception("invalid specs node in manifest, must be a dict")
        
        if "defs" in manifest:
            defs_node = manifest.get("defs", None)
            if defs_node:
                if isinstance(defs_node, dict):
                    self.__defs = []
                    for name, value in defs_node.items():
                        if isinstance(value, dict):
                            desc = value.get("desc", None)
                            val = value.get("value", None)
                            self.__defs.append(T3CompDef(name, value=val, desc=desc))
                        elif isinstance(value, str):
                            self.__defs.append(T3CompDef(name, value=value))
                        else:
                            raise Exception(f"invalid def value type for '{name}', must be str")
                if isinstance(defs_node, list):
                    for def_node in defs_node:
                        if isinstance(def_node, dict) and "name" in def_node and "value" in def_node:
                            name = def_node["name"]
                            value = def_node["value"]
                            desc = def_node.get("desc", None)
                            self.__defs.append(T3CompDef(name, value=value, desc=desc))
                        elif isinstance(def_node, str):
                            self.__defs.append(T3CompDef(def_node, None))
                        else:
                            raise Exception("invalid def node in manifest, must be a dict with 'name' and 'value'")
                else:
                    raise Exception("invalid defs node in manifest, must be a list")
        
        self.__is_loaded = True
        return True
    
    def inherit_from(self, parent: "T3Manifest"):
        if not parent or not parent.is_loaded:
            raise Exception("invalid parent manifest to inherit from")

        self.__inherits.append(parent)
        
        if is_null_or_empty(self.port) and not is_null_or_empty(parent.port):
            self.__port = parent.port
        if is_null_or_empty(self.author) and not is_null_or_empty(parent.author):
            self.__author = parent.author
        if is_null_or_empty(self.desc) and not is_null_or_empty(parent.desc):
            self.__desc = parent.desc
        if is_null_or_empty(self.version) and not is_null_or_empty(parent.version):
            self.__version = parent.version

        if parent.cfg:
            self.__cfg.apply_cfg(parent.cfg, overwrite_modified=False)
        if parent.caps:
            if self.__caps:
                self.__caps = Caps.merge_caps([self.__caps, parent.caps])
            else:
                self.__caps = parent.caps.clone()
        if parent.resx:
            if self.__resx:
                self.__resx.add_resxs(list(parent.resx.all_dict.values()))
            else:
                self.__resx = parent.resx.clone()
        if parent.specs:
            if self.__specs is None:
                self.__specs = T3PortSpecs(parent.specs.port)
            self.__specs.merge_specs(parent.specs)
        if parent.defs:
            for d in parent.defs:
                if not any(existing_def.name == d.name for existing_def in self.__defs):
                    self.__defs.append(d)


def _header_section_comment(title: str) -> str:
    return f"\n\n/******** [{title}] ********/\n"


class T3Configurator:
    def __init__(self):
        self.__configs: list[T3ConfigDoc] = []
        self.__manifests: list[T3Manifest] = []
        self.__specs: T3PortSpecs = None
        self.__defs: list[T3CompDef] = []
        self.__header_files: list[(str, PathNode, bool)] = []
        self.order = T3ConfiguratorOrder.ASC

    @property
    def manifests(self) -> list[T3Manifest]:
        return self.__manifests
    
    @property
    def configs(self) -> list[T3ConfigDoc]:
        return self.__configs

    @property
    def specs(self) -> T3PortSpecs:
        return self.__specs

    @property
    def defs(self) -> list[T3CompDef]:
        return self.__defs

    def append_manifest(self, doc: T3Manifest):
        self.__manifests.append(doc)
            
    def prepend_manifest(self, doc: T3Manifest):
        self.__manifests.insert(0, doc)
        
    def insert_manifest(self, index: int, doc: T3Manifest):
        self.__manifests.insert(index, doc)
                
    def append_config_doc(self, doc: T3ConfigDoc):
        self.__configs.append(doc)
    
    def prepend_config_doc(self, doc: T3ConfigDoc):
        self.__configs.insert(0, doc)
        
    def insert_config_doc(self, index: int, doc: T3ConfigDoc):
        self.__configs.insert(index, doc)
        
    def append_spec(self, spec: T3PortSpec | str, port: str = None):
        if isinstance(spec, str):
            self.__specs.add_spec(T3PortSpec(port, spec))
        elif isinstance(spec, T3PortSpec):
            self.__specs.add_spec(spec)
        else:
            raise TypeError("spec must be a str or T3PortSpec")

    def append_specs(self, specs: T3PortSpec | T3PortSpecs | list[str], port: str = None):
        if self.__specs is None:
            if is_null_or_empty(port):
                raise Exception(f"port is required to add specs")
            self.__specs = T3PortSpecs(port)
        elif self.__specs.port is not None and self.__specs.port != port:
            raise Exception("port mismatch, configurator already has specs for port: " + self.__specs.port)
        
        if isinstance(specs, T3PortSpec):
            self.__specs.add_spec(specs)
        elif isinstance(specs, T3PortSpecs):
            self.__specs.add_specs(specs)
        elif isinstance(specs, list):
            for spec in specs:
                self.append_spec(spec, port)
        else:
            raise TypeError("specs must be a str or list of str")

    def append_comp_def(self, comp_def: T3CompDef | str):
        if isinstance(comp_def, str):
            self.__defs.append(T3CompDef(comp_def))
        elif isinstance(comp_def, T3CompDef):
            self.__defs.append(comp_def)
        else:
            raise TypeError("spec must be a str or T3PortSpec")
        
    def append_comp_defs(self, comp_defs: T3CompDef | list[str]):
        if isinstance(comp_defs, T3CompDef):
            self.__defs.append(comp_defs)
        elif isinstance(comp_defs, list):
            for comp_def in comp_defs:
                self.append_comp_def(comp_def)
        else:
            raise TypeError("comp_defs must be a str or list of str")

    def prepend_header_file(self, title: str, file: PathType, ext: bool = True):
        p = path(file)
        if not p or not p.exists:
            raise Exception("header file does not exist: " + str(p.absolute if p else "None"))
        self.__header_files.insert(0, (title, p, ext))

    def append_header_file(self, title: str, file: PathType, ext: bool = True):
        p = path(file)
        if not p or not p.exists:
            raise Exception("header file does not exist: " + str(p.absolute if p else "None"))
        self.__header_files.append((title, p, ext))

    def __generate_header_template(self):
        generated_template_file = TYOS_DIR["data/templates/t3_config_generated.h"]
        if not generated_template_file or not generated_template_file.exists:
            raise Exception("generated template file does not exist: " + str(generated_template_file.absolute if generated_template_file else "None"))
        
        return generated_template_file.read_all()

    def generate_t3_config_header(self) -> str:
        if len(self.__manifests) == 0 and len(self.__configs) == 0:
            raise Exception("no manifests or config docs to generate header from")
        
        # self.verify_reqs()

        header = self.__generate_header_template()
        header += self.__generate_t3_header_files(for_ext=False)
        header += self.__generate_t3_header_cfg()
        header += self.__generate_t3_header_caps()
        header += self.__generate_t3_header_resx()
        header += self.__generate_t3_header_specs()
        header += self.__generate_t3_header_defs()
        
        return header

    def generate_t3_ext_header(self) -> str:
        if len(self.__manifests) == 0 and len(self.__configs) == 0:
            raise Exception("no manifests or config docs to generate header from")
        
        # self.verify_reqs()
        
        header = self.__generate_header_template()
        header += self.__generate_t3_header_files(for_ext=True)
        header += self.__generate_t3_header_cfg()
        header += self.__generate_t3_header_caps()
        header += self.__generate_t3_header_resx()
        header += self.__generate_t3_header_specs()
        header += self.__generate_t3_header_defs()

        return header
            
    def __gather_cfgs(self):
        cfgs = list(map(lambda man: man.cfg, self.__manifests))
        cfgs.extend(self.__configs)
        
        if len(cfgs) == 0:
            raise Exception("no config docs to generate header from")
        
        cfg_in = T3ConfigDoc.default()
        opts = cfg_in.get_options_dict(recursive=True, only_modified=False)
        
        # iterate through all config docs in the configured order, updating/overwriting
        # any options as we go
        for i in (range(len(cfgs)) if self.order == T3ConfiguratorOrder.ASC else range(len(cfgs) - 1, -1, -1)):
            doc = cfgs[i]
            if doc is None:
                continue
            for opt_name, opt_value in opts.items():
                opt = doc.get_option(opt_name, recursive=True)

                if opt and opt.has_value:
                    opt_value.set_value(opt.value)
        return opts
    
    def __gather_caps(self, verify_reqs: bool = False):
        caps = list(map(lambda man: man.caps, self.manifests))
        caps = [c for c in caps if c is not None]
        caps = Caps.merge_caps(*caps)
        caps.flatten()
        
        reqs = list(map(lambda man: man.reqs, self.manifests))
        reqs = [r for r in reqs if r is not None]
        reqs = Caps.merge_caps(*reqs)
        reqs.flatten()
        
        if verify_reqs:
            met, unmet = caps.cross_ref_reqs(reqs)

            if len(unmet) > 0:
                warn("the following required CAPS are not met:")
                for _, cap in unmet.items():
                    warn(f" - {cap} ({cap.type.name})")
            else:
                info("all required CAPS are met")
                for _, cap in met.items():
                    info(f" - {cap} ({cap.type.name})")
        
        shared, missing = reqs.cross_ref_caps(caps)
        
        return Caps.load_caps_dict(shared)
    
    def verify_reqs(self):
        all_reqs = Caps()
        
        for man in self.manifests:
            if man.reqs is not None and man.reqs.has_any:
                all_reqs.merge_in(man.reqs)

        if all_reqs.has_any:
            all_caps = Caps()
            for man in self.manifests:
                if man.caps is not None and man.caps.has_any:
                    all_caps.merge_in(man.caps)

            shared, missing = all_caps.cross_ref_caps(all_reqs)
            
            if len(missing) > 0:
                error("the following required CAPS are missing:")
                for _, cap in missing.items():
                    error(f" - {cap} ({cap.type.name})")
                # raise Exception("missing required CAPS")
            else:
                log("all required CAPS are satisfied")
                for _, cap in shared.items():
                    log(f" - {cap} ({cap.type.name})")
        else:
            log("no required CAPS to verify")

    def __gather_specs(self):
        specs: T3PortSpecs = None
        
        for man in self.manifests:
            if man.specs is not None and man.specs.has_any:
                if specs is None:
                    specs = T3PortSpecs(man.specs.port)
                specs.merge_specs(man.specs)
        
        if self.specs is not None and self.specs.has_any:
            if specs is None:
                specs = T3PortSpecs(self.specs.port)
            specs.merge_specs(self.specs)
        return specs

    def __gather_defs(self):
        defs = set(self.defs)

        for man in self.manifests:
            if man.defs is not None and len(man.defs) > 0:
                defs.update(man.defs)

        if self.defs is not None and len(self.defs) > 0:
            if defs is None:
                defs = set()
            defs.update(self.defs)
        return list(defs)

    def __generate_t3_header_cfg(self) -> str:
        opts = self.__gather_cfgs()
        header = ""
        
        # generate header defines for all options
        for _, opt in opts.items():
            # #ifndef CFG_PORT_HAL_LOGGING
            # /* [CFG_PORT_HAL_LOGGING] */
            # /* whether or not the port implements it's own logging */
            # /* default: OFF */
            # /* depends: CFG_DEPENDS_1, CFG_DEPENDS_2 */
            # #define CFG_WHATEVER VALUE
            # #endif
            header += f"\n#ifndef {opt.full_name}\n"
            header += f"/* [{opt.full_name}] */\n"
            if opt.desc:
                header += f"/* {opt.desc} */\n"
            if opt.value_type:
                if opt.is_enum:
                    header += f"/* type: {opt.value_type.name}({opt.enum_type}) */\n"
                else:
                    header += f"/* type: {opt.value_type.name} */\n"
            if opt.default_value is not None:
                header += f"/* default: {opt.default_value} */\n"
            if opt.depends and len(opt.depends) > 0:
                header += f"/* depends: " + ", ".join(map(lambda o: o.full_name, opt.depends)) + " */\n"
                
            header += f"#define {opt.full_name} "
            
            if opt.value_type == T3ConfigType.STR:
                header += f'"{opt.value}"'
            elif opt.value_type == T3ConfigType.INT:
                header += f'{opt.value}'
            elif opt.value_type == T3ConfigType.BOOL:
                header += f'{"true" if opt.value else "false"}'
            elif opt.value_type == T3ConfigType.DEF:
                header += f'{opt.value}'
            elif opt.value_type == T3ConfigType.ENUM:
                header += f'{opt.value}'
            else:
                error(f"invalid T3ConfigOption value type: {opt.value_type}")
                
            header += "\n#endif\n"
        
        return header

    def __generate_t3_header_caps(self) -> str:
        caps = self.__gather_caps(verify_reqs=True)
        
        header = ""
        
        if caps:
            log(f"adding CAPS to config_generated: {caps}")
            
            header += _header_section_comment("BEGIN CAPS DEFINITIONS")
            
            for cap in caps.all:
                if cap.reqs and len(cap.reqs) > 0:
                    for req in cap.reqs:
                        header += f"\n#define {req} 1"
                        
                header += f"\n#define {cap} 1"

            header += _header_section_comment("END CAPS DEFINITIONS")
        else:
            warn("no CAPS specified, skipping CAPS generation")
            
        return header
            
    def __generate_t3_header_resx(self) -> str:
        resxs = list(map(lambda man: man.resx, self.manifests))
        resxs = [r for r in resxs if r is not None]
        resxs = T3ResxDoc.merge_resxs(resxs)
        
        header = ""
        
        if resxs:
            verbose(f"adding RESX to config_generated: {resxs}")

            header += _header_section_comment("BEGIN RESX DEFINITIONS")
            for _, resx in resxs.all_dict.items():
                header += f"\n#define {resx.name} 1"
            header += _header_section_comment("END RESX DEFINITIONS")
        else:
            warn("no RESX specified, skipping RESX generation")

        return header

    def __generate_t3_header_specs(self) -> str:        
        header = ""

        specs: T3PortSpecs = self.__gather_specs()
        
        if specs is not None and specs.has_any:
            verbose(f"adding BOARD_SPECS to config_generated: {specs.all}")
            header += _header_section_comment("BEGIN BOARD_SPECS DEFINITIONS")
            for spec in specs.all:
                header += f"\n#define {spec.name} {spec.value}"
            header += _header_section_comment("END BOARD_SPECS DEFINITIONS")
        else:
            warn("no BOARD_SPECS specified, skipping BOARD_SPECS generation")

        return header

    def __generate_t3_header_defs(self) -> str:
        header = ""

        defs = self.__gather_defs()

        if len(defs) > 0:
            verbose(f"adding COMP_DEFS to config_generated: {defs}")
            header += _header_section_comment("BEGIN COMP_DEFS")
            for compdef in defs:
                header += f"\n#define {compdef.name} {compdef.value}"
            header += _header_section_comment("END COMP_DEFS")
        else:
            warn("no COMP_DEFS specified, skipping COMP_DEFS generation")

        return header
    
    def __generate_t3_header_files(self, for_ext: bool) -> str:
        header = ""
        
        if len(self.__header_files) > 0:
            verbose(f"adding HEADER FILES to config_generated: {self.__header_files}")

            for title, file, ext in self.__header_files:
                # skip files that are not meant for the ext header
                if for_ext and not ext:
                    continue
                
                log(f"adding defs from: {file.absolute}")
                if not file or not file.exists:
                    raise Exception("header file does not exist: " + str(file.absolute if file else "None"))
                header += _header_section_comment(f"BEGIN {title}")
                header += file.read_all().replace("#pragma once", "")
                header += _header_section_comment(f"END {title}")
                header += "\n\n"
        else:
            warn("no HEADER FILES specified, skipping HEADER FILES generation")
        
        return header
    
    def generate_cmake_config(self):
        cmake = ""
        opts = self.__gather_cfgs()
        defs = self.__gather_defs()
        specs = self.__gather_specs()
        
        if len(opts) > 0:
            cmake += "beginsection(\"T3_MANIFEST_CONFIG\")\n\n"
            for _, opt in opts.items():
                if opt.value_type == T3ConfigType.BOOL:
                    cmake += f"set({opt.full_name} {'True' if opt.value else 'False'} CACHE BOOL \"{opt.desc if opt.desc else '(no description)'}\")\n"
                else:
                    cmake += f"set({opt.full_name} \"{opt.value}\" CACHE STRING \"{opt.desc if opt.desc else '(no description)'}\")\n"
            cmake += "\nendsection()\n"
            
        if specs is not None and specs.has_any:
            cmake += "\n\nbeginsection(\"T3_MANIFEST_SPECS\")\n\n"
            for spec in specs.all:
                cmake += f"t3_add_board_specs({spec.name} {spec.value})\n"
            cmake += "\nendsection()\n"
        
        if len(defs) > 0:
            cmake += "\n\nbeginsection(\"T3_MANIFEST_DEFS\")\n\n"
            for compdef in defs:
                if compdef.value is not None:
                    cmake += f"t3_add_def({compdef.name}={compdef.value})\n"
                else:
                    cmake += f"t3_add_def({compdef.name})\n"
            cmake += "\nendsection()\n"

        return cmake

    def generate_cmake_reqs(self):
        cmake = ""
        caps = self.__gather_caps(verify_reqs=True)

        if caps is not None and caps.has_any:
            hw_caps, hal_caps, os_caps = "", "", ""
            
            cmake += "\n\nbeginsection(\"T3_MANIFEST_CAPS\")\n\n"
            for cap in caps.all:
                if cap.type == T3CapsType.HW:
                    # cmake += f"t3_add_available_hw_caps({cap.name})\n"
                    hw_caps += f"    {cap.name}\n"
                elif cap.type == T3CapsType.HAL:
                    # cmake += f"t3_add_reqs({cap.full_name})\n"
                    hal_caps += f"    {cap.full_name}\n"
                elif cap.type == T3CapsType.OS:
                    # cmake += f"t3_add_reqs({cap.full_name})\n"
                    os_caps += f"    {cap.full_name}\n"
                else:
                    warn(f"unknown cap type for {cap}, skipping in cmake generation")
                    
            if len(hw_caps) > 0:
                cmake += f"t3_add_available_hw_caps(\n{hw_caps})\n"
            if len(hal_caps) > 0:
                cmake += f"t3_add_hal_reqs(\n{hal_caps})\n"
            if len(os_caps) > 0:
                cmake += f"t3_add_os_reqs(\n{os_caps})\n"
                
            cmake += "\nendsection()\n"

        return cmake




type T3ComponentData = dict[str, dict | list | str | int | bool | float | None]


class T3ComponentType(str, Enum):
    UNKNOWN = "unknown"
    BOARD = "board"
    CPU = "cpu"
    DEVICE = "device"
    MODULE = "module"


class T3ComponentDef:
    def __init__(self, name: str, value: str = None, desc: str = None):
        self.name = name
        self.value = value
        self.desc = desc

    
    
class T3Component:
    @staticmethod
    def load(manifest: T3Manifest, component_type: T3ComponentType, component_data: T3ComponentData) -> "T3Component | None":
        if not component_data:
            raise Exception("invalid component data, None")
        
        results = []
        
        if component_type == T3ComponentType.BOARD:
            info("loading board from component manifest")
            return T3BoardComponent(manifest, component_data)
        elif component_type == T3ComponentType.CPU:
            info("loading cpu from component manifest")
            return T3CpuComponent(manifest, component_data)
        else:
            warn(f"unexpected root element in manifest yaml: '{component_type}', expected 't3'")


    def __init__(self, manifest: T3Manifest, component_type: T3ComponentType, component_data: T3ComponentData):
        self._manifest = manifest
        self._type = component_type
        self._inherits: list[T3Component] = []
        self._name: str = None
        self._id: str = None
        self._desc: str = None

        if component_data is not None:
            try:
                self._load_common_data(component_data)
                self._load_data(component_data)
            except Exception as ex:
                error(f"failed to load component data for component type '{component_type}': {ex}")
        else:
            warn("no component data provided, creating empty component with type: " + str(component_type))
    
    @property
    def manifest(self) -> T3Manifest:
        return self._manifest
    
    @property
    def file_path(self) -> PathNode:
        return self.manifest.file_path if self.manifest else None
    
    @property
    def type(self) -> T3ComponentType:
        return self._type
    
    @property
    def name(self) -> str:
        return self._name
    
    @property
    def desc(self) -> str:
        return self._desc

    @property
    def inherits(self) -> list["T3Component"]:
        return self._inherits

    def _load_common_data(self, data: T3ComponentData):
        self._name = data.get("name", None)
        self._id = data.get("id", None)
        self._desc = data.get("desc", None)
    
    def _load_data(self, data: T3ComponentData):
        raise NotImplementedError(f"{self.__class__.__name__}._load_data() not implemented")
    
    def _inherit_from(self, parent: "T3Component"):
        pass

    def inherit_from(self, parent: "T3Component"):
        if not parent:
            raise Exception("invalid parent manifest to inherit from")

        self._inherits.append(parent)
        self._inherit_from(parent)    


class T3DeviceComponent(T3Component):
    def __init__(self, manifest: T3Manifest, component_type: T3ComponentType, component_data: T3ComponentData):
        super().__init__(manifest, component_type, component_data)

    def _load_data(self, data: T3ComponentData):
        raise NotImplementedError(f"{self.__class__.__name__}._load_data() not implemented")


class T3BoardComponent(T3Component):
    def __init__(self, manifest: T3Manifest, component_data: T3ComponentData):
        super().__init__(manifest, T3ComponentType.BOARD, component_data)

    def _load_data(self, data: T3ComponentData):
        raise NotImplementedError(f"{self.__class__.__name__}._load_data() not implemented")


class T3ComponentValueType(str, Enum):
    STR = "str"
    INT = "int"
    BOOL = "bool"
    ENUM = "enum"
    DEF = "def"

class T3ComponentProp:
    def __init__(self, name: str, value_type: T3ComponentValueType | list[T3ComponentValueType], 
                desc: str = None, is_required: bool = False, default_value: str | int | bool = None,
                can_read: bool = True, can_write: bool = True, can_delegate: bool = False):
        self.__name = name
        self.__value_type = [value_type] if isinstance(value_type, T3ComponentValueType) else value_type
        self.__desc = desc
        self.__is_required = is_required
        self.__default_value = default_value
        self.__can_read = can_read
        self.__can_write = can_write
        self.__can_delegate = can_delegate


class T3CpuComponent(T3Component):
    # cpu:
    #     id: arm_cortex_m0plus
    #     brand: "arm"
    #     model: "cortex_m0plus"
    #     name: "Cortex M0+"
    #     core_count: 2
    #     clock_speed: 133000000
    #     architecture: "ARMv6-M"
    #     instruction_set: "thumb16"
    #     fpu: false
    #     mpu: false
    #     dsp: false
    #     register_width: 32
    #     register_count: 8
    def __init__(self, manifest: T3Manifest, component_data: T3ComponentData):
        super().__init__(manifest, T3ComponentType.CPU, component_data)
        self.__brand: str = component_data.get("brand", None)
        self.__model: str = component_data.get("model", None)
        self.__core_count: int = component_data.get("core_count", None)
        self.__clock_speed: int = component_data.get("clock_speed", None)
        self.__architecture: str = component_data.get("architecture", None)
        self.__instruction_set: str = component_data.get("instruction_set", None)
        self.__fpu: bool = component_data.get("fpu", None)
        self.__mpu: bool = component_data.get("mpu", None)
        self.__dsp: bool = component_data.get("dsp", None)

    

    def _load_data(self, data: T3ComponentData):
        raise NotImplementedError(f"{self.__class__.__name__}._load_data() not implemented")



if __name__ == "__main__":
    comp_path = TYOS_DATA_DIR["components/test_manifest.yaml"]
    component = T3Component(comp_path)

    info(f"Successfully loaded component manifest from: {comp_path}")
    info(f"{component}")