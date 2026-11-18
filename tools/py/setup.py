from importlib.metadata import entry_points
from setuptools import setup, find_packages


setup(
    name="tyos",
    version="0.1.0",
    packages=find_packages(),
    include_package_data=True,
    install_requires=[
        "ty3",
        "capturer",
        "esptool",
        "click",
        "pyyaml",
        "six",
        "pygments",
        "python-dotenv",
        "CairoSVG",
        "fonttools",
        "Pillow",
        "json-cfg"
    ],
    entry_points={
        "console_scripts": [
            "tyos_mod_create = tyos.mod:tyos_mod_create",
            "tyos_mod_create_test = tyos.mod:tyos_mod_create_test",
            "tyos_mod_create_sys = tyos.mod:tyos_mod_create_sys",
            "tyos_gen_id = tyos.gen_id:tyos_gen_id",
            "tyos_gen_fonts = tyos.gui.gen_fonts:tyos_gen_fonts",
            "tyos_gen_caps = tyos.caps:tyos_gen_caps",
            "tyos_gen_resx = tyos.resx:tyos_gen_resx",
            "tyos_gen_config = tyos.config:tyos_gen_config",
            "pre_config = tyos.build:pre_config",
            "post_config = tyos.build:post_config",
            "pre_build = tyos.build:pre_build",
            "post_build = tyos.build:post_build",
            "parse_build_output = tyos.build:parse_build_output",
            "parse_board_code = tyos.board:parse_board_code_cmd",
            
            "rp2_pio_compile = tyos.rp2.pio:rp2_pio_compile",
            "rp2_parse_board_code = tyos.rp2.rp2_board:rp2_parse_board_code_cmd",
            "flash_esp32 = tyos.esp32.esp32_flash:flash_esp32",
            
            "esp32_get_version = tyos.esp32.esp32_build:esp32_get_version",
            "esp32_parse_board_code = tyos.esp32.esp32_board:esp32_parse_board_code_cmd",
        ]
    }
)