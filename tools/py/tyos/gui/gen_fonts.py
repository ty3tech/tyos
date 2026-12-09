# https://github.com/mcufont/mcufont

from tyos.nuklear.__init__ import *
from ty3.proc import *
from tyos.cmd import *
from tyos.resx import generate_resx_cmake
import click
import tomllib as toml
from PIL import Image
import threading
import yaml


# typedef enum {
#     TEXT_CHARSET_UNKNOWN,
#     TEXT_CHARSET_ASCII,
#     TEXT_CHARSET_ECMA6,
#     TEXT_CHARSET_ECMA48,
#     TEXT_CHARSET_UNICODE,
# } text_charset_t;

# typedef enum {
#     TEXT_ENCODING_UNKNOWN,
#     TEXT_ENCODING_ASCII,
#     TEXT_ENCODING_ISO_8859_1,
#     TEXT_ENCODING_ISO_8859_2,
#     TEXT_ENCODING_ISO_8859_7,
#     TEXT_ENCODING_ISO_8859_8,
#     TEXT_ENCODING_ISO_8859_15,
#     TEXT_ENCODING_UTF8,
#     TEXT_ENCODING_UTF16,
#     TEXT_ENCODING_UTF32,
#     TEXT_ENCODING_WINDOWS_1250,
#     TEXT_ENCODING_WINDOWS_1251,
#     TEXT_ENCODING_WINDOWS_1252, // ANSI
#     TEXT_ENCODING_WINDOWS_1254,
#     TEXT_ENCODING_WINDOWS_1255,
#     TEXT_ENCODING_WINDOWS_1256,
#     TEXT_ENCODING_WINDOWS_1257,
#     TEXT_ENCODING_WINDOWS_1258,
# } text_encoding_t;

class TextEncoding(enum.Enum):
    UTF8 = "TEXT_ENCODING_UTF8"
    UTF16 = "TEXT_ENCODING_UTF16"
    UTF32 = "TEXT_ENCODING_UTF32"
    ASCII = "TEXT_ENCODING_ASCII"


MULTITHREAD = True
DELETE_DATA_FILES = False
COPY_TO_SRC = True
SKIP_EXISTING = True
DELETE_NON_EXISTING = True
OPTIMIZE = 50
FONT_SIZES = [8, 12, 16, 20, 24, 32, 48, 64, 96]
GEN_RESX = True



CWD = TYOS_DIR["tools/py/tyos/gui"]
FONTS_IN_DIR = CWD["fonts"]
FONTS_OUT_DIR = CWD["fonts_packed"]
FONTS_OUT_DIR.mkdir(exist_ok=True)
FONTS_SRC_DIR = TYOS_SRC_DIR["os/gui/fonts"]

FONT_PACKER = CWD["font-packer"]
MCUFONT = CWD["mcufont"]
FONT_RESX_FILE = TYOS_RESX_DIR["fonts.resx"]
FONT_TEMPLATES_DIR = TYOS_TEMPLATES_DIR["fonts"]
FONT_HEADER_TEMPLATE = FONT_TEMPLATES_DIR["font.h"]
FONT_LIST_TEMPLATE = FONT_TEMPLATES_DIR["font_list.h"]
FONT_LIST_SRC_TEMPLATE = FONT_TEMPLATES_DIR["font_list.c"]
FONT_FAMILY_TEMPLATE = FONT_TEMPLATES_DIR["font_family.h"]
FONT_ID_TEMPLATE = FONT_TEMPLATES_DIR["font_id.h"]

CHAR_RANGES = [range(0, 0xff), range(0x2010, 0x2015)]
# CHARS = 0-255 0x2010-0x2015


def __sanitize_name(name: str) -> str:
    name = name.replace(" ", "_")
    name = name.replace("-", "_")
    name = name.replace(".", "_")
    name = name.replace(",", "_")
    return name.lower()



class FontRegion:
    def __init__(self, props: dict):
        # font name is on the parent
        self.name: str = props["name"] # character name
        self.x: int = props["x"]
        self.y: int = props["y"]
        self.w: int = props["w"]
        self.h: int = props["h"]
        self.advance: int = props["advance"]

