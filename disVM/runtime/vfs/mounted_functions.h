/* Copyright (c) 2026 bhgv
 * EN: Checked discovery of functions from an existing Styx library mount.
 * RU: Проверяемое обнаружение функций из существующего маунта библиотеки Styx.
 */
#ifndef DVM_MOUNTED_FUNCTIONS_H
#define DVM_MOUNTED_FUNCTIONS_H
#include "resource.h"
#include "../../native/terminal/load_profile.h"
#include "../../native/terminal/scalar_verify.h"


/* EN/RU: Import metadata copied from the original caller before native wait.
 * Метаданные импортов, скопированные у вызывающего до нативного ожидания. */
struct ScalarImport
{
    char name[INTERFACE_NAME_LIMIT + 1]; /* Copied compiled export name. */
    uint32_t signature; /* Copied compiled type signature. */
    StyxCallShape shape; /* Optional independently compiled caller-side shape. */
};
typedef struct ScalarImport ScalarImport;
struct DVM_ScalarFiles;


/* EN: Discover count borrowed imports under the selected plan, in native wait.
 * Return owned function files or NULL. Set channel_mismatch on protocol refusal.
 * RU: Найти count заимствованных импортов в выбранном плане в нативном ожидании.
 * Вернуть свои файлы функций или NULL. При отказе протокола задать channel_mismatch. */
struct DVM_ScalarFiles *dvm_mounted_functions(DVM_ResourcePlan *plan,
    const ScalarImport *imports, size_t count, int *channel_mismatch);
#endif
