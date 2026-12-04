/* Copyright (c) 2026 bhgv
 * EN: Private source identity for normalized SWF outline faces.
 * RU: Закрытые идентификаторы источников контурных шрифтов SWF.
 */
#ifndef FVM_TEXT_EMBEDDED_FONT_CONSTANTS_H
#define FVM_TEXT_EMBEDDED_FONT_CONSTANTS_H /* Guard the private namespace and hash constants. */

#define FVM_TEXT_EMBEDDED_KEY_TAG 0x80U /* Private source prefix beyond ordinary variant slots. */
#define FVM_TEXT_EMBEDDED_KEY_BYTES 6U /* Namespace bytes followed by a face hash. */
#define FVM_TEXT_FACE_HASH_START 2166136261UL /* Initial FNV-1a state for source identity. */
#define FVM_TEXT_FACE_HASH_FACTOR 16777619UL /* FNV-1a multiplication constant. */
#define FVM_TEXT_FACE_HASH_MASK 0xffffffffUL /* Mask the hash to 32 bits on LP64. */
#endif
