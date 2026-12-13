/* Copyright (c) 2026 bhgv
 * EN: Wire constants and resource limits for SWF glyph text.
 * RU: Константы формата и пределы ресурсов встроенного текста SWF.
 */
#ifndef FVM_SWF_TEXT_TAGS_H
#define FVM_SWF_TEXT_TAGS_H /* Guard the glyph and text tag constants. */

#define FVM_SWF_TAG_DEFINE_FONT 10U            /* Legacy glyph outlines. */
#define FVM_SWF_TAG_DEFINE_TEXT 11U            /* Positioned glyph runs with RGB colors. */
#define FVM_SWF_TAG_DEFINE_FONT_INFO 13U       /* Code map and name for DefineFont. */
#define FVM_SWF_TAG_DEFINE_TEXT2 33U           /* Positioned glyph runs with RGBA colors. */
#define FVM_SWF_TAG_DEFINE_EDIT_TEXT 37U       /* Authored dynamic or input TextField. */
#define FVM_SWF_TAG_DEFINE_FONT2 48U           /* Embedded outlines, code map and optional layout. */
#define FVM_SWF_TAG_DEFINE_FONT_INFO2 62U      /* Legacy font information with language code. */
#define FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES 73U /* Optional SWF 8 glyph hinting zones. */
#define FVM_SWF_TAG_CSM_TEXT_SETTINGS 74U      /* Optional SWF 8 text antialias parameters. */
#define FVM_SWF_TAG_DEFINE_FONT3 75U           /* DefineFont2 layout with higher outline resolution. */
#define FVM_SWF_TAG_DEFINE_FONT_NAME 88U        /* SWF 9 full font name and copyright metadata. */
#define FVM_SWF_FONT_HAS_LAYOUT 0x80U         /* The code map is followed by font metrics. */
#define FVM_SWF_FONT_WIDE_OFFSETS 0x08U        /* Offsets in DefineFont2/3 are UI32. */
#define FVM_SWF_FONT_WIDE_CODES 0x04U          /* Character and kerning codes are UI16. */
#define FVM_SWF_FONT_ITALIC 0x02U              /* DefineFont2/3 contains italic glyphs. */
#define FVM_SWF_FONT_BOLD 0x01U                /* DefineFont2/3 contains bold glyphs. */
#define FVM_SWF_FONT_INFO_WIDE_CODES 0x01U     /* DefineFontInfo codes are UI16. */
#define FVM_SWF_NARROW_OFFSET_BYTES 2U         /* Width of legacy font offsets. */
#define FVM_SWF_WIDE_OFFSET_BYTES 4U           /* Width of wide font offsets. */
#define FVM_SWF_FONT_LAYOUT_HEADER_BYTES 6U   /* Ascender, descender and leading. */
#define FVM_SWF_FONT_EM_UNITS 1024.0           /* DefineFont and DefineFont2 outline resolution. */
#define FVM_SWF_FONT3_EM_UNITS 20480.0         /* DefineFont3 outline resolution. */
#define FVM_SWF_FONT_ZONE_COUNT 2U            /* Horizontal and vertical alignment zone records. */
#define FVM_SWF_FONT_ZONE_BYTES 4U            /* Binary16 position and extent per zone. */
#define FVM_SWF_FONT_ZONE_RESERVED_MASK 0xfcU /* Unused bits in the zone axis mask. */
#define FVM_SWF_FONT_HINT_RESERVED_MASK 0x3fU /* Unused bits in the font hint table selector. */
#define FVM_SWF_TEXT_STYLE 0x80U              /* High bit distinguishes a text record from End. */
#define FVM_SWF_TEXT_RESERVED 0x70U           /* Unused bits in a text record header. */
#define FVM_SWF_TEXT_HAS_FONT 0x08U           /* Font ID and text height follow. */
#define FVM_SWF_TEXT_HAS_COLOR 0x04U          /* An RGB or RGBA color follows. */
#define FVM_SWF_TEXT_HAS_Y 0x02U              /* A signed twip baseline offset follows. */
#define FVM_SWF_TEXT_HAS_X 0x01U              /* A signed twip pen offset follows. */
#define FVM_SWF_TEXT_MAX_GLYPH_BITS 16U       /* Font glyph counts are at most UI16. */
#define FVM_SWF_TEXT_MAX_ADVANCE_BITS 32U     /* Maximum signed bit field for an advance. */
#define FVM_SWF_CSM_RECORD_BYTES 12U         /* Text ID, flags, two FLOATs and reserved byte. */
#define FVM_SWF_CSM_RESERVED_FLAGS 0x07U     /* Unused low bits of the packed antialias flags. */
#define FVM_SWF_TEXT_GLYPH_COMMAND_LIMIT 262144U /* Bound decoded outline and expanded text work per SWF import. */
#define FVM_SWF_TEXT_INSTANCE_COMMAND_LIMIT 65536U /* Bound expanded glyph commands per text symbol. */

#define FVM_SWF_EDIT_HAS_TEXT 0x8000U       /* A terminated initial string follows the variable name. */
#define FVM_SWF_EDIT_WORD_WRAP 0x4000U      /* Wrap visual lines within the authored box. */
#define FVM_SWF_EDIT_MULTILINE 0x2000U      /* Preserve hard line breaks. */
#define FVM_SWF_EDIT_PASSWORD 0x1000U       /* Mask each displayed character. */
#define FVM_SWF_EDIT_READ_ONLY 0x0800U      /* Disable user edits while keeping script writes. */
#define FVM_SWF_EDIT_HAS_COLOR 0x0400U      /* Initial RGBA value follows font information. */
#define FVM_SWF_EDIT_HAS_MAX_LENGTH 0x0200U /* UI16 maximum length used by input fields. */
#define FVM_SWF_EDIT_HAS_FONT 0x0100U       /* Font ID and height follow. */
#define FVM_SWF_EDIT_HAS_FONT_CLASS 0x0080U /* Introduced after SWF 8. */
#define FVM_SWF_EDIT_AUTO_SIZE 0x0040U      /* Reflow the field to its contents. */
#define FVM_SWF_EDIT_HAS_LAYOUT 0x0020U     /* Alignment, margins, indent and leading are present. */
#define FVM_SWF_EDIT_NO_SELECT 0x0010U      /* Disable user pointer selection. */
#define FVM_SWF_EDIT_BORDER 0x0008U         /* Draw the field's authoring border. */
#define FVM_SWF_EDIT_HTML 0x0002U           /* Initial text is HTML rather than plaintext. */
#define FVM_SWF_EDIT_USE_OUTLINES 0x0001U   /* Draw embedded glyphs rather than a device font. */
#define FVM_SWF_EDIT_LAYOUT_ALIGN_JUSTIFY 3U /* Largest valid alignment selector. */

#endif
