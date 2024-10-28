from functools import reduce
from turtle import st
from gtrpal.__init__ import *
from sys import stdout
import yaml
import asyncio


class CapRef:
    def __init__(self, cap, file: PathNode, line: str, line_num: int):
        self.cap = cap
        self.file = file
        self.line = line
        self.line_num = line_num
        self.symbol = cap.symbol
        cap.refs.append(self)
    
    def __str__(self):
        return f"{self.symbol} at {self.file.relative}::{self.line_num}"

    

class Cap:
    def __init__(self, name, type, parent=None):
        self.name = name
        self.type = type
        self.reqs: list[Cap] | None = None
        self.parent = parent
        self.symbol = f"CAPS_{type.upper()}_" + (f"{parent.upper()}_" if parent else "") + name.upper()
        self.refs = []
    
    @property
    def full_name(self):
        return f"{self.type}_{(self.parent + '_' if self.parent else '')}{self.name}"
        
    @property
    def reqs_list(self):
        return list(map(lambda r: r.full_name, self.reqs)) if self.reqs else []
    
    def add_req(self, req):
        if self.reqs == None:
            self.reqs = [req]
        else:
            if req in self.reqs:
                error(f"Requirement '{req}' already exists for '{self.symbol}'")
            else:
                self.reqs.append(req)
            
    def add_ref(self, file: PathNode, line: str, line_num: int):
        ref = CapRef(self, file, line, line_num)
        self.refs.append(ref)
        return ref
    
    def __eq__(self, value: object) -> bool:
        return self.symbol == value.symbol
    
    def __str__(self):
        return self.symbol
    
    def __repr__(self):
        return "%s(%r)" % (self.__class__, self.__dict__)

class Caps:
    HW = "HW"
    HAL = "HAL"
    OS = "OS"

    @staticmethod
    async def load():
        caps = load_caps_in()
        await find_caps_refs_async(caps)
        return caps
    
    def __init__(self, hw: list[Cap], hal: list[Cap], os: list[Cap]):
        self.hw = hw
        self.hal = hal
        self.os = os
        self.all = hw + hal + os



def load_caps_in():
    CAPS_IN_FILE = GTRPAL_CONFIG_DIR["caps.in.yaml"]
    
    with CAPS_IN_FILE.open() as file:
        capsIn = yaml.load(file, Loader=yaml.FullLoader)
    
    hw = []
    hal = []
    os = []
    
    for cap in capsIn["hw"]:
        hw.append(Cap(cap, Caps.HW))
        
    if "hal" in capsIn:
        for cap in capsIn["hal"]:
            hal.append(Cap(cap, Caps.HAL))
    
    for hwCap in hw:
        # implicitely create any missing hal caps
        halCap = first(hal, lambda halCap: halCap.name == hwCap.name)
        
        if not halCap:
            halCap = Cap(hwCap.name, Caps.HAL)
            halCap.add_req(hwCap)
            hal.append(halCap)
        else:
            halCap.add_req(hwCap)
            
    
    for grp in capsIn["os"]:
        grpCaps = capsIn["os"][grp]
        
        for cap in grpCaps:
            osCap: Cap = None
            if isinstance(cap, str):
                osCap = Cap(cap, Caps.OS, parent=grp.upper())
                os.append(osCap)
            else:
                for sub in cap:
                    osCap = Cap(sub, Caps.OS, parent=grp.upper())
                    
                    for req in cap[sub]:
                        osCap.add_req(req)
                        
                    os.append(osCap)
            

    caps = Caps(hw, hal, os)
    
    for osCap in os:
        if osCap.reqs:
            osReqs = osCap.reqs.copy()
            osCap.reqs.clear()
            
            for req in osReqs:
                reqCap = first(caps.all, lambda cap: cap.symbol == F"CAPS_{req}")
                
                if reqCap:
                    log(f"Requirement '{req}' for '{osCap.name}' found")
                    osCap.add_req(reqCap)
                else:
                    error(f"Requirement '{req}' for '{osCap.name}' not found")
                
        if osCap.parent == "IO":
            # TODO: does this make sense? is it verbose enough? 
            # the idea is that the hal layer is lower than the os layer
            # and the os layer when it exists should always depend on the hal layer...
            # but will they always exist within the IO group?
            halCap = first(hal, lambda halCap: halCap.name == osCap.name)
            if halCap:
                osCap.add_req(halCap)
            else:
                warn(f"OS_IO cap '{osCap.name}' not found in HAL_CAPS")
    
    return caps

    

# def find_caps_refs(caps=None):
#     caps = caps if caps else load_caps_in()
#     verbose(f"Searching for caps refs...")
#     root_dir = path(GTRPAL_SRC_DIR, root_dir=GTRPAL_SRC_DIR)
    
#     ignore_dirs = [
#         "lib",
#         "ports/esp32/compilers", 
#         "ports/esp32/sdk", 
#         "ports/esp32/sdk_tools", 
#         "ports/esp32/svd", 
#         "ports/rp2", 
#         "ports/stm32", 
#         "ports/avr8"
#     ]
    
