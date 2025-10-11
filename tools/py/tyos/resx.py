from tyos.__init__ import *
from tyos.cmd import *
import yaml
import asyncio



CMAKE_OUT_FILE = TYOS_CMAKE_DIR["__generated/resx.out.cmake"]

T3_RESX_PREFIX = "RESX_"


class ResxNode:
    def __init__(self, name: str, parent: "ResxNode | None" = None):
        self.name: str = name
        self.deps: list[ResxNode] = []
        self.parent: ResxNode | None = parent
        
        if self.parent != None:
            self.parent.add_dep(self)
            
    def add_dep(self, dep: "ResxNode"):
        if dep not in self.deps:
            self.deps.append(dep)
        else:
            error(f"dep {dep} already exists in deps of {self.name}")
    
    def __eq__(self, value):
        if isinstance(value, ResxNode):
            return self.name == value.name
        elif isinstance(value, str):
            return self.name == value
        else:
            return False
    
    def __str__(self):
        return self.name


class T3ResxDoc:
    @staticmethod
    def load_resx_in():
        doc = T3ResxDoc()
        for file, _ in TYOS_RESX_DIR.walk(include=[".resx"]):
            doc.load_yaml_file(file)
        return doc
    
    @staticmethod
    def merge_resxs(resxs: list["T3ResxDoc"]) -> "T3ResxDoc":
        merged = T3ResxDoc()
        for resx in resxs:
            for name, node in resx.all_dict.items():
                if not merged.has_resx(name):
                    merged.all_dict[name] = node
        return merged  
    
    def __init__(self, resxs: list[ResxNode] = None):
        self.__all: dict[str, ResxNode] = {}
        self.__tree: dict[str, ResxNode] = {}
        
        if resxs is not None:
            self.add_resxs(resxs)

    @property
    def all_dict(self) -> dict[str, ResxNode]:
        return self.__all
    
    @property
    def all_list(self) -> list[ResxNode]:
        return list(self.__all.values())
    
    @property
    def tree(self) -> dict[str, ResxNode]:
        return self.__tree

    def add_resx(self, resx: str | ResxNode, parent: ResxNode | None = None):
        if isinstance(resx, str):
            node = ResxNode(resx, parent)
        elif isinstance(resx, ResxNode):
            node = resx
        else:
            raise TypeError("resx must be a str or ResxNode")

        if node.name in self.all_dict:
            error(f"resx {node} already exists in all_resx")
            return
        else:
            self.all_dict[node.name] = node
        if node.name in self.tree:
            error(f"resx {node} already exists in resx_tree")
            return
        else:
            self.tree[node.name] = node
        return node

    def add_resxs(self, names: list[str | ResxNode]):
        for resx in names:
            self.add_resx(resx)

    def add_resx_deps(self, resx: str, deps: list[str]):
        if resx not in self.all_dict:
            self.all_dict[resx] = ResxNode(resx)
        node = self.all_dict[resx]

        for dep in deps:
            if dep not in self.all_dict:
                self.all_dict[dep] = ResxNode(dep)
            dep_node = self.all_dict[dep]
            if dep_node not in node.deps:
                node.deps.append(dep_node)
            else:
                error(f"dep {dep} already exists in deps of {resx}")
        return node
    
    def find_resx(self, name: str) -> ResxNode | None:
        if is_null_or_empty(name):
            error("name is required")
            return None
        if not name.startswith(T3_RESX_PREFIX):
            name = T3_RESX_PREFIX + name
        return self.all_dict.get(name, None)
    
    def find_resxs(self, names: list[str]) -> list[ResxNode]:
        return [self.find_resx(name) for name in names]

    def has_resx(self, name: str) -> bool:
        return self.find_resx(name) is not None

    def __load_resx_yaml_node(self, name, node, parent: ResxNode | None):
        info(f"creating resx node: {name} parent={parent}")
        
        resx_node = self.add_resx(name, parent)
        if resx_node is None:
            error(f"failed to add resx node {name}")
        
        if node != None: # None indicates this is a leaf node with no children
            if isinstance(node, list):
                for sub_node in node:
                    self.__load_resx_yaml_node(sub_node, None, resx_node)
            elif isinstance(node, dict):
                for key in node:
                    sub_resx_node = self.add_resx(key, resx_node)
                    self.__load_resx_yaml_node(key, node[key], sub_resx_node)
            else:
                error(f"unknown node type {type(node)} for {name}")
                
        return resx_node
    
    def load_yaml_file(self, file: PathNode):
        with file.open_read() as f:
            resx_yaml = yaml.load(f, Loader=yaml.FullLoader)
            self.load_yaml(resx_yaml)
    
    def load_yaml(self, yml):
        for top_level in yml:
            verbose(f"processing top-level resx node {top_level}")
            top_node = self.__load_resx_yaml_node(top_level, yml[top_level], None)
            self.tree[top_level] = top_node
    
    def save_to_cmake(self, file: PathNode):
        with file.open_write() as f:
            f.write("# Generated by tyos tools/resx.py\r\n")
            f.write("# Do not edit this file\r\n")
            f.write("#\r\n")
            
            f.write("# all resources\r\n")
            f.write("#\r\n")
            f.write("set(RESX_ALL \r\n")
            for resx in self.all_dict:
                node = self.all_dict[resx]
                f.write(f"    {node.name}\r\n")
            f.write(")\r\n")
            
            f.write("# Resx dependencies\r\n")
            f.write("#\r\n")
            for resx in self.all_dict:
                node = self.all_dict[resx]
                if len(node.deps) > 0:
                    f.write(f"set({node.name}_DEPS {' '.join([str(d) for d in node.deps])})\r\n")
            
            f.write("# Resx requirements\r\n")
            f.write("#\r\n")
            for resx in self.all_dict:
                node = self.all_dict[resx]
                reqs = []
                parent = node.parent
                while parent != None:
                    reqs.append(parent.name)
                    parent = parent.parent
                if len(reqs) > 0:
                    f.write(f"set({node.name}_REQS {' '.join(reqs)})\r\n")
    
    def clone(self):
        return T3ResxDoc(self.all_list.copy())



def generate_resx_cmake():
    cmake = T3ResxDoc.load_resx_in()
    cmake.save_to_cmake(CMAKE_OUT_FILE)



@click.command(cls=GtrpalCommand)
@click.option("--cmake", default=True, is_flag=True,  help="if true, generate cmake resx files")
@click.pass_context
def tyos_gen_resx(ctx: click.Context, cmake: bool):
    if cmake:
        generate_resx_cmake()
    else:
        error("no generation options specified")
        ctx.exit(1)



if __name__ == "__main__":
    generate_resx_cmake()