class PackedFont:
    def __init__(self, props: dict):
        self.font_name: str = props["font_name"]
        self.font_size: int = props["font_size"]
        self.atlas_width: int = props["atlas_width"]
        self.atlas_height: int = props["atlas_height"]
        self.line_spacing: int = props["line_spacing"]
        self.is_rotated: int = props["is_rotated"]
        self.regions: list[FontRegion] = []
    
    def add_region(self, region: dict | FontRegion):
        if isinstance(region, dict):
            region = FontRegion(region)
        assert isinstance(region, FontRegion)
        log(f"{self.font_name}: adding font region: {region.name}")
        self.regions.append(region)
        
    def verify_match(self, props: dict):
        if self.font_name != props["font_name"]:
            error(f"Font font_name mismatch: {self.font_name} != {props['font_name']}")
            return False
        if self.font_size != props["font_size"]:
            error(f"Font font_size mismatch: {self.font_size} != {props['font_size']}")
            return False
        if self.atlas_width != props["atlas_width"]:
            error(f"Font atlas_width mismatch: {self.font_size} != {props['atlas_width']}")
            return False
        if self.atlas_height != props["atlas_height"]:
            error(f"Font atlas_height mismatch: {self.font_size} != {props['atlas_height']}")
            return False
        if self.line_spacing != props["line_spacing"]:
            error(f"Font line_spacing mismatch: {self.font_size} != {props['line_spacing']}")
            return False
        if self.is_rotated != props["is_rotated"]:
            error(f"Font is_rotated mismatch: {self.is_rotated} != {props['is_rotated']}")
            return False
        return True


def font_packer_generate_font_header(font: PackedFont):
    template = FONT_HEADER_TEMPLATE.read_all()
    template = template.replace("%font_name%", font.font_name.lower())
    template = template.replace("%FONT_NAME%", font.font_name.upper())
    template = template.replace("%Y_ADVANCE%", str(font.line_spacing))
    template = template.replace("%ATLAS_WIDTH%", str(font.atlas_width))
    template = template.replace("%ATLAS_HEIGHT%", str(font.atlas_height))
    template = template.replace("%IS_ROTATED%", str(font.is_rotated))
    
    glyphs = ""
    for region in font.regions:
        char = ord(region.name)
        if char < 0x20 or char > 0x7E:
            error(f"Invalid character: {region.name}")
            continue
        
        log(f"Adding glyph: {region.name} ({hex(char)})")
        glyphs += f"    (gfx_glyph_t){{{region.x}, {region.y}, {region.w}, {region.h}, {region.advance}, 0, 0, {region.advance}}}, // {hex(char)} '{region.name}'\n"

    template = template.replace("%FONT_GLYPHS%", glyphs)
    
    Image.open(FONTS_OUT_DIR[f"fonts.png"].absolute).save(FONTS_OUT_DIR[f"fonts.bmp"].absolute)
    

def font_packer_generate_fonts():
    log(FONT_PACKER.absolute)
    if not FONT_PACKER.is_file:
        error(f"Font packer not found: {FONT_PACKER}")
        return
    
    proc = run_proc([FONT_PACKER.absolute, FONTS_IN_DIR.absolute, FONTS_OUT_DIR.absolute], 
            cwd=CWD.absolute)
    if proc.return_code != 0:
        error(f"Font packer failed with code {proc.return_code}")
        return
    
    log(f"Font packer finished with code {proc.return_code}")
    if proc.stdout:
        log(proc.stdout)
    if proc.stderr:
        log(proc.stderr, color=AnsiColors.RED, io=sys.stderr)
        
    log(f"Fonts generated in {FONTS_OUT_DIR.absolute}")
    
    with FONTS_OUT_DIR["fonts.toml"].open("rb") as f:
        packlist = toml.load(f)

    if "regions" not in packlist:
        error("No fonts found in packlist")
        return
    
    fonts: dict[str, PackedFont] = {}
    regions = packlist["regions"]
    
    for region in regions:
        if "font_name" not in region:
            error(f"Font name not found in region: {region}")
            continue
        
        font_name = region["font_name"]
        
        if not font_name in fonts:
            log(f"Adding font: {font_name}")
            fonts[font_name] = PackedFont(region)
        font = fonts[font_name]
        if not font.verify_match(region):
            error(f"Font mismatch: {font.font_name} != {region['font_name']}")
            continue
        font.add_region(region)
        
    for font in fonts.values():
        log(f"Font: {font.font_name} ({font.font_size})")
        log(f"  Atlas: {font.atlas_width}x{font.atlas_height}")
        log(f"  Line spacing: {font.line_spacing}")
        log(f"  Regions: {len(font.regions)}")
        for region in font.regions:
            log(f"    {region.name}: {region.x},{region.y} {region.w}x{region.h} ({region.advance})")
            font_packer_generate_font_header(font)            







