/* Copyright (c) 2026 bhgv
 * EN: Verify that all selected schema modules coexist in a single native executable.
 * RU: Проверить совместное использование всех выбранных схем в одном нативном файле.
 */
#include "clstepcore/Registry.h"
#include <iostream>

#include "fvm_stepcode/profiles.hpp"


/* EN: Initialize one registry using init, confirm a geometry entity is in
 * schema and release registry before proceeding. No concurrent registries.
 * RU: Инициализировать один реестр через init, проверить геометрическую
 * сущность в schema и освободить реестр перед продолжением. Без параллельности.
 */
static bool verify(CF_init init, const char *schema)
{
    Registry registry(init);
    if (registry.FindEntity("CYLINDRICAL_SURFACE", schema) == NULL) {
        std::cerr << "Missing geometry entity in " << schema << '\n';
        return false;
    }
    return true;
}


/* EN: Link and initialize each configured module in turn; nonzero on failure.
 * RU: Связать и по очереди инициализировать выбранные модули; ошибка ненулевая.
 */
int main()
{
#ifdef FVM_SC_HAS_AP203
    if (!verify(fvm_stepcode_schema_init_ap203, "CONFIG_CONTROL_DESIGN")) {
        return 1;
    }
#endif
#ifdef FVM_SC_HAS_AP203E2
    if (!verify(fvm_stepcode_schema_init_ap203e2,
        "AP203_CONFIGURATION_CONTROLLED_3D_DESIGN_OF_MECHANICAL_PARTS_AND_ASSEMBLIES_MIM_LF")) {
        return 2;
    }
#endif
#ifdef FVM_SC_HAS_AP214
    if (!verify(fvm_stepcode_schema_init_ap214, "AUTOMOTIVE_DESIGN")) {
        return 3;
    }
#endif
#ifdef FVM_SC_HAS_AP242
    if (!verify(fvm_stepcode_schema_init_ap242,
        "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF")) {
        return 4;
    }
#endif
    std::cout << "PASS selected STEPcode schema libraries linked and initialized\n";
    return 0;
}
