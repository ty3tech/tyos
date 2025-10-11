from functools import reduce
from tyos.__init__ import *
from tyos.cmd import GtrpalCommand
from sys import stdout
import yaml
import asyncio


class SymbolTypes(Enum):
    STRUCT = "struct"
    ENUM = "enum"
    UNION = "union"
    FUNCTION = "function"
    VARIABLE = "variable"
    DEFINE = "define"
    MACRO = "macro"
    TYPEDEF = "typedef"
    CAP = "cap"
    UNKNOWN = "unknown"

class SymbolRef:
    def __init__(self, start_line: str, file: PathNode, start_line_num: int):
        start_line = start_line.rstrip("\n")
        self.is_typedef = False
        self.type = SymbolTypes.UNKNOWN
        self.start_symbol = None
        self.end_symbol = None
        self.file = file
        self.start_line = start_line
        self.start_line_num = start_line_num
        self.end_line = None
        self.end_line_num = 0
        self.is_open = False
        self.data_type = None
        self.args = []
        self.lines = [start_line]

        tokens = start_line.split(" ")
        
        if start_line.startswith("#define"):
            if len(tokens) > 1:
                self.start_symbol = tokens[1]
                self.end_symbol = self.start_symbol
                if self.start_symbol.find("(") > 0:
                    self.type = SymbolTypes.MACRO
                else:
                    self.type = SymbolTypes.DEFINE
        elif start_line.startswith("typedef") or \
                start_line.startswith("extern") or \
                start_line.startswith("struct") or \
                start_line.startswith("enum") or \
                start_line.startswith("union"):
            for token in tokens:
                if token == SymbolTypes.STRUCT.value:
                    self.type = SymbolTypes.STRUCT
                elif token == SymbolTypes.ENUM.value:
                    self.type = SymbolTypes.ENUM
                elif token == SymbolTypes.UNION.value:
                    self.type = SymbolTypes.UNION
                elif token == SymbolTypes.TYPEDEF.value:
                    self.is_typedef = True
                elif token.startswith("{"):
                    self.is_open = True
                else:
                    self.start_symbol = token
            if self.type == SymbolTypes.UNKNOWN:
                # could be a typedef of a variable type or function type
                if start_line.find("(*") > 0 and start_line.find(")") > 0:
                    self.type = SymbolTypes.FUNCTION
                    fn_name_start = start_line.find("(*")
                    fn_name_end = start_line.find(")", fn_name_start)
                    fn_args_start = start_line.find("(", fn_name_end)
                    fn_args_end = start_line.find(")", fn_args_start)
                    self.start_symbol = start_line[fn_name_start + 2:fn_name_end]
                    for arg in start_line[fn_args_start+1:fn_args_end].split(","):
                        arg = arg.strip()
                        if arg and len(arg) > 0:
                            self.args.append(arg)
                elif start_line.startswith("extern"):
                    self.type = SymbolTypes.VARIABLE
                    self.start_symbol = tokens[-1].replace(";", "")
                    self.data_type = tokens[-2]
                elif self.is_typedef:
                    # assume this is a standard scalar typedef?
                    self.type = SymbolTypes.TYPEDEF
                    self.start_symbol = tokens[-1].replace(";", "")
                    self.data_type = tokens[-2]
                else:
                    error(f"unable to parse symbol found at {file.relative} {start_line_num}:1: {start_line}")
        elif start_line.find("(") > 0 and start_line.find(")") > 0:
            args_start = start_line.find("(")
            args_end = start_line.find(")", args_start)
            ftokens = start_line[:args_start].split(" ")
            self.start_symbol = ftokens[-1]
            self.end_symbol = self.start_symbol
            self.type = SymbolTypes.FUNCTION
            for arg in start_line[args_start+1:args_end].split(","):
                arg = arg.strip()
                if arg and len(arg) > 0:
                    self.args.append(arg)
            if start_line.endswith(";"):
                self.is_open = False
            else:
                self.is_open = True
        elif start_line.startswith("extern"):
            # should be a variable, an extern function should have been caught above
            self.type = SymbolTypes.VARIABLE
            self.start_symbol = tokens[-1].replace(";", "").replace("\n", "")       
        else:
            error(f"unable to parse symbol found at {file.relative} {start_line_num}:1: {start_line}")

    @property
    def definition(self):
        return "".join(self.lines)

    def add_line(self, line:str):
        self.lines.append(line)
    
    def end(self, end_line: str, file: PathNode,  end_line_num: int):
        self.end_line = end_line
        self.end_line_num = end_line_num
        
        self.lines.append(end_line)
        
        tokens = end_line.split(" ")
        for token in tokens:
            if token.startswith("}"):
                if self.is_open:
                    self.is_open = False
                else:
                    error(f"closing symbol found without opening symbol at {file.relative} {end_line_num}:1")
            else:
                self.end_symbol = token.replace(";", "").replace("\n", "")
    
    def __str__(self):
        return f"{self.start_symbol} at {self.file.relative} {self.start_line_num}:1"


