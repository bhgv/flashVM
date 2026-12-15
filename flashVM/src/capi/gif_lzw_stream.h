/* Copyright (c) 2026 bhgv
 * EN: Incremental GIF dictionary and bit state, independent of sub-block framing.
 * RU: Словарь и битовое состояние GIF между порциями, отдельно от формата блоков.
 */
#ifndef FVM_GIF_LZW_STREAM_H
#define FVM_GIF_LZW_STREAM_H
#include <stddef.h>

#define FVM_GIF_LZW_MAX_BITS 12U /* GIF maximum width of an LZW code. */
#define FVM_GIF_LZW_CODES (1U << FVM_GIF_LZW_MAX_BITS) /* Maximum dictionary extent. */

typedef struct FVM_GifLzw
{
    unsigned short prefix[FVM_GIF_LZW_CODES]; /* Earlier code for each defined dictionary entry. */
    unsigned char suffix[FVM_GIF_LZW_CODES]; /* Appended palette index for that entry. */
    unsigned char reverse[FVM_GIF_LZW_CODES]; /* Expansion staged in reverse pixel order. */
    unsigned long pending; /* Unconsumed bits, least-significant bit first. */
    unsigned bits; /* Number of valid bits in pending. */
    unsigned minimum; /* Minimum code width advertised by the image. */
    unsigned width; /* Number of bits in the current code. */
    unsigned clear; /* Dictionary reset code above the literals. */
    unsigned next; /* First unassigned code. */
    unsigned previous; /* Last non-control code or FVM_GIF_LZW_CODES. */
    unsigned first; /* First palette index of the last expanded string. */
    int ended; /* An end-of-information code was seen. */
} FVM_GifLzw;

typedef int (*FVM_GifLzwPixel)(void *state, unsigned index); /* Borrowed pixel sink. Zero rejects the index. */


/* EN: Initialize lzw with a validated minimum code width.
 * RU: Подготовить lzw с проверенной минимальной шириной кода. */
void fvm_gif_lzw_begin(FVM_GifLzw *lzw, unsigned minimum);


/* EN: Consume count borrowed data bytes, emitting indices through pixel(state, index).
 * Retain only code/bit state. Return zero on malformed codes or sink rejection.
 * RU: Прочитать count заимствованных байтов, передавая индексы pixel(state, index).
 * Удерживать только состояние кодов и битов. Вернуть ноль при ошибке кода или приёмника. */
int fvm_gif_lzw_feed(FVM_GifLzw *lzw, const unsigned char *bytes, size_t count,
                     FVM_GifLzwPixel pixel, void *state);
#endif
