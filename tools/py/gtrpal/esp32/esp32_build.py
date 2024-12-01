from sys import stdin
from gtrpal.esp32.__init__ import *
from gtrpal.utils.app import run_tool
import click


def move_binaries():
    log("moving esp32 binaries")
    elf_file = GTRPAL_BUILD_DIR["src/ports/esp32/src/gtrpal.elf"]
    if elf_file.exists:
        verbose(f"copying {elf_file} to {GTRPAL_BUILD_DIR}")
        elf_file.copy_to(GTRPAL_BUILD_DIR, overwrite=True)
    else:
        error(f"elf file not found at {elf_file.absolute}")
        


@click.command(cls=GtrpalCommand, help="moves esp-idf generated binaries to the expected location within the build directory")
def esp32_post_build():
    move_binaries()
    
    
@click.command(cls=CliReturnCommand, help="returns the current esp-idf version number")
@click.pass_context
def esp32_get_version(context: click.Context):
    """
    Return ESP-IDF version.
    """
    idf_version: Optional[str] = None

    version_file_path = IDF_PATH["version.txt"]
    if version_file_path.exists:
        with open(version_file_path, 'r') as version_file:
            idf_version_str = version_file_path.read_all()

        match = re.match(r'^v([0-9]+\.[0-9]+).*', idf_version_str)
        if match:
            idf_version = match.group(1)

    if idf_version is None:
        try:
            version_file_path = IDF_PATH["components/esp_common/include/esp_idf_version.h"]
            with version_file_path.open() as f:
                m = re.search(r'^#define\s+ESP_IDF_VERSION_MAJOR\s+(\d+).+?^#define\s+ESP_IDF_VERSION_MINOR\s+(\d+)',
                                f.read(), re.DOTALL | re.MULTILINE)
                if m:
                    idf_version = '.'.join((m.group(1), m.group(2)))
                else:
                    error('Reading IDF version from C header file failed!')
                    raise SystemExit(1)
        except Exception as e:
            error(f'It is not possible to determine the IDF version: {e}')
            raise SystemExit(1)
    return idf_version


# if __name__ == "__main__":
#     run_tool([move_binaries])

if __name__ == "__main__":
    run_cmd("esp32_get_version", "esp32")