class FileRef:
    def __init__(self, file: PathNode, line: str, start_line_num: int):
        self.file = file
        self.start_line = line
        self.start_line_num = start_line_num
        self.end_line = ""
        self.end_line_num = 0

class CapRef:
    def __init__(self, cap, file: PathNode, line: str, line_num: int, is_opt: bool):
        self.cap = cap
        self.files = [FileRef(file, line, line_num)]
        self.symbol = cap.symbol
        self.is_opt = is_opt
    
    def __str__(self):
        return "\n".join(map(lambda f: f"{self.symbol} at {f.file.relative}::{f.start_line_num}", self.files)) + f"\n{self.symbol} at {self.file.relative}::{self.line_num}"

def flatten_refs(refs: list[CapRef]) -> list[str]:
    results = []
    for ref in refs:
        for file_ref in ref.files:
            for line in file_ref.lines:
                results.append(f"{ref.symbol} at {file_ref.file.relative}::{line}")

class T3CapsType(Enum):
    HW = "HW"
    HAL = "HAL"
    OS = "OS"


class Cap:
    def __init__(self, name, cap_type: T3CapsType, parent=None):
        self.name = name
        self.type = cap_type
        self.reqs: list[Cap] | None = None
        self.parent = parent
        self.symbol = f"CAPS_{cap_type.value}_" + (f"{parent.upper()}_" if parent else "") + name #name.upper()
        self.refs: list[CapRef] = []
        self.opts: list[CapRef] = []
        self.deps: list[CapRef] = []
        self.symbols: list[SymbolRef] = []
    
    @property
    def full_name(self):
        return f"{self.type.value}_{(self.parent + '_' if self.parent else '')}{self.name}"
        
    @property
    def reqs_list(self):
        return list(map(lambda r: r.full_name, self.reqs)) if self.reqs else []
    
    def add_req(self, req):
        if self.reqs == None:
            self.reqs = [req]
        else:
            if req in self.reqs:
                warn(f"Requirement '{req}' already exists for '{self.symbol}'")
            else:
                self.reqs.append(req)
            
    def add_ref(self, file: PathNode, line: str, line_num: int):
        ref = CapRef(self, file, line, line_num, False)
        self.refs.append(ref)
        return ref
    
    def begin_opt(self, opt: 'Cap', file: PathNode, line: str, line_num: int):
        for existing in self.opts:
            if existing.symbol == opt.symbol:
                existing.files.append(FileRef(file, line, line_num))
                return existing
                # for file_ref in existing.files:
                #     if file_ref.file.absolute == file.absolute:
                #         # same file ref to existing opt
                #         info(f"duplicate opt found for cap {self.symbol} at {file.relative} {line_num}:1")
                        # file_ref.lines.append(line)
                        # file_ref.line_nums.append(line_num)
                        # return existing
                # new file ref to existing opt
                # existing.files.append(FileRef(file, line, line_num))
                # return existing
        
        # if no existing opt found, create a new one
        ref = CapRef(opt, file, line, line_num, is_opt=True)
        self.opts.append(ref)
        
        opt.begin_dep(self, file, line, line_num)
        
        return ref

    def end_opt(self, opt: 'Cap', file: PathNode, line: str, line_num: int):
        for existing in self.opts:
            if existing.symbol == opt.symbol:
                for file_ref in existing.files:
                    if file_ref.file.absolute == file.absolute:
                        file_ref.end_line = line
                        file_ref.end_line_num = line_num
                        opt.end_dep(self, file, line, line_num)
                        return existing
        error(f"failed to find existing opt to end for opt {opt.symbol} at {file.relative} {line_num}:1")
        return None
    
    def begin_dep(self, opt: 'Cap', file: PathNode, line: str, line_num: int):
        dep = CapRef(opt, file, line, line_num, is_opt=True)
        self.deps.append(dep)
        
    def end_dep(self, opt: 'Cap', file: PathNode, line: str, line_num: int):
        for existing in self.deps:
            if existing.symbol == opt.symbol:
                for file_ref in existing.files:
                    if file_ref.file.absolute == file.absolute:
                        file_ref.end_line = line
                        file_ref.end_line_num = line_num
                        return existing
        error(f"failed to find existing dep to end for opt {opt.symbol} at {file.relative} {line_num}:1")
        return None
    
    def add_symbols(self, symbols: list[SymbolRef]):
        self.symbols.extend(symbols)
    
    def __eq__(self, value: object) -> bool:
        return self.symbol == value.symbol
    
    def __str__(self):
        return self.symbol
    
    def __repr__(self):
        return "%s(%r)" % (self.__class__, self.__dict__)
    
    def __hash__(self):
        return hash(self.symbol)

