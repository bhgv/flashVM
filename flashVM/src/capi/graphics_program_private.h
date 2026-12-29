/* Copyright (c) 2026 bhgv
 * EN: Shared private AGAL program registry payload and identity check.
 * RU: Общая закрытая запись AGAL и проверка идентичности.
 */
#ifndef FVM_GRAPHICS_PROGRAM_PRIVATE_H
#define FVM_GRAPHICS_PROGRAM_PRIVATE_H
#include "agal_private.h"


/* EN: Header followed by exact decoded record arrays in one allocation.
 * RU: Заголовок и точные массивы декодированных команд в одном выделении. */
typedef struct GraphicsProgram
{
    int ready;              /* Uploaded linked pair / Загруженная связанная пара. */
    AgalPlan vertex;        /* Immutable vertex IR / Неизменное IR вершины. */
    AgalPlan fragment;      /* Immutable fragment IR / Неизменное IR фрагмента. */
} GraphicsProgram;


/* EN: Borrow a live same-device program entry, or NULL; owner thread.
 * RU: Заимствовать живую запись программы устройства или NULL; поток владельца. */
DeviceBuffer *fvm_graphics_program_entry(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);

#endif
