from gtrpal.__init__ import *
from gtrpal.cmd import *


ESP32_PATH = path(GTRPAL_DIR["src/ports/esp32"])
IDF_PATH = ESP32_PATH["sdk"]
IDF_TOOLS_PATH = ESP32_PATH["sdk_tools"]
IDF_COMPILERS_PATH = ESP32_PATH["compilers"]

IDF_PYTHON_BIN_PATH = path(os.environ.get("IDF_PYTHON_BIN_PATH"));

if not IDF_PYTHON_BIN_PATH or not IDF_PYTHON_BIN_PATH.exists:
    if IDF_TOOLS_PATH["python_env"].exists and len(IDF_TOOLS_PATH["python_env"].children) > 0:
        IDF_PYTHON_BIN_PATH = IDF_TOOLS_PATH["python_env"].children[0]["bin"]
    else:
        error(f"python_env not found in {IDF_TOOLS_PATH}")

IDF_BIN_PATH = IDF_COMPILERS_PATH["bin"]
IDF_LIB_PATH = IDF_COMPILERS_PATH["lib"]