class Caps:
    HW = T3CapsType.HW
    HAL = T3CapsType.HAL
    OS = T3CapsType.OS
    CAPS_IN: "Caps" = None

    @staticmethod
    async def load_caps_refs_async():
        caps = load_caps_in()
        await find_caps_refs_async(caps)
        return caps
    
    @staticmethod
    def load_caps_in() -> "Caps":
        if Caps.CAPS_IN is None:
            Caps.CAPS_IN = load_caps_in()
        return Caps.CAPS_IN
    
    @staticmethod
    def load_caps_list(caps_list: list) -> "Caps":
        hw_caps, hal_caps, os_caps = [], [], []

        for cap in caps_list:
            if isinstance(cap, Cap):
                if cap.type == Caps.HW:
                    hw_caps.append(cap)
                elif cap.type == Caps.HAL:
                    hal_caps.append(cap)
                elif cap.type == Caps.OS:
                    os_caps.append(cap)
                else:
                    error(f"load_caps_dict: invalid cap type: {cap.type}")
            elif isinstance(cap, str):
                error(f"load_caps_dict: cap '{cap}' is a string, must be a Cap object")

        return Caps(hw_caps, hal_caps, os_caps)
    
    @staticmethod
    def load_caps_dict(caps_dict: dict) -> "Caps":
        if "hw" in caps_dict or "hal" in caps_dict or "os" in caps_dict:
            # dict contains caps groups
            hw_caps, hal_caps, os_caps = [], [], []
            
            if "hw" in caps_dict:
                for cap in caps_dict["hw"]:
                    hw_caps.append(Cap(cap, Caps.HW))

            if "hal" in caps_dict:
                for cap in caps_dict["hal"]:
                    hal_caps.append(Cap(cap, Caps.HAL))

            def __load_caps_subgroup(grp_name, caps_grp):
                for cap_name in caps_grp:
                    cap: Cap = None
                    if isinstance(cap_name, str):
                        if is_lower(cap_name):
                            # assume this is another sub-group?
                            __load_caps_subgroup(cap_name, caps_grp[cap_name])
                        else:
                            cap = Cap(cap_name, Caps.OS, parent=grp_name.upper())
                            os_caps.append(cap)
                    else:
                        for sub in cap_name:
                            cap = Cap(sub, Caps.OS, parent=grp_name.upper())
                            
                            for req in cap_name[sub]:
                                cap.add_req(req)
                                
                            os_caps.append(cap)
            
            if "os" in caps_dict:
                for grp_name in caps_dict["os"]:
                    __load_caps_subgroup(grp_name, caps_dict["os"][grp_name])

            return Caps(hw_caps, hal_caps, os_caps)
        else:
            return Caps.load_caps_list(caps_dict.values())
        

    @staticmethod
    def group_caps_dict(caps: list[Cap]) -> dict[str, list[Cap]]:
        groups = {}
        for cap in caps:
            if not cap.type in groups:
                groups[cap.type] = []
            groups[cap.type].append(cap)
        return groups
    
    @staticmethod
    def group_caps(caps: list[Cap]) -> tuple[list[Cap], list[Cap], list[Cap]]:
        """returns the provided caps grouped into hw, hal, os lists"""        
        hw, hal, os = [], [], []
        for cap in caps:
            if cap.type == Caps.HW:
                hw.append(cap)
            elif cap.type == Caps.HAL:
                hal.append(cap)
            elif cap.type == Caps.OS:
                os.append(cap)
        return hw, hal, os

    @staticmethod
    def merge_caps(*caps_list: "Caps") -> "Caps":
        caps_out = Caps()
            
        for caps in caps_list:
            caps_out.merge_in(caps)

        return caps_out

    def __init__(self, hw_caps: list[Cap] = None, hal_caps: list[Cap] = None, os_caps: list[Cap] = None):
        self.hw = hw_caps if hw_caps is not None else []
        self.hal = hal_caps if hal_caps is not None else []
        self.os = os_caps if os_caps is not None else []
        self.all = self.hw + self.hal + self.os

    @property
    def has_any(self) -> bool:
        return len(self.all) > 0
    
    def create_implicit_caps(self):
        for hwCap in self.hw:
            # implicitely create any missing hal caps
            halCap = first(self.hal, lambda halCap: halCap.name == hwCap.name)
            
            if not halCap:
                halCap = Cap(hwCap.name, Caps.HAL)
                halCap.add_req(hwCap)
                self.hal.append(halCap)
                self.all.append(halCap)
            else:
                halCap.add_req(hwCap)

    def find_cap(self, full_name: str, caps_type: T3CapsType = None) -> Cap | None:
        return first(self.all, lambda cap: cap.full_name == full_name and (caps_type is None or cap.type == caps_type))

    def find_caps(self, full_names: list[str], caps_type: T3CapsType = None) -> list[Cap]:
        found = []
        for name in full_names:
            if caps_type is not None:
                name = f"{caps_type.value}_" + name
            cap = self.find_cap(name)
            if cap:
                found.append(cap)
            else:
                error(f"cap '{name}' not found")
        return found

    def has_cap(self, full_name: str, caps_type: T3CapsType = None) -> bool:
        return self.find_cap(full_name, caps_type) is not None
    
    def has_caps(self, full_names: list[str], caps_type: T3CapsType = None) -> bool:
        for name in full_names:
            if caps_type is not None:
                name = f"{caps_type.value}_" + name
            if not self.has_cap(name):
                return False
        return True
    
    def append_cap(self, cap: Cap):
        added = False
        if cap.type == Caps.HW:
            if cap not in self.hw:
                self.hw.append(cap)
                added = True
        elif cap.type == Caps.HAL:
            if cap not in self.hal:
                self.hal.append(cap)
                added = True
        elif cap.type == Caps.OS:
            if cap not in self.os:
                self.os.append(cap)
                added = True
        else:
            error(f"invalid cap type: {cap.type}")
            return
        if cap not in self.all:
            self.all.append(cap)
            added = True
        return added

    def append_caps(self, caps: list[Cap]):
        count = 0
        for cap in caps:
            count += 1 if self.append_cap(cap) else 0
        return count

    def merge_in(self, caps_in: "Caps") -> "Caps":
        hw_caps, hal_caps, os_caps = set(self.hw), set(self.hal), set(self.os)
        hw_caps.update(caps_in.hw)
        hal_caps.update(caps_in.hal)
        os_caps.update(caps_in.os)
        self.hw = list(hw_caps)
        self.hal = list(hal_caps)
        self.os = list(os_caps)
        self.all = self.hw + self.hal + self.os
        return self

    def cross_ref_caps(self, other: "Caps", require_os_caps: bool=False) -> tuple[dict[str, Cap], dict[str, Cap]]:
        shared = {}
        missing = {}
        
        for cap in self.all:
            if cap.type == Caps.OS and not require_os_caps:
                # only cross ref os caps if required, otherwise assume they are always available
                shared[cap.full_name] = cap
                continue
            
            other_cap = other.find_cap(cap.full_name)
            if other_cap:
                shared[cap.full_name] = cap
            else:
                missing[cap.full_name] = cap
        return shared, missing
    
    def cross_ref_reqs(self, reqs: "Caps"):
        met = {}
        unmet = {}
        
        for req in reqs.all:
            if req.type == Caps.OS:
                met[req.full_name] = req
            else:
                cap = self.find_cap(req.full_name)
                if cap:
                    met[req.full_name] = cap
                else:
                    unmet[req.full_name] = req
        return met, unmet
    
    def __extract_reqs(self, cap: Cap, reqs: set[Cap]):
        reqs.add(cap)
        
        if cap.reqs is not None and len(cap.reqs) > 0:
            for req in cap.reqs:
                if req not in reqs:
                    reqs.add(req)
                self.__extract_reqs(req, reqs)
    
    def flatten(self, update_original: bool=True) -> "Caps":
        """flatten the caps and their requirements into a single list of unique caps"""
        # hw_caps, hal_caps, os_caps = set(self.hw), set(self.hal), set(self.os)

        all_caps = set()
        
        for cap in self.all:
            self.__extract_reqs(cap, all_caps)

        hw_caps = where(all_caps, lambda cap: cap.type == Caps.HW)
        hal_caps = where(all_caps, lambda cap: cap.type == Caps.HAL)
        os_caps = where(all_caps, lambda cap: cap.type == Caps.OS)

        if update_original:
            self.hw = hw_caps
            self.hal = hal_caps
            self.os = os_caps
            self.all = self.hw + self.hal + self.os
            return self
        else:
            return Caps(hw_caps, hal_caps, os_caps)

    def clone(self):
        return Caps(self.hw.copy(), self.hal.copy(), self.os.copy())
    



