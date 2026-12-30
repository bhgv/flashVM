/* Copyright (c) 2026 bhgv
 * EN: Serve explicitly selected Linux evdev devices on an inherited Styx FD.
 * RU: Обслужить явно выбранные устройства evdev через переданный Styx FD.
 */
#include "input_evdev.h"
#include "drivers/posix/fd.h"
#include <limits.h>
#include <stdio.h>


/* EN: Parse nonempty decimal within bound; output only on success.
 * RU: Разобрать непустое десятичное число в пределах; выход при успехе. */
static int number(const char *text, unsigned limit, unsigned *out)
{
    unsigned value = 0;
    if (!*text)
    {
        return 0;
    }
    for (; *text >= '0' && *text <= '9'; ++text)
    {
        unsigned digit = (unsigned)(*text - '0');
        if (digit > limit || value > (limit - digit) / 10U)
        {
            return 0;
        }
        value = value * 10U + digit;
    }
    if (*text)
    {
        return 0;
    }
    *out = value;
    return 1;
}


/* EN: Validate explicit grant geometry/paths and serve the existing input
 * tree. FD is an owned connected transport; hardware opens on data Topen.
 * RU: Проверить геометрию/пути, обслужить существующее дерево ввода.
 * FD — переданный транспорт; устройства открываются при Topen data. */
int main(int argc, char **argv)
{
    DvmEvdevConfig config = {{0}, 0, 0, 0};
    unsigned fd = 0;
    if (argc < 5 || argc > (int)DVM_EVDEV_MAX_DEVICES + 4 ||
        !number(argv[1], INT_MAX, &fd) || fd < 3 ||
        !number(argv[2], DVM_EVDEV_MAX_EXTENT, &config.width) ||
        !number(argv[3], DVM_EVDEV_MAX_EXTENT, &config.height))
    {
        goto usage;
    }
    config.count = (unsigned)(argc - 4);
    for (unsigned i = 0; i < config.count; ++i)
    {
        config.paths[i] = argv[i + 4];
    }
    if (!dvm_evdev_config_valid(&config))
    {
        goto usage;
    }
    DvmInputTree *tree = dvm_input_tree_create(&dvm_input_evdev, &config, 0);
    if (!tree)
    {
        return 1;
    }
    StyxRpcServer *server = dvm_input_tree_serve(tree, phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    int started = server != NULL;
    if (server)
    {
        while (styxrpc_server_step(server))
        {
        }
        styxrpc_server_destroy(server);
    }
    dvm_input_tree_destroy(tree);
    return started ? 0 : 1;

usage:
    fputs("usage: disvm-input-device FD WIDTH HEIGHT /dev/input/eventN [DEVICE ...]\n", stderr);
    return 2;
}
