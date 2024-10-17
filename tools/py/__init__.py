from py.utils.linq import *
from py.utils.ls import *
from py.utils.log import *
from py.utils.args import *
from py.utils.gen import *
from py.utils.app import *
import pathlib
import os
import sys
import capturer



GTRPAL_PRESET = os.environ["GTRPAL_PRESET"]
GTRPAL_DIR = path(os.environ["GTRPAL_DIR"])
GTRPAL_BUILD_DIR = GTRPAL_DIR["build"]
GTRPAL_TOOLS_DIR = GTRPAL_DIR["tools"]
GTRPAL_PY_DIR = GTRPAL_TOOLS_DIR["py"]

LOG_DIR = GTRPAL_DIR[".logs/py"]
LOG_DUMP_FILE = LOG_DIR["log.log"]
ERR_DUMP_FILE = LOG_DIR["err.log"]

DEFAULT_LOG_DIR = LOG_DIR