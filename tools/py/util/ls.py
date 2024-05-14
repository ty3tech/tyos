from io import TextIOWrapper
from genericpath import exists
import os
import pathlib
import traceback
from util.log import *


spacer = "    "

class PathNode:
    def __init__(self, path: str | pathlib.Path):
        if isinstance(path, PathNode):
            path = path.path
            
        if not os.path.isabs(path):
            path = pathlib.Path(cwd().path, path)
            
        if isinstance(path, str):
            path = pathlib.Path(path)
        
        self.__path = path
        self.__exists = exists(path)
        
        if self.exists:
            if getattr(path, "stat"):
                self.stats = path.stat()
            elif getattr(path, "stats"):
                self.stats = path.stats()
    
            self.size: int = self.stats.st_size
        else:
            self.stats = {}
            self.size = 0
            
        self.ext: str = self.name.split(".")[-1] if self.is_file else "/"
        self.__parent = None
        # self.rel_path: str = path
        # self.full_path: str = f"{path}{'/' if not path.endswith('/') else ''}{self.name}"
    
    @property
    def is_dir(self) -> bool:
        return self.path.is_dir()
    
    @property
    def is_file(self) -> bool:
        return self.path.is_file()
    
    @property 
    def name(self):
        return self.path.name
    
    @property 
    def name_without_ext(self):
        if self.is_file:
            return self.name.replace(f".{self.ext}", "")
        else:
            return self.name
    
    @property
    def exists(self):
        return self.__exists
    
    @property 
    def absolute(self):
        return str(self.path.absolute())
    
    @property
    def path(self) -> pathlib.Path:
        return self.__path
    
    @property
    def parent(self) -> "PathNode":
        if not self.__parent:
            self.__parent = PathNode(self.path.parent)
        return self.__parent
    
    @property
    def dir(self) -> "PathNode":
        if self.is_dir:
            return self
        else:
            if not self.__parent:
                self.__parent = PathNode(self.path.parent)
            return self.__parent

    def sub(self, *paths):
        return PathNode(pathlib.Path(self.dir.path, *paths))
            
    def print(self, incl_path = True, verbose = True) -> str:
        return f"{self.path.absolute() if incl_path else self.name}\t{self.size if verbose else ''}"

    def open_file(self, file_name, mode = "a") -> TextIOWrapper:
        if not self.__file_op():
            return False
        else:
            return open(path(self, file_name).absolute, mode)
        
    def create_file(self, file_name, mode = "w") -> TextIOWrapper:
        if not self.__file_op():
            return False
        else:
            return open(path(self, file_name).absolute, mode)
            
    def read_all(self) -> str:
        if not self.__file_op():
            return False
        with open(self.path, "r") as file:
            return file.read()
    
    def read_lines(self) -> list[str]:
        if not self.__file_op():
            return False
        with open(self.path, "r") as file:
            return file.readlines()
        
    def replace_line(self, line_num: int, new_line: str):
        if not self.__file_op():
            return False
        if not new_line.endswith("\n"):
            new_line += "\n"
        lines = self.read_lines()
        lines[line_num] = new_line
        with open(self.path, "w") as file:
            file.writelines(lines)
        return True
        
    def write(self, content) -> int:
        if not self.__file_op():
            return False
        with open(self.path, "w") as file:
            return file.write(content)
        
    def append(self, content) -> int:
        if not self.__file_op():
            return False
        with open(self.path, "a") as file:
            return file.write(content)
        
    def __file_op(self):
        if self.is_file:
            return True
        else:
            error(f"path {self.absolute} is a dir")
            return False
    
    def __dir_op(self):
        if self.is_dir:
            return True
        else:
            error(f"path {self.absolute} is a file")
            return False
    
    def __delitem__(self, key):
        # TODO: allow deleting files/subdirs through this interface?
        pass

    def __getitem__(self, key):
        if isinstance(key, str):
            return path(self, key)
        elif isinstance(key, int):
            children = os.listdir(self.path)
            if children is not None and len(children) > key:
                return path(self, children[key])
            
        return None

    def __setitem__(self, key, value):
        # TODO: allow writing to files/subdirs through this interface?
        pass

    def __str__(self) -> str:
        return self.print()
    

def is_ignored(ignore, path: pathlib.Path):
    if not path.is_file() and not path.is_dir():
        return True
    if not path.name:
        return True
    
    if not ignore:
        return False
    
    if path.absolute() in ignore:
        return True
    if path.name in ignore:
        return True
    if path.suffix in ignore:
        return True
    for p in path.parents:
        if p.is_dir() and p.name:
            if is_ignored(ignore, p):
                return True
    return False



class WalkResult:
    def __init__(self, path: PathNode, depth: int):
        self.path = path
        self.depth = depth
        
        
def __walk(root, depth = 0, ignore = None, on_node = None):
    path = None
    try:
        space = spacer * depth
        # print(f"listing: {space}{root}")
        # if exists(root):
        #     pnode = PathNode(root)
        #     yield pnode
        
        for p in os.listdir(root):
            path = pathlib.Path(root, p)

            if is_ignored(ignore, path):
                pass
                # print(f"ignoring {path}")
            else:
                # print(f"found child: {path}")
                pnode = PathNode(path)
                yield WalkResult(pnode, depth)
                if on_node:
                    on_node(pnode)
                
                # if on_node is not None:
                #     on_node(pnode)

                if pnode.is_dir:
                    yield from __walk(pnode.path, ignore=ignore, depth=depth + 1, on_node=on_node)
                    # for s in walk(pnode.path, ignore=ignore, depth=depth + 1, on_node=on_node):
                    #     yield s
                # else:
                #     if not on_node:
                #         print(f"{space}{spacer}- {pnode.print(incl_path=False, verbose=True)}")
    except Exception as ex:
        print(f"EXCEPTION at node: {path}")
        traceback.print_exception(ex)

def walk(root, ignore = None, on_node = None):
    if isinstance(root, PathNode):
        root = root.dir.path
        
    if exists(root):
        pnode = PathNode(root)
        yield WalkResult(pnode, 0)
        if on_node:
            on_node(pnode)

        if pnode.is_dir:
            yield from __walk(pnode.path, ignore=ignore, depth=1, on_node=on_node)
    
    
    
def cwd() -> PathNode:
    return PathNode(pathlib.Path(os.getcwd()))


def path(first_node, *nodes) -> PathNode:
    paths = []
    first_node = first_node.path if isinstance(first_node, PathNode) else first_node
    paths = map(lambda n: n.path if isinstance(n, PathNode) else n, nodes)
    # for node in nodes:
    #     paths.append(node.path if isinstance(node, PathNode) else node)
    return PathNode(os.path.join(first_node, *paths))


if __name__ == "__main__":
    print(f"CWD: {os.getcwd()}")
    # for n in walk(pathlib.Path(os.getcwd()), 0):
    for n in walk(path(os.getcwd(), "t3", "src")):
        print(f"found node {n.path.absolute}")
        