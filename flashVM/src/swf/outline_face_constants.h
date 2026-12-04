/* Copyright (c) 2026 bhgv
 * EN: TrueType wire values and outline limits for the embedded face encoder.
 * RU: Константы TrueType и пределы контуров при кодировании встроенного шрифта.
 */
#ifndef FVM_SWF_OUTLINE_FACE_CONSTANTS_H
#define FVM_SWF_OUTLINE_FACE_CONSTANTS_H /* Isolate the private sfnt wire constants. */

#define FVM_SFNT_VERSION 0x00010000UL /* TrueType scaler and version for the basic tables. */
#define FVM_SFNT_MAGIC 0x5f0f3cf5UL  /* Required 'head' magic. */
#define FVM_SFNT_CHECKSUM 0xb1b0afbaUL /* Whole-file checksum with the adjustment stored. */
#define FVM_SFNT_GLYPH_LIMIT 65534U /* Reserve glyph zero within maxp's UI16 count. */
#define FVM_SFNT_CODE_COUNT 65536U /* BMP code space of a DefineFont2/3 table. */
#define FVM_SFNT_ON_CURVE 1U /* 'glyf' point has an explicit on-curve coordinate. */
#define FVM_SFNT_CMAP_FORMAT 12U /* Unicode sequential mapping groups. */
#define FVM_SFNT_BOLD 0x01U /* Bold style bit in the head macStyle. */
#define FVM_SFNT_ITALIC 0x02U /* Italic style bit in the head macStyle. */
#define FVM_SFNT_FONT3_EM 10240L /* Half-resolution font units for DefineFont3. */
#define FVM_SFNT_VALUE_LOW (-32768L) /* Minimum signed glyph coordinate or delta. */
#define FVM_SFNT_VALUE_HIGH 32767L /* Maximum signed glyph coordinate or delta. */
#define FVM_SFNT_KERN_HORIZONTAL 1U /* Horizontal kerning, format 0. */
#define FVM_SFNT_KERN_HEADER_BYTES 14U /* Bytes before the first format-zero pair. */
#define FVM_SFNT_KERN_PAIR_BYTES 6U /* Two glyph IDs and a signed word adjustment. */
#define FVM_SFNT_KERN_MAX_PAIRS 10920U /* A subtable's byte length fits an unsigned word. */
#endif
