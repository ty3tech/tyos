from tyos.esp32.__init__ import *
from tyos.board import BoardCode



# function(port_get_part_number output_var token_count sep)
#     set(temp_var "")
#     if (NOT DEFINED sep)
#         set(sep "")
#     endif()

#     if (token_count GREATER 0)
#         string(APPEND temp_var "${PORT_BRAND}")
#     endif()
#     if (token_count GREATER 1)
#         string(APPEND temp_var "${sep}${PORT_MCU}")
#     endif()
#     if (token_count GREATER 2)
#         string(APPEND temp_var "${sep}${PORT_BOARD}")
#     endif()
#     if (token_count GREATER 3)
#         string(APPEND temp_var "${sep}${PORT_SERIES}")
#     endif()
#     if (token_count GREATER 4)
#         string(APPEND temp_var "${sep}${PORT_OPTIONS}")
#     endif()

#     if (ARGN)
#         string(APPEND temp_var "${sep}${ARGN}")
#     endif()

#     set(${output_var} ${temp_var} PARENT_SCOPE)
# endfunction()



# 1.1 ESP32-­S3 Series Nomenclature
# ESP32-S3 | F | H/N | x1 | R | x2 | V
#  ESP32-S3 - Chip series
#  F        - Flash
#  H/N      - Flash temperature (H: High / N: Normal)
#  x1       - Flash size (MB)
#  R        - PSRAM
#  x2       - PSRAM size (MB)
#  V        - 1.8 V external SPI flash only

# Ordering Code | SiP Flash    | SiP PSRAM    | Ambient Temp | SPI Voltage
# ESP32-S3      |     —        |     —        | –40 ∼ 105    | 3.3 V/1.8 V
# ESP32-S3FN8   |  8 MB (QSPI) |     —        | –40 ∼ 85     | 3.3 V
# ESP32-S3R2    |     —        |  2 MB (QSPI) | –40 ∼ 85     | 3.3 V
# ESP32-S3R8    |     —        |  8 MB (OSPI) | –40 ∼ 65     | 3.3 V
# ESP32-S3R8V   |     —        |  8 MB (OSPI) | –40 ∼ 65     | 1.8 V
# ESP32-S3FH4R2 |  4 MB (QSPI) |  2 MB (QSPI) | –40 ∼ 105    | 3.3 V

# 1. SiP refers to flash/PSRAM integrated into the package.
# 2. Octal SPI occupies five more GPIOs (GPIO33 ∼ GPIO37) than Quad SPI.
# 3. The ESP32-S3FH4R2 chip is still in sample status.

@click.command(cls=GtrpalCommand, help="returns the current esp-idf tokenized board code")
@click.option("--board", required=True, help="board code to tokenize")
@click.pass_context
def esp32_parse_board_code_cmd(context: click.Context, board: str):
    board_code = board
    tokens = board_code.split("_")
    
    board = BoardCode(board_code)
    
    if (len(tokens) > 0):
        board["brand"] = tokens[0]
    if (len(tokens) > 1):
        board["mcu"] = tokens[1]
    if (len(tokens) > 2):
        board["board"] = tokens[2]
    if (len(tokens) > 3):
        board["series"] = tokens[3]
    if (len(tokens) > 4):
        board["options"] = tokens[4]
    
    board.add_name_sequence([0, 1])
    
    context.obj = board
    return board