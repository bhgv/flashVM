/* Copyright (c) 2026 bhgv
 * EN/RU: Internal GLB JSON validation / Внутренняя проверка JSON в GLB.
 */
#ifndef MODELIO_GLB_PRIVATE_H
#define MODELIO_GLB_PRIVATE_H
#include "modelio/glb.h"

/* EN/RU: Validate one UTF-8 JSON object / Проверить один объект JSON UTF-8. */
modelio_glb_status modelio_glb_json(const unsigned char *data, size_t size);
#endif
