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
FONT_HEADER_TEMPLATE = GTRPAL_TEMPLATES_DIR["font.h"]


class FontRegion:
    # [[regions]]
    # font_name = 'arialbd'
    # font_size = 64
    # name = 'W'
    # atlas_width = 1024
    # atlas_height = 512
    # line_spacing = 74
    # x = 73
    # y = 0
    # w = 72
    # h = 61
    # is_rotated = true
    # advance = 60
    def __init__(self, props: dict):
        # font name is on the parent
        # self.font_name = props["font_name"]
        # self.font_size = props["font_size"]
        self.name: str = props["name"]
        # self.atlas_width = props["atlas_width"]
        # self.atlas_height = props["atlas_height"]
        # self.line_spacing = props["line_spacing"]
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



# typedef struct {
#     uint16_t bitmapOffset; ///< Pointer into GFXfont->bitmap
#     uint8_t width;         ///< Bitmap dimensions in pixels
#     uint8_t height;        ///< Bitmap dimensions in pixels
#     uint8_t xAdvance;      ///< Distance to advance cursor (x axis)
#     int8_t xOffset;        ///< X dist from cursor pos to UL corner
#     int8_t yOffset;        ///< Y dist from cursor pos to UL corner
#     uint8_t yadvance;    ///< Newline distance (y axis)
# } gfx_glyph_t;

# const gfx_glyph_t __mono_oblique_12pt_7b_glyph[] = {
#     (gfx_glyph_t){0, 0, 0, 14, 0, 1},        // 0x20 ' '
#     (gfx_glyph_t){0, 4, 15, 14, 6, -14},     // 0x21 '!'
#     (gfx_glyph_t){8, 8, 7, 14, 5, -14},      // 0x22 '"'
def generate_font_header(font: PackedFont):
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
    
    # const gfx_glyph_t __mono_oblique_12pt_7b_glyph[] = {
    # (gfx_glyph_t){0, 0, 0, 14, 0, 1},        // 0x20 ' '
    # (gfx_glyph_t){0, 4, 15, 14, 6, -14},     // 0x21 '!'
    # (gfx_glyph_t){8, 8, 7, 14, 5, -14},      // 0x22 '"'
    # (gfx_glyph_t){15, 11, 16, 14, 3, -14},   // 0x23 '#'
    # (gfx_glyph_t){37, 10, 18, 14, 4, -15},   // 0x24 '$'
    # (gfx_glyph_t){60, 11, 15, 14, 3, -14},   // 0x25 '%'
    # }
    
    # const uint8_t __mono_oblique_12pt_7b_bmp[] = {
    #     0x11, 0x11, 0x12, 0x22, 0x22, 0x00, 0x0E, 0xE0, 0xE7, 0xE7, 0xC6, 0xC6,
    #     0xC6, 0x84, 0x84, 0x02, 0x40, 0x88, 0x12, 0x02, 0x40, 0x48, 0x7F, 0xC2,
    #     0x40, 0x48, 0x11, 0x1F, 0xF8, 0x48, 0x09, 0x02, 0x40, 0x48, 0x09, 0x02,
    #     0x20, 0x02, 0x01, 0x00, 0xF4, 0xC3, 0x60, 0x50, 0x04, 0x00, 0xC0, 0x0F,
    #     0x00, 0x60, 0x0A, 0x02, 0x81, 0x30, 0xC7, 0xC0, 0x80, 0x20, 0x08, 0x00,
    #     0x0E, 0x02, 0x20, 0x84, 0x10, 0x82, 0x20, 0x38, 0x00, 0x38, 0x38, 0x38,
    # }
    
    # const gfx_font_t __mono_oblique_12pt_7b = {
    #     .bitmap = (uint8_t*)__mono_oblique_12pt_7b_bmp,
    #     .glyph = (gfx_glyph_t*)__mono_oblique_12pt_7b_glyph, 
    #     .first = 0x20, 
    #     .last = 0x7E, 
    #     .yadvance = 24,
    #     .subset = NULL
    # };

    # font_t mono_oblique_12pt_7b_font = {
    #     .font_type = FONT_TYPE_GFX_GLYPH,
    #     .can_scale = font_caps_false,
    #     .draw_char = gfx_font_draw_char,
    #     .draw_text = gfx_font_draw_text,
    #     .measure_text = gfx_font_measure_text,
    #     .get_height = gfx_font_get_height,
    #     .get_font_size = gfx_font_get_size,
    #     .impl = (void *)&__mono_oblique_12pt_7b
    # };

    # __initializer__(mono_oblique_7b_font,
    #     font_register(&mono_oblique_12pt_7b_font);
    # )
    pass


def generate_fonts():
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
            generate_font_header(font)            

if __name__ == "__main__":
    generate_fonts()