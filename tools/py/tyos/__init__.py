import os
from ty3.linq import *
from ty3.fs import *
from ty3.log import *
from ty3.args import *
from ty3.gen import *
from ty3.app import *
# from ty3.proc import *
from ty3.hash import *
from ty3.env import *
from ty3.config import *




TYOS_PRESET = os.environ["TYOS_PRESET"]
T3_DIR = path(os.environ["T3_DIR"])
TYOS_DIR = path(os.environ["TYOS_DIR"])
TYOS_CONFIG_DIR = TYOS_DIR["config"]
TYOS_RESX_DIR = TYOS_CONFIG_DIR["resx"]
TYOS_DATA_DIR = TYOS_DIR["data"]
TYOS_TEMPLATES_DIR = TYOS_DATA_DIR["templates"]
TYOS_SRC_DIR = TYOS_DIR["src"]
TYOS_OS_DIR = TYOS_SRC_DIR["os"]
TYOS_BUILD_DIR = TYOS_DIR["build"]
TYOS_TOOLS_DIR = TYOS_DIR["tools"]
TYOS_CMAKE_DIR = TYOS_TOOLS_DIR["cmake"]
TYOS_PY_DIR = TYOS_TOOLS_DIR["py"]

LOG_DIR = TYOS_DIR[".logs/py"]
LOG_DUMP_FILE = LOG_DIR["log.log"]
ERR_DUMP_FILE = LOG_DIR["err.log"]

DEFAULT_LOG_DIR = LOG_DIR


ENV = EnvConfig(TYOS_DIR["tyos.env"], add_to_env=True, allow_empty=True, auto_set_default_env=True)