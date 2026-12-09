/* Copyright (c) 2026 bhgv
 * EN: Associate a companion .sbl with an already loaded file-backed Dis module.
 * RU: Связать соседний .sbl с загруженным файловым модулем Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "runtime_gc.h"
#include "debugger.h"
#include "symbols.h"
#include "../vfs/guest.h"
#include "../vfs/native_wait.h"
#include "../compiler_limbo.h"
#include "../script.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: See symbols.h. / См. symbols.h. */
const SblMap *dvm_debug_module_symbols(const Module *module)
{
    if (!module || module == H)
    {
        return NULL;
    }
    return module->script_symbols ? module->script_symbols :
        __atomic_load_n(&module->debug_symbols, __ATOMIC_ACQUIRE);
}


/* EN/RU: See symbols.h. / См. symbols.h. */
void dvm_debug_module_file(Module *module, DVM_Namespace *group, const char *path)
{
    const int ide = dvm_script_ide_trace_enabled();
    if ((!dvm_debug_enabled && !ide) || !module || module == H)
    {
        return;
    }
    unsigned char *bytes = NULL;
    size_t size = 0;
    char sidecar[DVM_NS_PATH_LIMIT];
    size_t length = strlen(path);
    if (!dvm_debug_module_symbols(module) && length > 4 && length < sizeof(sidecar) &&
        !strcmp(path + length - 4, ".dis"))
    {
        memcpy(sidecar, path, length - 4);
        memcpy(sidecar + length - 4, ".sbl", 5);
        DVM_VfsWait *wait = NULL;
        int released = dvm_vfs_path_enter(&wait);
        if (released >= 0)
        {
            SblMap *map = NULL;
            if (dvm_limbo_source(group, sidecar, ide, &bytes, &size) == 1)
            {
                map = dvm_script_symbols_parse(bytes, size, NULL, 0);
            }
            int cancelled = dvm_vfs_wait_end(wait);
            dvm_runtime_gc_native_enter(released);
            SblMap *expected = NULL;
            if (!map || cancelled || strcmp(sblmap_module(map), module->name) ||
                sblmap_count(map) != (size_t)module->nprog ||
                !__atomic_compare_exchange_n(&module->debug_symbols, &expected, map, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED))
            {
                sblmap_destroy(map);
                free(bytes);
                bytes = NULL;
            }
        }
    }
    if (dvm_debug_enabled)
    {
        dvm_debug_loaded_module(module, &bytes, size);
    }
    free(bytes);
}
