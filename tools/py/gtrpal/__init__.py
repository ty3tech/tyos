from gtrpal.utils.linq import *
from gtrpal.utils.ls import *
from gtrpal.utils.log import *
from gtrpal.utils.args import *
from gtrpal.utils.gen import *
from gtrpal.utils.app import *
# from gtrpal.utils.proc import *
from gtrpal.utils.hash import *
import os




GTRPAL_PRESET = os.environ["GTRPAL_PRESET"]
GTRPAL_DIR = path(os.environ["GTRPAL_DIR"])
GTRPAL_CONFIG_DIR = GTRPAL_DIR["config"]
GTRPAL_RESX_DIR = GTRPAL_CONFIG_DIR["resx"]
GTRPAL_DATA_DIR = GTRPAL_DIR["data"]
GTRPAL_TEMPLATES_DIR = GTRPAL_DATA_DIR["templates"]
GTRPAL_SRC_DIR = GTRPAL_DIR["src"]
GTRPAL_OS_DIR = GTRPAL_SRC_DIR["os"]
GTRPAL_BUILD_DIR = GTRPAL_DIR["build"]
GTRPAL_TOOLS_DIR = GTRPAL_DIR["tools"]
GTRPAL_CMAKE_DIR = GTRPAL_TOOLS_DIR["cmake"]
GTRPAL_PY_DIR = GTRPAL_TOOLS_DIR["py"]

LOG_DIR = GTRPAL_DIR[".logs/py"]
LOG_DUMP_FILE = LOG_DIR["log.log"]
ERR_DUMP_FILE = LOG_DIR["err.log"]

DEFAULT_LOG_DIR = LOG_DIR