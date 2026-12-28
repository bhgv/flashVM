/* Copyright (c) 2026 bhgv
 * EN/RU: Internal GLB JSON validation / Внутренняя проверка JSON в GLB.
 */
#ifndef MODELIO_GLB_PRIVATE_H
#define MODELIO_GLB_PRIVATE_H
#include "modelio/glb.h"

typedef struct ModelioGlbLayout {
    size_t total; /* Exact wire bytes / Точные байты контейнера. */
    size_t json_padded; /* Aligned JSON bytes / Выровненный JSON. */
    size_t bin_padded; /* Aligned BIN bytes / Выровненный BIN. */
    size_t json_size; /* Actual JSON bytes / Фактический JSON. */
    size_t bin_size; /* Actual BIN bytes / Фактический BIN. */
    unsigned has_bin; /* BIN present / Есть BIN. */
} ModelioGlbLayout;

/* EN/RU: Exact aligned layout or LIMIT / Точная структура или LIMIT.
 * json_size,bin_size: payload bytes / байты; has_bin: flag / признак;
 * max_bytes: wire cap / предел; out: plan on success / план при успехе. */
modelio_glb_status modelio_glb_layout(size_t json_size, size_t bin_size,
    unsigned has_bin, size_t max_bytes, ModelioGlbLayout *out);

/* EN/RU: Allocate checked layout, fill headers/padding / Выделить проверенный
 * контейнер, записать заголовки и дополнение. layout: validated plan / план;
 * return: owned bytes (payloads writable), or NULL / байты или NULL. */
unsigned char *modelio_glb_allocate(const ModelioGlbLayout *layout);

/* EN/RU: Validate one UTF-8 JSON object / Проверить один объект JSON UTF-8. */
modelio_glb_status modelio_glb_json(const unsigned char *data, size_t size);
#endif