threads: list[threading.Thread] = []

# FONT_SIZES = [12]

def _info(msg: str):
    info(f"{threading.current_thread().name}: {msg}")
    
def _warn(msg: str):
    warn(f"{threading.current_thread().name}: {msg}")
    
def _error(msg: str, ex: Exception = None):
    error(f"{threading.current_thread().name}: {msg}", ex)
    
def _verbose(msg: str):
    verbose(f"{threading.current_thread().name}: {msg}")
    
def _log(msg: str):
    log(f"{threading.current_thread().name}: {msg}")
    
    
class RleFont:
    all_fonts: list["RleFont"] = []
    
    def __init__(self, font_family: str, font_size: int, input_file: PathNode, output_file: PathNode, size_info: str):
        global FONT_SIZES
        if not font_size in FONT_SIZES:
            error(f"{font_family}_{font_size}: Font size {font_size} not in FONT_SIZES: {FONT_SIZES}")
            return
        
        self.font_family: str = font_family
        self.font_size: int = font_size
        self.input_file: PathNode = input_file
        self.output_file: PathNode = output_file
        self.glyph_count: int = 0
        self.bbox: tuple[int, int] = (0, 0)
        self.uncompressed_size: int = 0
        self.compressed_size: int = 0
        self.bytes_per_glyph: int = 0
        
        # Glyph count:       154
        # Glyph bbox:        12x14 pixels
        # Uncompressed size: 12936 bytes
        # Compressed size:   9332 bytes
        # Bytes per glyph:   60
        size_info = size_info.split("\n")
        for line in size_info:
            if line.startswith("Glyph count:"):
                self.glyph_count = int(line.split(":")[1].strip())
            if line.startswith("Glyph bbox:"):
                bbox = line.replace(" pixels", "").split(":")[1].strip().split("x")
                self.bbox = (int(bbox[0]), int(bbox[1]))
            if line.startswith("Uncompressed size:"):
                self.uncompressed_size = int(line.replace(" bytes", "").split(":")[1].strip())
            if line.startswith("Compressed size:"):
                self.compressed_size = int(line.replace(" bytes", "").split(":")[1].strip())
            if line.startswith("Bytes per glyph:"):
                self.bytes_per_glyph = int(line.split(":")[1].strip())
        
        RleFont.all_fonts.append(self)
    
    @property
    def width(self) -> int:
        return self.bbox[0]
    
    @property
    def height(self) -> int:
        return self.bbox[1]
    
    @property
    def font_name(self) -> str:
        return f"{self.font_family}_{self.font_size}"
    
    def __str__(self):
        return f"RleFont[{self.font_family}({self.font_size})]: {self.glyph_count} glyphs, {self.bbox[0]}x{self.bbox[1]} pixels, {self.uncompressed_size} bytes uncompressed, {self.compressed_size} bytes compressed, {self.bytes_per_glyph} bytes per glyph"

    
