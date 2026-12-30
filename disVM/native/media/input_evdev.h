/* Copyright (c) 2026 bhgv
 * EN: Explicit Linux evdev keyboard/relative-pointer source for the DVI1 tree.
 * RU: Явно выбранный Linux evdev источник клавиатуры/мыши для дерева DVI1.
 */
#ifndef DVM_MEDIA_INPUT_EVDEV_H
#define DVM_MEDIA_INPUT_EVDEV_H
#include "input_tree.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DVM_EVDEV_MAX_DEVICES 4U /* Explicit simultaneous devices per grant. */
#define DVM_EVDEV_MAX_EXTENT 8388608U /* Largest positive Q24.8 stage extent. */


typedef struct DvmEvdevConfig
{
    const char *paths[DVM_EVDEV_MAX_DEVICES]; /* Borrowed absolute /dev/input/eventN paths. */
    unsigned count; /* Number of occupied paths, 1..4. */
    unsigned width; /* Fixed stage width in pixels, 1..MAX_EXTENT. */
    unsigned height; /* Fixed stage height in pixels, 1..MAX_EXTENT. */
} DvmEvdevConfig;


/* EN: Validate syntax, distinct paths, count and stage geometry. No enumeration,
 * device opening or permission check. Return nonzero for admissible config.
 * RU: Проверить синтаксис, различные пути, число и геометрию сцены. Без
 * перечисления, открытия или проверки прав. Ненулевой результат при допуске. */
int dvm_evdev_config_valid(const DvmEvdevConfig *config);

extern const DvmInputDriver dvm_input_evdev; /* Borrows DvmEvdevConfig, contact count 0. */

#ifdef __cplusplus
}
#endif
#endif
