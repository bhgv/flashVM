/* Copyright (c) 2026 bhgv
 * EN: Borrowed alignment descriptors for a finite explicit tab grid.
 * RU: Заимствованные описания выравнивания конечной явной сетки табуляции.
 */
#ifndef FVM_TEXT_LAYOUT_TAB_ALIGNMENT_H
#define FVM_TEXT_LAYOUT_TAB_ALIGNMENT_H
#include <stddef.h>

#define FVM_TEXT_TAB_MAX_TOKEN_BYTES 64U /* Bounded UTF-8 token / Лимит токена UTF-8. */


/* EN: Anchor of the shaped field after a tab.
 * RU: Точка привязки сформированного поля после табуляции. */
typedef enum FVM_TextTabAnchor
{
    FVM_TEXT_TAB_START,   /* Leading pen / Начальное перо. */
    FVM_TEXT_TAB_CENTER,  /* Half logical advance / Половина продвижения. */
    FVM_TEXT_TAB_END,     /* Trailing pen / Конечное перо. */
    FVM_TEXT_TAB_DECIMAL  /* First token start / Начало первого токена. */
} FVM_TextTabAnchor;


/* EN: Parallel to the explicit position array, borrowed for synchronous calls.
 * RU: Параллельно массиву явных позиций, заимствовано на синхронный вызов. */
typedef struct FVM_TextTabAlignment
{
    int anchor;          /* FVM_TextTabAnchor value / Значение FVM_TextTabAnchor. */
    const char *token;   /* Counted UTF-8, no terminator needed / UTF-8 с длиной. */
    size_t token_size;   /* Bytes, zero means end anchor / Байты, ноль — конец. */
} FVM_TextTabAlignment;

#endif