class McuFontFamily:
    def __init__(self, family: str):
        self.family = family
        self.total_bytes = 0
        self.fonts: list[RleFont] = []
        self.yml = YmlFontFamily(self)
        
        if family == "font_awesome":
            self.encoding = TextEncoding.UTF8
        else:
            self.encoding = TextEncoding.ASCII
    
    def add_font(self, font: RleFont):
        if font.font_family != self.family:
            error(f"Font family mismatch: {font.font_family} != {self.family}")
            return
        log(f"Adding font: {font.font_name} ({font.font_size}) to family: {self.family}")
        self.fonts.append(font)
        self.total_bytes += font.compressed_size
        self.yml.add_font(font)
        
    def __str__(self):
        return f"McuFontFamily[{self.family}]: {len(self.fonts)} fonts"
    

class YmlFont(yaml.YAMLObject):
    def __init__(self, font: RleFont):
        self.id = font.font_name
    
    def __str__(self):
        return self.id

class YmlFontFamily(yaml.YAMLObject):
    def __init__(self, font_family: McuFontFamily):
        self.id = font_family.family
        self.fonts: list[YmlFont] = []
        self.total_bytes = 0
        
    def add_font(self, font: RleFont):
        self.fonts.append(YmlFont(font))
        self.total_bytes += font.compressed_size
        
    def __str__(self):
        return self.id


def __mcufont(cmd: str, *args):
    ###
    # Usage: mcufont <command> [options] ...
    # Commands for importing:
    #    import_ttf <ttffile> <size> [bw]     Import a .ttf font into a data file.
    #    import_bdf <bdffile>                 Import a .bdf font into a data file.

    # Commands for inspecting and editing data files:
    #    filter <datfile> <range> ...         Remove everything except specified characters.
    #    show_glyph <datfile> <index>         Show the glyph at index.

    # Commands specific to rlefont format:
    #    rlefont_size <datfile>               Check the encoded size of the data file.
    #    rlefont_optimize <datfile>           Perform an optimization pass on the data file.
    #    rlefont_export <datfile> [outfile]   Export to .c source code.
    #    rlefont_show_encoded <datfile>       Show the encoded data for debugging.

    # Commands specific to bwfont format:
    #    bwfont_export <datfile> [outfile]    Export to .c source code.
    ###
    log(f"calling: mcufont {cmd} {' '.join(args)}")
    proc = run_proc([MCUFONT.absolute, cmd, *args], cwd=CWD)
    if proc.return_code != 0:
        error(f"command: 'mcufont {cmd} {' '.join(args)}' failed with code {proc.return_code}")
    if proc.stdout:
        log(proc.stdout)
    if proc.stderr:
        log(proc.stderr, color=AnsiColors.RED, io=sys.stderr)
        
    return proc