def load_caps_in():
    CAPS_IN_FILE = TYOS_CONFIG_DIR["caps.in.yaml"]
    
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
                    log(f"Requirement '{req}' for '{osCap.parent}_{osCap.name}' found")
                    osCap.add_req(reqCap)
                else:
                    error(f"Requirement '{req}' for '{osCap.parent}_{osCap.name}' not found")
                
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



async def find_caps_refs_async(caps: Caps | None=None):
    caps = caps if caps else load_caps_in()
    verbose("Searching for caps refs...")
    root_dir = path(TYOS_OS_DIR, root_dir=TYOS_DIR)
    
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
        cap_symbols = []
        all_symbols = []
        regx = r"\((.*)\)"

        def __validate_parent_caps(cap, file):
            if capstack:
                for parent_cap in capstack:
                    parent_caps = None
                    if isinstance(parent_cap, list):
                        parent_caps = parent_cap
                    elif isinstance(parent_cap, Cap):
                        parent_caps = [parent_cap]
                    
                    if parent_caps:
                        for reqCap in parent_caps:
                            if cap.reqs and reqCap not in cap.reqs:
                                if not cap.symbol:
                                    error(f"Cap '{cap}' has no symbol")
                                info(f"Option begin '{cap.symbol}' found in '{reqCap.symbol}' at '{file.relative} {line_num}:1'")
                                reqCap.begin_opt(cap, file, line, line_num)

        def __end_cap(file):
            if capstack and len(capstack) > 0:
                parent_cap = capstack.pop()
                if isinstance(parent_cap, list):
                    parent_caps = parent_cap
                elif isinstance(parent_cap, Cap):
                    parent_caps = [parent_cap]
                else:
                    parent_caps = None
                    
                if parent_caps:
                    for reqCap in parent_caps:
                        if len(cap_symbols) > 0:
                            reqCap.add_symbols(cap_symbols)
                        for i in range(len(reqCap.deps) - 1, -1, -1):
                            dep = reqCap.deps[i]
                            if dep.files[-1].file.absolute == file.absolute:
                                dep.cap.end_opt(reqCap, file, line, line_num)
                                return dep 
                if len(capstack) == 0:
                    cap_symbols.clear()
        
        
        if len(capstack) > 0:
            error(f"starting file {file.absolute} with non-empty capstack length=", len(capstack))
        
        current_symbol: SymbolRef = None

        for line in file.read_lines():
            # TODO: capture any public functions/structs that are enabled by the caps
            try:
                line = line.strip().rstrip("\n")
                
                if line.startswith("#if"):
                    if line.startswith("#if HAL_CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        parent_caps = []
                        for c in find:
                            cap = first(caps.hal, lambda cap: cap.name == c)
                            
                            if cap:
                                cap.add_ref(file, line, line_num)
                                __validate_parent_caps(cap, file)
                                parent_caps.append(cap)
                            else:
                                error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")
                        capstack.append(parent_caps)
                    elif line.startswith("#if OS_CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        parent_caps = []
                        for c in find:
                            cap = first(caps.os, lambda cap: f"{cap.parent}_{cap.name}" == c)
                            
                            if cap:
                                cap.add_ref(file, line, line_num)
                                __validate_parent_caps(cap, file)
                                parent_caps.append(cap)
                            else:
                                error(f"OS_CAPS '{c}' not found at '{file} {line_num}:1'")
                        capstack.append(parent_caps)
                    elif line.startswith("#if CAPS"):
                        find = re.findall(regx, line)[0].replace(" ", "").split(",")
                        os_grp = find[0]
                        for c in find[1:]:
                            os_cap = first(caps.os, lambda cap: cap.parent == os_grp and cap.name == c)
                            hal_cap = first(caps.hal, lambda cap: cap.name == c)
                            
                            parent_caps = []
                            
                            if os_cap or hal_cap:
                                os_cap.add_ref(file, line, line_num)
                            
                            if os_cap:
                                __validate_parent_caps(os_cap, file)
                                parent_caps.append(os_cap)
                            else:
                                error(f"OS_CAPS '{os_grp}', '{c}' not found at '{file} {line_num}:1'")
                                
                            if hal_cap:
                                __validate_parent_caps(hal_cap, file)
                                parent_caps.append(hal_cap)
                            else:
                                error(f"HAL_CAPS '{c}' not found at '{file} {line_num}:1'")

                            capstack.append(parent_caps)
                    else:
                        # non-caps related #if
                        capstack.append(False)
                elif line.startswith("#endif"):
                    if len(capstack) > 0:
                        __end_cap(file)
                        # capstack.pop()
                    else:
                        error(f"reach #endif without matching #if at {file.relative} {line_num}:1")
                elif file.ext == ".h":
                    # only take symbols from header files?
                    if line.startswith("//") or line.startswith("/*"):
                        # skip comment lines
                        pass
                    else:
                        new_symbol = None
                        
                        if current_symbol != None and current_symbol.is_open:
                            if line.startswith("}"):
                                if current_symbol != None and current_symbol.is_open:
                                    current_symbol.end(line, file, line_num)
                                    current_symbol = None
                                else:
                                    error(f"closing symbol found without opening symbol at {file.relative} {line_num}:1")
                            else:
                                current_symbol.add_line(line)
                        else:
                            if line.startswith("typedef struct") or line.startswith("typedef enum") or line.startswith("typedef union"):
                                new_symbol = SymbolRef(line, file, line_num)
                            elif line.startswith("#define"):
                                new_symbol = SymbolRef(line, file, line_num)
                                # function? variable? macro?
                            elif line.find("(") > 0 and line.find(")") > 0:
                                # function
                                new_symbol = SymbolRef(line, file, line_num)
                            elif line.startswith("extern"):
                                new_symbol = SymbolRef(line, file, line_num)
                                    
                        if new_symbol != None:
                            if current_symbol != None and current_symbol.is_open:
                                error(f"symbol found without ending previous symbol {current_symbol} at {file.relative} {line_num}:1")
                            
                            current_symbol = new_symbol
                            all_symbols.append(current_symbol)
                            if capstack and len(capstack) > 0:
                                # only associate caps to symbols if we're within a caps block
                                cap_symbols.append(current_symbol)
            except Exception as ex:
                error(f"error parsing caps at {file.relative} {line_num}:1", ex, print_stack=True)
                    
            line_num += 1
    
    # \([A-Z_]*\)
    await root_dir.walk_async(ignore=ignore_dirs, include=[".c", ".h"], on_node=__on_node)
    
    indent_to(0)
    info("Caps refs search complete")

    return caps


class YmlSymbol(yaml.YAMLObject):
    def __init__(self, symbol: SymbolRef):
        self.name = symbol.end_symbol if symbol.end_symbol else symbol.start_symbol
        self.type = symbol.type.value
        self.is_typedef = symbol.is_typedef
        self.start = f"{symbol.file.relative} {symbol.start_line_num}:1"
        self.definition = symbol.definition
        if symbol.end_line_num > 0:
            self.end = f"{symbol.file.relative} {symbol.end_line_num}:1"
        else:
            self.end = self.start
        if symbol.args:
            self.args = list(symbol.args)
        
        
class YmlRefs(yaml.YAMLObject):
    def __init__(self, ref: CapRef):
        self.symbol = ref.symbol

        self.locations: list[str] = []
        
        for file in ref.files:
            self.locations.append(f"{file.file.relative} {file.start_line_num}:1")
                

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
        # self.group = cap.parent
        self.reqs = list(map(lambda r: r.symbol, cap.reqs)) if cap.reqs else []
        self.refs = list(map(lambda r: YmlRefs(r), cap.refs)) if cap.refs else []
        self.opts = list(map(lambda r: YmlRefs(r), cap.opts)) if cap.opts else []
        self.deps = list(map(lambda r: YmlRefs(r), cap.deps)) if cap.deps else []
        self.symbols = list(map(lambda r: YmlSymbol(r), cap.symbols)) if cap.symbols else []
        
        # self.refs = list(map(lambda r: map(lambda f: map(lambda l: f"{f.file.relative_to(TYOS_DIR)} {l}:1", f.line_nums), r.files), cap.refs)) if cap.refs else []
        # self.opts = list(map(lambda r: map(lambda f: map(lambda l: f"{f.file.relative_to(TYOS_DIR)} {l}:1", f.line_nums), r.files), cap.opts)) if cap.opts else []

        
        # self.refs = list(map(lambda r: f"{r.file.relative_to(TYOS_DIR)} {r.line_num}:1", cap.refs)) if cap.refs else []
        # self.opts = list(map(lambda r: f"{r.file.relative_to(TYOS_DIR)} {r.line_num}:1", cap.opts)) if cap.opts else []

    # def __repr__(self):
    #     return "%s(%r, %r, %r)" % (self.symbol, self.reqs, self.refs)

def noop(self, *args, **kw): pass

yaml.emitter.Emitter.process_tag = noop
yaml.add_representer(YmlCap, YmlCap.to_yaml)
yaml.add_representer(YmlSymbol, YmlSymbol.to_yaml)
# yaml.add_representer(YmlCap, lambda dumper, data: dumper.represent_mapping('tag:yaml.org,2002:map', data.__dict__))

async def gen_caps_out_yaml(caps: Caps | None=None):
    caps = caps if caps else await Caps.load_caps_refs_async()
    CAPS_OUT_YAML_FILE = TYOS_CONFIG_DIR["caps.out.yaml"]
    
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
        yaml.dump(ymlOut, file, indent=4)
    
    return caps


async def gen_caps_out_cmake(caps=None):
    caps = caps if caps else await Caps.load_caps_refs_async()
    CAPS_OUT_CMAKE = TYOS_CMAKE_DIR["__generated/caps.out.cmake"]
    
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
            if len(cap.reqs_list) < 1:
                error(f"Cap '{cap.symbol}' has reqs but no reqs_list")
            else:
                req_string = " ".join(cap.reqs_list) if len(cap.reqs_list) > 0 else ""
                caps_out_txt += f"set(REQS_{cap.full_name} {req_string})\n"
    
    # TODO: need to generate missing parent directories upon write, or at least have the option
    CAPS_OUT_CMAKE.write(caps_out_txt)

    return caps


async def gen_all():
    caps = await Caps.load_caps_refs_async()
    await gen_caps_out_yaml(caps)
    await gen_caps_out_cmake(caps)
    
    
    

@click.command(cls=GtrpalCommand)
@click.pass_context
def tyos_gen_caps(ctx: click.Context):
    try:
        asyncio.run(gen_all())

    except Exception as ex:
        error(f"caps generation failed: {ex}")
        exit(1)


if __name__ == "__main__":
    asyncio.run(gen_all())