#     # \([A-Z_]*\)
#     for file, depth in root_dir.walk(ignore=ignore_dirs, include=[".c", ".h"]):
#         indent_to(depth)
#         verbose(f"Searching for caps in '{file}'")
#         line_num = 1
#         regx = r"\((.*)\)"
#         for line in file.read_lines():
#             try:
#                 if line.startswith("#if HAL_CAPS"):
#                     # match = re.match(regx, "#if HAL_CAPS(CORE, TEST, EVENT)\n")
#                     # find = re.findall(regx, "#if HAL_CAPS(CORE, TEST, EVENT)\n")[0].replace(" ", "").split(",")
#                     find = re.findall(regx, line)[0].replace(" ", "").split(",")
#                     for c in find:
#                         cap = first(caps.hal, lambda cap: cap.name == c)
                        
#                         if not cap:
#                         #     verbose(f"{cap.add_ref(file, line, line_num)}")
#                         # else:
#                             error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")
#                 elif line.startswith("#if SYS_CAPS"):
#                     find = re.findall(regx, line)[0].replace(" ", "").split(",")
#                     for c in find:
#                         cap = first(caps.sys, lambda cap: f"{cap.parent}_{cap.name}" == c)
                        
#                         if not cap:
#                         #     verbose(f"{cap.add_ref(file, line, line_num)}")
#                         # else:
#                             error(f"SYS_CAPS '{c}' not found at '{file} {line_num}:1'")
#                 elif line.startswith("#if CAPS"):
#                     find = re.findall(regx, line)[0].replace(" ", "").split(",")
#                     sys_grp = find[0]
#                     for c in find[1:]:
#                         sysCap = first(caps.sys, lambda cap: cap.parent == sys_grp and cap.name == c)
#                         halCap = first(caps.hal, lambda cap: cap.name == c)
                        
#                         if not sysCap:
#                         #     log(f"{sysCap.add_ref(file, line, line_num)}")
#                         # else:
#                             error(f"SYS_CAPS '{sys_grp}', '{c}' not found at '{file} {line_num}:1'")
                            
#                         if not halCap:
#                         #     log(f"{halCap.add_ref(file, line, line_num)}")
#                         # else:
#                             error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")
#             except Exception as ex:
#                 error(f"error parsing caps at {file.relative} {line_num}:1", ex)
                    
#             line_num += 1
    
#     indent_to(0)