def __mcu_generate_font(file: PathNode):
    if not file.exists:
        _error(f"Font file not found: {file.absolute}")
        return
    
    font_family = f"{__sanitize_name(file.name_without_ext)}"
    existing_src_files = dict[str, PathNode]()
    existing_data_files = dict[str, PathNode]()
    
    for existing, _ in FONTS_SRC_DIR.walk(include=[".c"]):
        if existing.is_dir:
            continue
        if existing.name_without_ext.startswith(f"{font_family.lower()}_"):
            existing_src_files[existing.name_without_ext] = existing
            _info(f"Found existing font src file: {existing.absolute}")
    
    for existing, _ in FONTS_OUT_DIR.walk(include=[".c"]):
        if existing.is_dir:
            continue
        if existing.name_without_ext.startswith(f"{font_family.lower()}_"):
            existing_src_files[existing.name_without_ext] = existing
            _info(f"Found existing font data file: {existing.absolute}")
    
    for font_size in FONT_SIZES:
        font_name = f"{font_family}_{font_size}"
        out_file = FONTS_OUT_DIR[f"{font_name}.c"]
        
        if font_name in existing_src_files:
            del existing_src_files[font_name]
        if font_name in existing_data_files:
            del existing_data_files[font_name]
        
        if SKIP_EXISTING and out_file.exists:
            dat_file = FONTS_OUT_DIR[f"{font_name}.dat"]
        else:
            _log(f"Generating font: {font_name}")
            __mcufont("import_ttf", file.absolute, str(font_size))
        
            dat_file = FONTS_IN_DIR[f"{file.name_without_ext}{font_size}.dat"]
            _log(f"font data file generated: {dat_file.absolute}")
            
            dat_file = dat_file.move_to(FONTS_OUT_DIR[f"{font_name}.dat"], overwrite=True)
            _log(f"font data file moved to: {dat_file.absolute}")

        if not dat_file.exists:
            error(f"Font data file not found: {dat_file.absolute}")
            continue
        
        size_info = __mcufont("rlefont_size", dat_file.absolute).stdout
        _info(f"font data file size: {size_info}")
        font_info = RleFont(font_family, font_size, file, out_file, size_info)

        _log(f"font data file size: {font_info}")
            
        if SKIP_EXISTING and out_file.exists:
            _info(f"skipping generation of font file: {out_file.absolute} because it already exists and SKIP_EXISTING is set")
        else:
            ranges = []
            for char_range in CHAR_RANGES:
                if font_info.glyph_count > char_range.stop:
                    ranges.append(char_range)
                else:
                    _info(f"skipping range: {hex(char_range.start)}-{hex(char_range.stop)}")

            if len(ranges) > 0:
                ranges = list(map(lambda char_range: f"{hex(char_range.start)}-{hex(char_range.stop)}", ranges))

                _verbose(f"filtering font data file: {dat_file.absolute}, ranges: {', '.join(ranges)}")
                __mcufont("filter", dat_file.absolute, *ranges)
            
            if OPTIMIZE:
                _verbose("optimizing font data file")
                __mcufont("rlefont_optimize", dat_file.absolute, str(OPTIMIZE))
            else:
                _verbose("skipping optimization")
            
            out_file.parent.mkdir(exist_ok=True)
            _verbose("exporting font data file to C source code")
            
            __mcufont("rlefont_export", dat_file.absolute, out_file.absolute)
            _verbose(f"font data file exported to: {out_file.absolute}")
            
            _info(f"successfully generated font: {font_name}")
            
        if DELETE_DATA_FILES and dat_file.exists:
            _verbose(f"deleting font data file: {dat_file.absolute}")
            dat_file.delete(recursive=False)
            _verbose(f"font data file: '{dat_file.absolute}' deleted")
            
        if COPY_TO_SRC:
            _verbose(f"copying font data file to src: {out_file.absolute}")
            out_file.copy_to(FONTS_SRC_DIR, overwrite=True)
            _verbose(f"font data file copied to src: {out_file.absolute}")
    
    if DELETE_NON_EXISTING:
        for del_list in [existing_src_files, existing_data_files]:
            for existing in del_list.values():
                _verbose(f"deleting unused font src file: {existing.absolute}")
                if existing.delete(recursive=False):
                    _verbose(f"font data file '{existing.absolute}' deleted")
                else:
                    _error(f"failed to delete font data file: {existing.absolute}")
        
def __mcu_thread_generate_font():
    font_name = threading.current_thread().name
    info(f"{font_name}: thread started")
    file = FONTS_IN_DIR[f"{font_name}.ttf"]
    __mcu_generate_font(file)

def mcufont_generate_fonts():
    log("begin mcufont_generate_fonts()")
    log(MCUFONT.absolute)
    
    for file, _ in FONTS_IN_DIR.walk(include=[".ttf"]):
        if file.is_dir:
            continue
        if file.exists and file.is_file and file.ext == ".ttf":
            if MULTITHREAD:
                global threads
                thread = threading.Thread(
                    name=file.name_without_ext, 
                    target=__mcu_thread_generate_font)
                threads.append(thread)
                thread.start()
            else:
                __mcu_generate_font(file)
        else:
            warn(f"Skipping invalid path node: {file.absolute}")

    if MULTITHREAD:
        while len(threads) > 0:
            info(f"waiting for {len(threads)} threads to finish")
            
            threads = [thread for thread in threads if thread.is_alive()]
            
            for thread in threads:
                if thread.is_alive():
                    try:
                        thread.join(timeout=5)
                        
                        if thread.is_alive():
                            info(f"thread {thread.name} is still running")
                        else:
                            info(f"thread {thread.name} finished")
                    except Exception as ex:
                        error(f"thread.join {thread.name} failed: {ex}", ex)
                else:
                    info(f"thread {thread.name} is still running")

        info("all threads finished")

