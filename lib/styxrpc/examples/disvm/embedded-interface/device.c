/* Copyright (c) 2026 bhgv
 * EN: Publish compiled declarations and one C method over the independent SDK.
 * RU: Публикация скомпилированной декларации и метода C через независимый SDK.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/module.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IMAGE_LIMIT (8U * 1024U * 1024U) /* Bound local fixture allocation. */
#define ADD_STEP 42                      /* Catalogue->Step in the compiled public declaration. */
#define MUX_LIMIT 65536U                 /* Native bidirectional frame budget. */


/* EN: Read the named local image for its compiled metadata and give ownership to the caller.
 * RU: Прочитать локальный образ для метаданных и передать байты вызывающему. */
static unsigned char *read_image(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        return NULL;
    }
    unsigned char *bytes = NULL;
    if (!fseek(file, 0, SEEK_END))
    {
        long length = ftell(file);
        if (length > 0 && length < IMAGE_LIMIT && !fseek(file, 0, SEEK_SET))
        {
            *size = (size_t)length;
            bytes = malloc(*size);
            if (bytes && fread(bytes, 1, *size, file) != *size)
            {
                free(bytes);
                bytes = NULL;
            }
        }
    }
    fclose(file);
    return bytes;
}


/* EN: Apply the declared integer step while keeping the result in Int32 range.
 * RU: Прибавить объявленный шаг с сохранением диапазона Int32. */
static int add(void *state, int64_t input, int64_t *result)
{
    (void)state;
    if (input > INT32_MAX - ADD_STEP)
    {
        return 0;
    }
    *result = input + ADD_STEP;
    return 1;
}


/* EN: Copy the validated public metadata into the prepared independent module.
 * RU: Скопировать проверенные метаданные в подготовленный независимый модуль. */
static int attach_description(StyxRpcModule *module, const char *path)
{
    size_t size = 0, extent;
    unsigned char *image = read_image(path, &size);
    StyxRpcDisInfo info;
    StyxRpcDisSymbol step;
    int good = image && styxrpc_dis_info_image(image, size, &info) == 1 &&
        styxrpc_dis_info_find(&info, "Step", 4, &step) && step.value_type == 'i' &&
        step.value.size == 2 && !memcmp(step.value.data, "42", 2) &&
        styxrpc_dis_info_tail(image, size, &extent) == 1;
    if (good)
    {
        StyxRpcDisBytes bytes = {image + size - STYXRPC_DIS_INFO_TAIL - extent, extent};
        good = styxrpc_module_set_info(module, bytes) == STYXRPC_OK;
    }
    free(image); /* The module already owns its description after the copy. */
    return good;
}


/* EN: Serve one inherited connection. Destroy the server before its module.
 * RU: Обслужить унаследованное соединение. Уничтожить сервер до модуля. */
int main(int argc, char **argv)
{
    char *end;
    long fd = argc == 3 ? strtol(argv[1], &end, 10) : -1;
    if (fd < 3 || fd > INT_MAX || *end)
    {
        return 2;
    }
    const StyxRpcModuleEntry entry = {.kind = STYXRPC_MODULE_INT,
        .callback.integer = {"add", STYXRPC_INT_SIGNATURE, add, NULL}};
    const StyxRpcModuleSpec spec = {.name = "catalogue.dis", .entries = &entry, .count = 1};
    StyxRpcModule *module = NULL;
    if (styxrpc_module_create(&spec, &module) != STYXRPC_OK || !attach_description(module, argv[2]))
    {
        styxrpc_module_destroy(module);
        fputs("cannot prepare Catalogue provider\n", stderr);
        return 1;
    }
    PhyBidir *mux = phybidircreate(phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), MUX_LIMIT);
    StyxRpcServer *server = mux ? styxrpc_server_create(phybidirchannel(mux, 0), &styxrpc_module_tree, module) : NULL;
    int ready = server != NULL;
    while (server && styxrpc_server_step(server))
    {
        /* The owner services each confirmed request serially. */
    }
    styxrpc_server_destroy(server);
    styxrpc_module_destroy(module);
    phybidirfree(mux);
    return ready ? 0 : 1;
}
