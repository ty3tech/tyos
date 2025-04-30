from importlib.metadata import entry_points
from setuptools import setup, find_packages


setup(
    name="gtrpal",
    version="0.1.0",
    packages=find_packages(),
    include_package_data=True,
    install_requires=[
        "capturer",
        "esptool",
        "click",
        "pyyaml",
        "six",
        "pygments",
        "python-dotenv",
        "CairoSVG",
        "fonttools",
        "Pillow"
    ],
    entry_points={
        "console_scripts": [
            "pre_config = gtrpal.config:pre_config",
            "post_config = gtrpal.config:post_config",
            "pre_build = gtrpal.build:pre_build",
            "post_build = gtrpal.build:post_build",
            "parse_build_output = gtrpal.build:parse_build_output",
            "flash_esp32 = gtrpal.esp32.esp32_flash:flash_esp32",
            "parse_board_code = gtrpal.board:parse_board_code_cmd",
            "esp32_get_version = gtrpal.esp32.esp32_build:esp32_get_version",
            "esp32_parse_board_code = gtrpal.esp32.esp32_board:esp32_parse_board_code_cmd",
        ]
    }
)