def noop(self, *args, **kw): 
    pass

yaml.emitter.Emitter.process_tag = noop
yaml.add_representer(YmlFontFamily, YmlFontFamily.to_yaml)
yaml.add_representer(YmlFont, YmlFont.to_yaml)
    
def mcufont_create_metadata():
    if RleFont.all_fonts == None or len(RleFont.all_fonts) == 0:
        warn("no fonts found in RleFont.all_fonts. Did you run mcufont_generate_fonts() first?")
        info("attempting to load fonts from output directory")
        
        for file, _ in FONTS_OUT_DIR.walk(include=[".c"]):
            font_name = file.name_without_ext
            font_size = int(font_name.split("_")[-1])
            font_family = font_name.rstrip(f"_{font_size}")
            RleFont(font_family, font_size, None, file, "")
    
    # TODO: if not found in output, check input directory
    if len(RleFont.all_fonts) == 0:
        warn("no fonts found in FONTS_OUT_DIR.")
        info("attempting to load fonts from input directory")
        for file, _ in FONTS_IN_DIR.walk(include=[".c"]):
            font_family = __sanitize_name(file.name_without_ext)
            for font_size in FONT_SIZES:
                font_name = f"{font_family}_{font_size}"
                RleFont(font_family, font_size, file, None, "")
        
    if len(RleFont.all_fonts) == 0:
        error(f"failed to find or parse any fonts in {FONTS_OUT_DIR.absolute}")
        return
    
    log("creating metadata")
    
    SRC_FILE_SEARCH = ".font_type = FONT_TYPE_MCUFONT"
    list_template = FONT_LIST_TEMPLATE.read_all()
    list_src_template = FONT_LIST_SRC_TEMPLATE.read_all()
    family_template = FONT_FAMILY_TEMPLATE.read_all()
    id_template = FONT_ID_TEMPLATE.read_all()
    FONT_LIST_FILE = TYOS_SRC_DIR["os/gui/inc/t3/gui/fonts/font_list.h"]
    FONT_LIST_SRC_FILE = TYOS_SRC_DIR["os/gui/fonts/font_list.c"]
    FONT_FAMILY_FILE = TYOS_SRC_DIR["os/gui/inc/t3/gui/fonts/font_family.h"]
    FONT_ID_FILE = TYOS_SRC_DIR["os/gui/inc/t3/gui/fonts/font_id.h"]

    
    total_bytes = 0
    font_families: dict[str, McuFontFamily] = {}
    font_family_keys = []
    font_ids = []
    font_decls = []
    fam_decls = []
    font_list = []
    fam_list = []
    font_resx: list[YmlFontFamily] = []
    resx_dict: dict[str, list[str]] = {}
    
    for font in RleFont.all_fonts:
        if not font.font_family in font_families:
            font_families[font.font_family] = McuFontFamily(font.font_family)
        font_families[font.font_family].add_font(font)
        total_bytes += font.compressed_size

    for entry in sorted(font_families.items()):
        font_family = entry[1]
        log(f"Font family: {font_family.family} ({len(font_family.fonts)})")
        font_resx.append(font_family.yml)
        family_resx_name = f"RESX_FONT_FAMILY_{font_family.family.upper()}"
        resx_dict[family_resx_name] = []
        font_family.fonts.sort(key=lambda font: font.font_size)
        font_family_keys.append(f"#if {family_resx_name}")
        font_family_keys.append(f"    FONT_FAMILY_{font_family.family.upper()},")
        font_family_keys.append(f"#endif")
        font_ids.append(f"#if {family_resx_name}")
        font_decls.append(f"#if {family_resx_name}")
        font_list.append(f"#if {family_resx_name}")
        fam_list.append(f"#if {family_resx_name}")
        fam_list.append(f"    &{font_family.family}_fonts,")
        fam_list.append(f"#endif")
        fam_decls.append(f"#if {family_resx_name}")
        fam_decls.append(f"extern font_family_t {font_family.family}_fonts;")
        fam_decls.append(f"#endif")
        
        fam_src_file = TYOS_SRC_DIR[f"os/gui/fonts/{font_family.family}.c"]
        sizes_text = ", ".join(map(lambda font: str(font.font_size), font_family.fonts))
        fonts_text = ",\n".join(map(lambda font: f"        &{font.font_name}_font", font_family.fonts))
        fam_src = \
