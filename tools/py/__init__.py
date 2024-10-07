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

LOG_DUMP_FILE = GTRPAL_DIR[".logs/py/log.log"]
ERR_DUMP_FILE = GTRPAL_DIR[".logs/py/err.log"]