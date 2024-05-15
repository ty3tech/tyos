
silent = False
spacer = "   "
d = 0
def space(d: int):
    return spacer * d

def h1(msg):
    print(f"\n\n\n*********************** {msg} **************************")


def log(msg):
    if not silent:
        print(f"{space(d)}{msg}")
        
def info(msg):
    if not silent:
        print(f"{space(d)}INFO: {msg}")

def warn(msg):
    if not silent:
        print(f"{space(d)}WARN: {msg}")
        
def error(msg):
    print(f"{space(d)}ERROR: {msg}")