f"""
#include "t3/text.h"
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_list.h"

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_{font_family.family.upper()}

font_family_t {font_family.family}_fonts = {{
    debug_name_init("{font_family.family}")
    .id = FONT_FAMILY_{font_family.family.upper()},
    .font_type = FONT_TYPE_MCUFONT,
    .encoding = {font_family.encoding.value},
    .font_count = {len(font_family.fonts)},
    .sizes = (font_size_t[{len(font_family.fonts)}]){{ {sizes_text} }},
    .can_scale = mcu_font_family_can_scale,
    .draw_char = mcu_font_draw_char,
    .draw_text = mcu_font_draw_text,
    .draw_text_bounds = mcu_font_draw_text_bounds,
    .measure_text = mcu_font_measure_text,
    .fixed_size = true,
    .get_height = mcu_font_get_height,
    .get_font_size = mcu_font_get_size,
    .draw_text_bounds = mcu_font_draw_text_bounds,
    .fonts = (font_t*[{len(font_family.fonts)}]){{ 
{fonts_text}
    }},
}};

#endif
#endif
"""
        fam_src_file.write(fam_src)
        
        for font in font_family.fonts:
            font_resx_name = f"RESX_FONT_ID_{font.font_name.upper()}"
            resx_dict[family_resx_name].append(f"RESX_FONT_ID_{font.font_name.upper()}")
            font_ids.append(f"#if {font_resx_name}")
            font_decls.append(f"#if {font_resx_name}")
            font_list.append(f"#if {font_resx_name}")
            font_ids.append(f"    FONT_ID_{font.font_name.upper()},")
            font_decls.append(f"extern font_t {font.font_name}_font;")
            font_list.append(f"    &{font.font_name}_font,")
            font_ids.append(f"#endif")
            font_decls.append(f"#endif")
            font_list.append(f"#endif")
            src_file = TYOS_SRC_DIR[f"os/gui/fonts/{font.font_name}.c"]
            font_src = src_file.read_all()
            existing_index = font_src.find(SRC_FILE_SEARCH)
            if existing_index == -1:
                info(f"adding font decl to src file: {src_file.absolute}")
                font_src = f"#if {family_resx_name}\n#if {font_resx_name}\n\n" + font_src
                
                font_src += \
