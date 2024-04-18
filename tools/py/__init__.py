print("running __init__")

import pathlib
import os
import sys
from ls import PathNode, walk, cwd, path
from linq import *

silent = False
spacer = "   "
d = 0
def space(d: int):
    return spacer * d

def h1(msg):
    print(f"\n\n\n*********************** {msg} **************************")

def get_arg(index: int, default = None):
    print(len(sys.argv))
    if (index + 1 >= len(sys.argv)):
        return default
    else:
        return sys.argv[index + 1]

def parse_arg(name: str, default = None):
    arg = first(sys.argv, lambda v: v.startswith(name))
    if (arg):
        arg = arg.split("=")[-1]
    return arg if arg else default

def bool_arg(name: str):
    return len(sys.argv) > 1 and any(sys.argv, lambda v: v == name)


def log(msg):
    if not silent:
        print(f"{space(d)}{msg}")
        
def error(msg):
    print(f"{space(d)}ERROR: {msg}")
    
    open()