async def find_caps_refs_async(caps: Caps | None=None):
    caps = caps if caps else load_caps_in()
    verbose(f"Searching for caps refs...")
    root_dir = path(GTRPAL_SRC_DIR, root_dir=GTRPAL_SRC_DIR)
    
    ignore_dirs = [
        "lib",
        "ports/esp32/compilers", 
        "ports/esp32/sdk", 
        "ports/esp32/sdk_tools", 
        "ports/esp32/svd", 
        "ports/rp2", 
        "ports/stm32", 
        "ports/avr8"
    ]
    
    def __on_node(file: PathNode, depth: int):
        indent_to(depth)
        # verbose(f"Searching for caps in '{file}'")
        line_num = 1
        capstack = []
        regx = r"\((.*)\)"

        def __validate_parent_caps(cap, file):
            if capstack:
                for parentCap in capstack:
                    parentCaps = None
                    if isinstance(parentCap, list):
                        parentCaps = parentCap
                    elif isinstance(parentCap, Cap):
                        parentCaps = [parentCap]
                    
                    if parentCaps:
                        for reqCap in parentCaps:
                            if cap.reqs and reqCap not in cap.reqs:
                                error(f"Requirement '{reqCap.symbol}' not found in '{cap.symbol}' at '{file.relative} {line_num}:1'")
        
        for line in file.read_lines():
            # TODO: capture any public functions/structs that are enabled by the caps
            try:
                if line.startswith("#if"):
                    if line.startswith("#if HAL_CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        parentCaps = []
                        for c in find:
                            cap = first(caps.hal, lambda cap: cap.name == c)
                            
                            if cap:
                                cap.add_ref(file, line, line_num)
                                __validate_parent_caps(cap, file)
                                parentCaps.append(cap)
                            else:
                                error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")
                        capstack.append(parentCaps)
                    elif line.startswith("#if OS_CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        parentCaps = []
                        for c in find:
                            cap = first(caps.os, lambda cap: f"{cap.parent}_{cap.name}" == c)
                            
                            if cap:
                                cap.add_ref(file, line, line_num)
                                __validate_parent_caps(cap, file)
                                parentCaps.append(cap)
                            else:
                                error(f"OS_CAPS '{c}' not found at '{file} {line_num}:1'")
                        capstack.append(parentCaps)
                    elif line.startswith("#if CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        os_grp = find[0]
                        for c in find[1:]:
                            osCap = first(caps.os, lambda cap: cap.parent == os_grp and cap.name == c)
                            halCap = first(caps.hal, lambda cap: cap.name == c)
                            
                            parentCaps = []
                            
                            if osCap or halCap:
                                osCap.add_ref(file, line, line_num)
                            
                            if osCap:
                                __validate_parent_caps(osCap, file)
                                parentCaps.append(osCap)
                            else:
                                error(f"OS_CAPS '{os_grp}', '{c}' not found at '{file} {line_num}:1'")
                                
                            if halCap:
                                __validate_parent_caps(halCap, file)
                                parentCaps.append(halCap)
                            else:
                                error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")

                            capstack.append(parentCaps)
                    else:
                        # non-caps related #if
                        capstack.append(False)
                elif line.startswith("#endif"):
                    if len(capstack) > 0:
                        capstack.pop()
                    else:
                        error("reach #endif without matching #if at {file.relative} {line_num}:1")
            except Exception as ex:
                error(f"error parsing caps at {file.relative} {line_num}:1", ex, print_stack=True)
                    
            line_num += 1
    
    # \([A-Z_]*\)
    await root_dir.walk_async(ignore=ignore_dirs, include=[".c", ".h"], on_node=__on_node)
    
    indent_to(0)
    info("Caps refs search complete")

    return caps


class YmlCap(yaml.YAMLObject):
    # @classmethod
    # def to_yaml(cls, dumper, data):
    #     # ...
    #     return node
    
    # @staticmethod
    # def to_yaml(dumper, data):
    #     return dumper.represent_mapping('tag:yaml.org,2002:map', data.__dict__)
    
    def __init__(self, cap: Cap):
        self.id = cap.symbol
        self.reqs = list(map(lambda r: r.symbol, cap.reqs)) if cap.reqs else []
        self.refs = list(map(lambda r: f"{r.file.relative_to(GTRPAL_DIR)} {r.line_num}:1", cap.refs)) if cap.refs else []
    
    # def __repr__(self):
    #     return "%s(%r, %r, %r)" % (self.symbol, self.reqs, self.refs)

def noop(self, *args, **kw): pass

yaml.emitter.Emitter.process_tag = noop
yaml.add_representer(YmlCap, YmlCap.to_yaml)
# yaml.add_representer(YmlCap, lambda dumper, data: dumper.represent_mapping('tag:yaml.org,2002:map', data.__dict__))

async def gen_caps_out_yml(caps: Caps | None=None):
    caps = caps if caps else await Caps.load()
    CAPS_OUT_YAML_FILE = GTRPAL_CONFIG_DIR["caps.out.yaml"]
    
    info(f"Generating {CAPS_OUT_YAML_FILE.relative}")
    
    # ymlOut = {}
    ymlOut = []
    
    
    for cap in caps.all:
        ymlOut.append(YmlCap(cap))
        # ymlOut[cap.symbol] = YmlCap(cap)
        # ymlOut[cap.symbol] = {
        #     "reqs": map(lambda r: r.symbol, cap.reqs) if cap.reqs else [],
        #     "refs": map(lambda r: {
        #         "file": r.file.relative,
        #         "line_num": r.line_num
        #     }, cap.refs),
        # }
    
    with CAPS_OUT_YAML_FILE.open("w") as file:
        yaml.dump(ymlOut, file)
    
    return caps


async def gen_caps_out_cmake(caps=None):
    caps = caps if caps else await Caps.load()
    CAPS_OUT_CMAKE = GTRPAL_CMAKE_DIR["__generated/caps.out.cmake"]
    
    info(f"Generating {CAPS_OUT_CMAKE.relative}")
    
    caps_out_txt = ""
    caps_out_txt += "set_property(GLOBAL PROPERTY HW_CAPS\n"
    for hwCap in caps.hw:
        caps_out_txt += f"    {hwCap.full_name}\n"
    caps_out_txt += ")\n"
    caps_out_txt += "set_property(GLOBAL PROPERTY HAL_CAPS\n"
    for halCap in caps.hal:
        caps_out_txt += f"    {halCap.full_name}\n"
    caps_out_txt += ")\n"
    caps_out_txt += "set_property(GLOBAL PROPERTY OS_CAPS\n"
    for osCap in caps.os:
        caps_out_txt += f"    {osCap.full_name}\n"
    caps_out_txt += ")\n"
    
    for cap in caps.all:
        if cap.reqs:
            caps_out_txt += f"set(REQS_{cap.full_name} {reduce(lambda r: f" {r}", cap.reqs_list)})\n"
            # caps_out_txt += f"set_property(GLOBAL APPEND PROPERTY REQS_{cap.full_name} {reduce(lambda r: f" {r}", cap.reqs_list)})\n"
    
    CAPS_OUT_CMAKE.write(caps_out_txt)

    return caps


async def gen_all():
    caps = await Caps.load()
    await gen_caps_out_yml(caps)
    await gen_caps_out_cmake(caps)


if __name__ == "__main__":
    asyncio.run(gen_all())