f"""
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_family.h"
#include "t3/gui/fonts/font_id.h"
#include "t3/gui/fonts/font_list.h"

font_t {font.font_name}_font = {{ 
    debug_name_init("{font.font_name}")
    .font_type = FONT_TYPE_MCUFONT,
    .font_family = &{font.font_family}_fonts,
    .id = FONT_ID_{font.font_name.upper()},
    .impl = (void *)&mf_rlefont_{font.font_name},
    .can_scale = mcu_font_can_scale,
    .draw_char = mcu_font_draw_char,
    .draw_text = mcu_font_draw_text,
    .measure_text = mcu_font_measure_text,
    .draw_char16 = mcu_font_draw_char16,
    .draw_text16 = mcu_font_draw_text16,
    .draw_text_bounds16 = mcu_font_draw_text_bounds16,
    .measure_text16 = mcu_font_measure_text16,
    .get_height = mcu_font_get_height,
    .get_font_size = mcu_font_get_size,
    .draw_text_bounds = mcu_font_draw_text_bounds,
}};

#endif
#endif
"""
                src_file.write(font_src)
            else:
                verbose(f"font decl already exists in src file: {src_file.absolute}")
            
        font_ids.append(f"#endif")
        font_decls.append(f"#endif")
        font_list.append(f"#endif")
            
    
    family_template = family_template.replace("%FONT_FAMILIES%", '\r\n'.join(font_family_keys))
    id_template = id_template.replace("%FONT_IDS%", '\r\n'.join(font_ids))    
    list_template = list_template.replace("%TOTAL_BYTES%", str(total_bytes))
    list_template = list_template.replace("%FONT_DECLS%", '\r\n'.join(font_decls))
    list_src_template = list_src_template.replace("%FONT_LIST%", '\r\n'.join(font_list))
    list_src_template = list_src_template.replace("%FAMILY_LIST%", '\r\n'.join(fam_list))
    list_template = list_template.replace("%FAM_DECLS%", '\r\n'.join(fam_decls))
    
    with FONT_RESX_FILE.open(mode="w") as resx_file:
        info(f"writing font resx file: {FONT_RESX_FILE.absolute}")
        yaml.dump(resx_dict, resx_file, indent=4)
        

    FONT_LIST_FILE.write(list_template)
    FONT_FAMILY_FILE.write(family_template)
    FONT_ID_FILE.write(id_template)
    FONT_LIST_SRC_FILE.write(list_src_template)
    info(f"font_list.h written to {FONT_LIST_FILE.absolute}")
    info(f"font_family.h written to {FONT_FAMILY_FILE.absolute}")
    info(f"font_id.h written to {FONT_ID_FILE.absolute}")
    info(f"{len(font_families)} font families created with {len(RleFont.all_fonts)} total fonts")
    info(f"total bytes: {total_bytes}")
    
    if GEN_RESX:
        info("generating resx files for cmake and other tools")
        generate_resx_cmake()
        info("resx files generated")
    
    
@click.command(cls=GtrpalCommand)
@click.option("--multithread", default=MULTITHREAD, is_flag=True, help="if true, create a thread to generate each font")
@click.option("--delete-old", default=DELETE_DATA_FILES, is_flag=True, help="if true, delete any previously generated fonts that are no longer in gen list")
@click.option("--cleanup-data", default=DELETE_DATA_FILES, is_flag=True,  help="if true, delete any generated data files after generating the font")
@click.option("--skip-existing", default=SKIP_EXISTING, is_flag=True,  help="if true, skip generating fonts that already exist")
@click.option("--copy-to-src", default=COPY_TO_SRC, is_flag=True,  help="if true, copy the generated font files to the src directory")
@click.option("--optimize", default=OPTIMIZE, type=int, help="if greater then 0, optimize the font data files this many iterations")
@click.option("--font-sizes", default=FONT_SIZES, type=int, multiple=True, help="font sizes to generate")
@click.option("--gen-resx", default=GEN_RESX, is_flag=True, help="if true, generate resx files for cmake and other tools")
@click.pass_context
def tyos_gen_fonts(ctx: click.Context, multithread: bool, delete_old, cleanup_data: bool, 
                    skip_existing: bool, copy_to_src: bool, optimize: bool, font_sizes: list[int], gen_resx: bool):
    global MULTITHREAD
    MULTITHREAD = multithread
    global DELETE_DATA_FILES
    DELETE_DATA_FILES = cleanup_data
    global COPY_TO_SRC
    COPY_TO_SRC = copy_to_src
    global SKIP_EXISTING
    SKIP_EXISTING = skip_existing
    global OPTIMIZE
    OPTIMIZE = optimize
    global FONT_SIZES
    FONT_SIZES = font_sizes
    global DELETE_NON_EXISTING
    DELETE_NON_EXISTING = delete_old
    global GEN_RESX
    GEN_RESX = gen_resx
    
    mcufont_generate_fonts()
    mcufont_create_metadata()

if __name__ == "__main__":
    # font_packer_generate_fonts()
    mcufont_generate_fonts()
    mcufont_create_metadata()