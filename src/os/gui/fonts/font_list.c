#include "t3/gui/fonts.h"
#include "t3/gui/fonts/font_id.h"
#include "t3/gui/fonts/font_list.h"


#if OS_CAPS(GUI_FONTS)

font_t *font_list[FONT_ID_COUNT] = {
#if RESX_FONT_FAMILY_ARIAL
#if RESX_FONT_ID_ARIAL_8
    &arial_8_font,
#endif
#if RESX_FONT_ID_ARIAL_12
    &arial_12_font,
#endif
#if RESX_FONT_ID_ARIAL_16
    &arial_16_font,
#endif
#if RESX_FONT_ID_ARIAL_20
    &arial_20_font,
#endif
#if RESX_FONT_ID_ARIAL_24
    &arial_24_font,
#endif
#if RESX_FONT_ID_ARIAL_32
    &arial_32_font,
#endif
#if RESX_FONT_ID_ARIAL_48
    &arial_48_font,
#endif
#if RESX_FONT_ID_ARIAL_64
    &arial_64_font,
#endif
#if RESX_FONT_ID_ARIAL_96
    &arial_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_ARIALBD
#if RESX_FONT_ID_ARIALBD_8
    &arialbd_8_font,
#endif
#if RESX_FONT_ID_ARIALBD_12
    &arialbd_12_font,
#endif
#if RESX_FONT_ID_ARIALBD_16
    &arialbd_16_font,
#endif
#if RESX_FONT_ID_ARIALBD_20
    &arialbd_20_font,
#endif
#if RESX_FONT_ID_ARIALBD_24
    &arialbd_24_font,
#endif
#if RESX_FONT_ID_ARIALBD_32
    &arialbd_32_font,
#endif
#if RESX_FONT_ID_ARIALBD_48
    &arialbd_48_font,
#endif
#if RESX_FONT_ID_ARIALBD_64
    &arialbd_64_font,
#endif
#if RESX_FONT_ID_ARIALBD_96
    &arialbd_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_ARIBLK
#if RESX_FONT_ID_ARIBLK_8
    &ariblk_8_font,
#endif
#if RESX_FONT_ID_ARIBLK_12
    &ariblk_12_font,
#endif
#if RESX_FONT_ID_ARIBLK_16
    &ariblk_16_font,
#endif
#if RESX_FONT_ID_ARIBLK_20
    &ariblk_20_font,
#endif
#if RESX_FONT_ID_ARIBLK_24
    &ariblk_24_font,
#endif
#if RESX_FONT_ID_ARIBLK_32
    &ariblk_32_font,
#endif
#if RESX_FONT_ID_ARIBLK_48
    &ariblk_48_font,
#endif
#if RESX_FONT_ID_ARIBLK_64
    &ariblk_64_font,
#endif
#if RESX_FONT_ID_ARIBLK_96
    &ariblk_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_COUSINE_REGULAR
#if RESX_FONT_ID_COUSINE_REGULAR_8
    &cousine_regular_8_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_12
    &cousine_regular_12_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_16
    &cousine_regular_16_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_20
    &cousine_regular_20_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_24
    &cousine_regular_24_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_32
    &cousine_regular_32_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_48
    &cousine_regular_48_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_64
    &cousine_regular_64_font,
#endif
#if RESX_FONT_ID_COUSINE_REGULAR_96
    &cousine_regular_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_DROID_SANS
#if RESX_FONT_ID_DROID_SANS_8
    &droid_sans_8_font,
#endif
#if RESX_FONT_ID_DROID_SANS_12
    &droid_sans_12_font,
#endif
#if RESX_FONT_ID_DROID_SANS_16
    &droid_sans_16_font,
#endif
#if RESX_FONT_ID_DROID_SANS_20
    &droid_sans_20_font,
#endif
#if RESX_FONT_ID_DROID_SANS_24
    &droid_sans_24_font,
#endif
#if RESX_FONT_ID_DROID_SANS_32
    &droid_sans_32_font,
#endif
#if RESX_FONT_ID_DROID_SANS_48
    &droid_sans_48_font,
#endif
#if RESX_FONT_ID_DROID_SANS_64
    &droid_sans_64_font,
#endif
#if RESX_FONT_ID_DROID_SANS_96
    &droid_sans_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_FA_REGULAR
#if RESX_FONT_ID_FA_REGULAR_8
    &fa_regular_8_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_12
    &fa_regular_12_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_16
    &fa_regular_16_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_20
    &fa_regular_20_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_24
    &fa_regular_24_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_32
    &fa_regular_32_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_48
    &fa_regular_48_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_64
    &fa_regular_64_font,
#endif
#if RESX_FONT_ID_FA_REGULAR_96
    &fa_regular_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_FA_SOLID
#if RESX_FONT_ID_FA_SOLID_8
    &fa_solid_8_font,
#endif
#if RESX_FONT_ID_FA_SOLID_12
    &fa_solid_12_font,
#endif
#if RESX_FONT_ID_FA_SOLID_16
    &fa_solid_16_font,
#endif
#if RESX_FONT_ID_FA_SOLID_20
    &fa_solid_20_font,
#endif
#if RESX_FONT_ID_FA_SOLID_24
    &fa_solid_24_font,
#endif
#if RESX_FONT_ID_FA_SOLID_32
    &fa_solid_32_font,
#endif
#if RESX_FONT_ID_FA_SOLID_48
    &fa_solid_48_font,
#endif
#if RESX_FONT_ID_FA_SOLID_64
    &fa_solid_64_font,
#endif
#if RESX_FONT_ID_FA_SOLID_96
    &fa_solid_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_FONT_AWESOME
#if RESX_FONT_ID_FONT_AWESOME_8
    &font_awesome_8_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_12
    &font_awesome_12_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_16
    &font_awesome_16_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_20
    &font_awesome_20_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_24
    &font_awesome_24_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_32
    &font_awesome_32_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_48
    &font_awesome_48_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_64
    &font_awesome_64_font,
#endif
#if RESX_FONT_ID_FONT_AWESOME_96
    &font_awesome_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_KARLA_REGULAR
#if RESX_FONT_ID_KARLA_REGULAR_8
    &karla_regular_8_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_12
    &karla_regular_12_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_16
    &karla_regular_16_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_20
    &karla_regular_20_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_24
    &karla_regular_24_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_32
    &karla_regular_32_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_48
    &karla_regular_48_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_64
    &karla_regular_64_font,
#endif
#if RESX_FONT_ID_KARLA_REGULAR_96
    &karla_regular_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_KENVECTOR_FUTURE
#if RESX_FONT_ID_KENVECTOR_FUTURE_8
    &kenvector_future_8_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_12
    &kenvector_future_12_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_16
    &kenvector_future_16_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_20
    &kenvector_future_20_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_24
    &kenvector_future_24_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_32
    &kenvector_future_32_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_48
    &kenvector_future_48_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_64
    &kenvector_future_64_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_96
    &kenvector_future_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_KENVECTOR_FUTURE_THIN
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_8
    &kenvector_future_thin_8_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_12
    &kenvector_future_thin_12_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_16
    &kenvector_future_thin_16_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_20
    &kenvector_future_thin_20_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_24
    &kenvector_future_thin_24_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_32
    &kenvector_future_thin_32_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_48
    &kenvector_future_thin_48_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_64
    &kenvector_future_thin_64_font,
#endif
#if RESX_FONT_ID_KENVECTOR_FUTURE_THIN_96
    &kenvector_future_thin_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_MUSISYNC
#if RESX_FONT_ID_MUSISYNC_8
    &musisync_8_font,
#endif
#if RESX_FONT_ID_MUSISYNC_12
    &musisync_12_font,
#endif
#if RESX_FONT_ID_MUSISYNC_16
    &musisync_16_font,
#endif
#if RESX_FONT_ID_MUSISYNC_20
    &musisync_20_font,
#endif
#if RESX_FONT_ID_MUSISYNC_24
    &musisync_24_font,
#endif
#if RESX_FONT_ID_MUSISYNC_32
    &musisync_32_font,
#endif
#if RESX_FONT_ID_MUSISYNC_48
    &musisync_48_font,
#endif
#if RESX_FONT_ID_MUSISYNC_64
    &musisync_64_font,
#endif
#if RESX_FONT_ID_MUSISYNC_96
    &musisync_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_NOTO_MUSIC
#if RESX_FONT_ID_NOTO_MUSIC_8
    &noto_music_8_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_12
    &noto_music_12_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_16
    &noto_music_16_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_20
    &noto_music_20_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_24
    &noto_music_24_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_32
    &noto_music_32_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_48
    &noto_music_48_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_64
    &noto_music_64_font,
#endif
#if RESX_FONT_ID_NOTO_MUSIC_96
    &noto_music_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_PROGGY_CLEAN
#if RESX_FONT_ID_PROGGY_CLEAN_8
    &proggy_clean_8_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_12
    &proggy_clean_12_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_16
    &proggy_clean_16_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_20
    &proggy_clean_20_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_24
    &proggy_clean_24_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_32
    &proggy_clean_32_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_48
    &proggy_clean_48_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_64
    &proggy_clean_64_font,
#endif
#if RESX_FONT_ID_PROGGY_CLEAN_96
    &proggy_clean_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_PROGGY_TINY
#if RESX_FONT_ID_PROGGY_TINY_8
    &proggy_tiny_8_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_12
    &proggy_tiny_12_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_16
    &proggy_tiny_16_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_20
    &proggy_tiny_20_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_24
    &proggy_tiny_24_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_32
    &proggy_tiny_32_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_48
    &proggy_tiny_48_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_64
    &proggy_tiny_64_font,
#endif
#if RESX_FONT_ID_PROGGY_TINY_96
    &proggy_tiny_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_RALEWAY_BOLD
#if RESX_FONT_ID_RALEWAY_BOLD_8
    &raleway_bold_8_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_12
    &raleway_bold_12_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_16
    &raleway_bold_16_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_20
    &raleway_bold_20_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_24
    &raleway_bold_24_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_32
    &raleway_bold_32_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_48
    &raleway_bold_48_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_64
    &raleway_bold_64_font,
#endif
#if RESX_FONT_ID_RALEWAY_BOLD_96
    &raleway_bold_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_ROBOTO_BOLD
#if RESX_FONT_ID_ROBOTO_BOLD_8
    &roboto_bold_8_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_12
    &roboto_bold_12_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_16
    &roboto_bold_16_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_20
    &roboto_bold_20_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_24
    &roboto_bold_24_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_32
    &roboto_bold_32_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_48
    &roboto_bold_48_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_64
    &roboto_bold_64_font,
#endif
#if RESX_FONT_ID_ROBOTO_BOLD_96
    &roboto_bold_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_ROBOTO_LIGHT
#if RESX_FONT_ID_ROBOTO_LIGHT_8
    &roboto_light_8_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_12
    &roboto_light_12_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_16
    &roboto_light_16_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_20
    &roboto_light_20_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_24
    &roboto_light_24_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_32
    &roboto_light_32_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_48
    &roboto_light_48_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_64
    &roboto_light_64_font,
#endif
#if RESX_FONT_ID_ROBOTO_LIGHT_96
    &roboto_light_96_font,
#endif
#endif
#if RESX_FONT_FAMILY_ROBOTO_REGULAR
#if RESX_FONT_ID_ROBOTO_REGULAR_8
    &roboto_regular_8_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_12
    &roboto_regular_12_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_16
    &roboto_regular_16_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_20
    &roboto_regular_20_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_24
    &roboto_regular_24_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_32
    &roboto_regular_32_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_48
    &roboto_regular_48_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_64
    &roboto_regular_64_font,
#endif
#if RESX_FONT_ID_ROBOTO_REGULAR_96
    &roboto_regular_96_font,
#endif
#endif
};

