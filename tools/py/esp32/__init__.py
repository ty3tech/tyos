from py.__init__ import *
import py


ESP32_PATH = path(GTRPAL_DIR["src/ports/esp32"])
IDF_PATH = ESP32_PATH["sdk"]
IDF_TOOLS_PATH = ESP32_PATH["sdk_tools"]
IDF_COMPILERS_PATH = ESP32_PATH["compilers"]
IDF_BIN_PATH = IDF_COMPILERS_PATH["bin"]
IDF_LIB_PATH = IDF_COMPILERS_PATH["lib"]


