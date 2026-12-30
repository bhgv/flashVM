/* Copyright (c) 2026 bhgv
 * EN: DVI1 normalized input on ordinary read-only VFS files.
 * RU: Нормализованный ввод DVI1 в обычных файлах VFS только для чтения.
 */
#ifndef STYXRPC_INPUT_STREAM_H
#define STYXRPC_INPUT_STREAM_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_INPUT_BYTES 64U /* Exact size of one little-endian record. */
#define STYXRPC_INPUT_TEXT_BYTES 32U /* Maximum complete UTF-8 bytes per record. */
#define STYXRPC_INPUT_SCALE 256.0 /* Fixed-point units per pixel or wheel line. */
#define STYXRPC_INPUT_MAX_CONTACTS 16U /* Maximum declared simultaneous contacts. */
#define STYXRPC_INPUT_CTL_BYTES 128U /* Metadata buffer including terminator. */
#define STYXRPC_INPUT_CTL_FORMAT "enc dvi1\ncontacts %u\n" /* Exact immutable ASCII metadata. */
#define STYXRPC_INPUT_CTL_RETIRE_OFFSET 128U /* One-byte deferred-clunk observation. */
#define STYXRPC_INPUT_CTL_RETIRING 0U /* A clunked cookie still exists. */
#define STYXRPC_INPUT_CTL_IDLE 1U /* No clunked cookie is retained. */
#define STYXRPC_INPUT_KEY 1U /* Flash key transition. */
#define STYXRPC_INPUT_POINTER 2U /* Move/press/release in stage coordinates. */
#define STYXRPC_INPUT_WHEEL 3U /* Signed vertical wheel lines. */
#define STYXRPC_INPUT_TEXT 4U /* Counted committed UTF-8. */
#define STYXRPC_INPUT_RESET 5U /* Lost authority/focus, no synthetic click. */
#define STYXRPC_INPUT_TOUCH 6U /* Explicit touch sample. */
#define STYXRPC_INPUT_PRIMARY 1U /* Primary mouse button or touch flag. */
#define STYXRPC_INPUT_MIDDLE 2U /* Middle mouse button. */
#define STYXRPC_INPUT_SECONDARY 3U /* Secondary click, phase release only. */
#define STYXRPC_INPUT_CAPS 1U /* Key Caps Lock toggle flag. */
#define STYXRPC_INPUT_NUM 2U /* Key Num Lock toggle flag. */
#define STYXRPC_INPUT_PRESSURE_UNKNOWN (-1) /* Touch sensor absent. */
#define STYXRPC_INPUT_PRESSURE_MAX 65536 /* Pressure units per 1.0. */


/* EN: Host-order normalized event; not a native memory image. Unused fields
 * must be zero. Coordinates and sizes are signed/unsigned 1/256 stage pixels.
 * RU: Нормализованное событие, не образ памяти. Неиспользуемые поля — нули.
 * Координаты и размеры заданы в 1/256 пикселя сцены. */
typedef struct StyxRpcInputEvent
{
    unsigned kind; /* STYXRPC_INPUT_* variant. */
    unsigned phase; /* Key 0/1; pointer 1/2/3; touch 1/2/3/4. */
    unsigned flags; /* Key toggles, or primary touch indicator. */
    unsigned length; /* TEXT byte length, otherwise zero. */
    uint32_t code; /* Flash virtual key, button, or nonnegative touch ID. */
    int32_t x; /* Signed fixed-point stage X. */
    int32_t y; /* Signed fixed-point stage Y. */
    int32_t value; /* Key ASCII, wheel delta, or touch pressure. */
    uint32_t size_x; /* Touch width, fixed point. */
    uint32_t size_y; /* Touch height, fixed point. */
    unsigned char text[STYXRPC_INPUT_TEXT_BYTES]; /* Counted text; zero tail. */
} StyxRpcInputEvent;


/* EN: Encode one validated event into exactly 64 bytes; output unchanged on
 * invalid input. No allocation, I/O or native pointers.
 * RU: Кодировать проверенное событие в 64 байта; при ошибке выход не менять.
 * Без выделения, I/O и нативных указателей. */
int styxrpc_input_encode(const StyxRpcInputEvent *event, void *bytes, size_t size);


/* EN: Decode exact length, magic, reserved fields and text; output unchanged
 * on invalid input. No allocation or I/O, input borrowed for this call.
 * RU: Проверить размер, сигнатуру, резервные поля и текст; при ошибке выход
 * не менять. Без выделения и I/O, вход заимствуется на вызов. */
int styxrpc_input_decode(const void *bytes, size_t size, StyxRpcInputEvent *event);

#ifdef __cplusplus
}
#endif
#endif