font_family_t *font_family_list[FONT_FAMILY_COUNT] = {
#if RESX_FONT_FAMILY_ARIAL
    &arial_fonts,
#endif
#if RESX_FONT_FAMILY_ARIALBD
    &arialbd_fonts,
#endif
#if RESX_FONT_FAMILY_ARIBLK
    &ariblk_fonts,
#endif
#if RESX_FONT_FAMILY_COUSINE_REGULAR
    &cousine_regular_fonts,
#endif
#if RESX_FONT_FAMILY_DROID_SANS
    &droid_sans_fonts,
#endif
#if RESX_FONT_FAMILY_FA_REGULAR
    &fa_regular_fonts,
#endif
#if RESX_FONT_FAMILY_FA_SOLID
    &fa_solid_fonts,
#endif
#if RESX_FONT_FAMILY_FONT_AWESOME
    &font_awesome_fonts,
#endif
#if RESX_FONT_FAMILY_KARLA_REGULAR
    &karla_regular_fonts,
#endif
#if RESX_FONT_FAMILY_KENVECTOR_FUTURE
    &kenvector_future_fonts,
#endif
#if RESX_FONT_FAMILY_KENVECTOR_FUTURE_THIN
    &kenvector_future_thin_fonts,
#endif
#if RESX_FONT_FAMILY_MUSISYNC
    &musisync_fonts,
#endif
#if RESX_FONT_FAMILY_NOTO_MUSIC
    &noto_music_fonts,
#endif
#if RESX_FONT_FAMILY_PROGGY_CLEAN
    &proggy_clean_fonts,
#endif
#if RESX_FONT_FAMILY_PROGGY_TINY
    &proggy_tiny_fonts,
#endif
#if RESX_FONT_FAMILY_RALEWAY_BOLD
    &raleway_bold_fonts,
#endif
#if RESX_FONT_FAMILY_ROBOTO_BOLD
    &roboto_bold_fonts,
#endif
#if RESX_FONT_FAMILY_ROBOTO_LIGHT
    &roboto_light_fonts,
#endif
#if RESX_FONT_FAMILY_ROBOTO_REGULAR
    &roboto_regular_fonts,
#endif
};

#endif