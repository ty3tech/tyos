import sys
from util.linq import *
from util.log import *


def get_arg(index: int, default = None):
    print(len(sys.argv))
    if (index + 1 >= len(sys.argv)):
        log(f"arg[{index}] not found, using default: {default}")
        return default
    else:
        return sys.argv[index + 1]

def parse_arg(name: str, default = None):
    arg = first(sys.argv, lambda v: v.startswith(name))
    if (arg):
        arg = arg.split("=")[-1]
    if arg:
        return arg
    else:
        log(f"arg['{name}'] not found, using default: {default}")
        return default

def bool_arg(name: str):
    return len(sys.argv) > 1 and any(sys.argv, lambda v: v == name)
