from logging import debug
from gtrpal.nuklear.__init__ import *
from gtrpal.utils.proc import *
import tomllib as toml
from PIL import Image


CWD = GTRPAL_DIR["tools/py/gtrpal/nuklear"]
FONTS_IN_DIR = CWD["fonts"]
FONTS_OUT_DIR = CWD["fonts_packed"]
FONTS_OUT_DIR.mkdir(exist_ok=True)

FONT_PACKER = CWD["font-packer"]
MCUFONT = CWD["mcufont"]
FONT_HEADER_TEMPLATE = GTRPAL_TEMPLATES_DIR["font.h"]

CHAR_RANGES = [range(0, 0xff), range(0x2010, 0x2015)]
# CHARS = 0-255 0x2010-0x2015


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




# FONT_SIZES = [8, 12, 16, 20, 24, 32]
FONT_SIZES = [12]


def __mcufont(cmd: str, *args):
    log(f"calling: mcufont {cmd} {' '.join(args)}")
    proc = run_proc([MCUFONT.absolute, cmd, *args], cwd=CWD)
    if proc.return_code != 0:
        error(f"command: 'mcufont {cmd} {' '.join(args)}' failed with code {proc.return_code}")
    if proc.stdout:
        log(proc.stdout)
    if proc.stderr:
        log(proc.stderr, color=AnsiColors.RED, io=sys.stderr)
        
    return proc
    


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
def mcufont_generate_fonts():
    log("mcufont_generate_fonts()")
    log(MCUFONT.absolute)

    for file, depth in FONTS_IN_DIR.walk(include=[".ttf"]):
        if file.is_dir:
            continue
        if file.exists and file.is_file and file.ext == ".ttf":
            for font_size in FONT_SIZES:
                log(f"Generating font: {file.name_without_ext}")
                
                __mcufont("import_ttf", file.absolute, str(font_size))
                # proc = run_proc([MCUFONT.absolute, "import_ttf", file.absolute, font_size], cwd=CWD) 
                # if proc.stdout:
                #     log(proc.stdout)
                # if proc.stderr:
                #     log(proc.stderr, color=AnsiColors.RED, io=sys.stderr)
                    
                # if proc.return_code != 0:
                #     error(f"Font generator failed with code {proc.return_code}")
                #     continue
                
                dat_file = FONTS_IN_DIR[f"{file.name_without_ext}{font_size}.dat"]
                if not dat_file.exists:
                    error(f"Font data file not found: {dat_file.absolute}")
                    continue
                log(f"font data file generated: {dat_file.absolute}")
                
                dat_file = dat_file.move_to(FONTS_OUT_DIR, overwrite=True)
                log(f"font data file moved to: {dat_file.absolute}")
                

                # Glyph count:       154
                # Glyph bbox:        12x14 pixels
                # Uncompressed size: 12936 bytes
                # Compressed size:   9332 bytes
                # Bytes per glyph:   60
                size_info = __mcufont("rlefont_size", dat_file.absolute).stdout
                info(f"font data file size: {size_info}")
                size_info = size_info.split("\n")
                for line in size_info:
                    if line.startswith("Glyph count:"):
                        glyph_count = int(line.split(":")[1].strip())
                    if line.startswith("Glyph bbox:"):
                        bbox = line.replace(" pixels", "").split(":")[1].strip().split("x")
                        bbox = (int(bbox[0]), int(bbox[1]))
                    if line.startswith("Uncompressed size:"):
                        uncompressed_size = int(line.replace(" bytes", "").split(":")[1].strip())
                    if line.startswith("Compressed size:"):
                        compressed_size = int(line.replace(" bytes", "").split(":")[1].strip())
                    if line.startswith("Bytes per glyph:"):
                        bytes_per_glyph = int(line.split(":")[1].strip())
                log(f"font data file size: {glyph_count} glyphs, {bbox[0]}x{bbox[1]} pixels, {uncompressed_size} bytes uncompressed, {compressed_size} bytes compressed, {bytes_per_glyph} bytes per glyph")
                
                ranges = []
                for range in CHAR_RANGES:
                    if glyph_count > range.stop:
                        ranges.append(range)
                    else:
                        info(f"skipping range: {hex(range.start)}-{hex(range.stop)}")

                if len(ranges) > 0:  
                    ranges = list(map(lambda range: f"{hex(range.start)}-{hex(range.stop)}", ranges))

                    verbose(f"filtering font data file: {dat_file.absolute}, ranges: {', '.join(ranges)}")
                    __mcufont("filter", dat_file.absolute, *ranges)
                
                # verbose("optimizing font data file")
                # __mcufont("rlefont_optimize", dat_file.absolute)
                
                out_file = FONTS_OUT_DIR[f"{file.name_without_ext}{font_size}.c"]
                out_file.parent.mkdir(exist_ok=True)
                verbose("exporting font data file to C source code")
                
                __mcufont("rlefont_export", dat_file.absolute, out_file.absolute)
                verbose(f"font data file exported to: {out_file.absolute}")
                
                info(f"successfully generated font: {file.name_without_ext} {font_size}")                
        else:
            warn(f"Skipping invalid path node: {file.absolute}")



if __name__ == "__main__":
    # font_packer_generate_fonts()
    mcufont_generate_fonts()