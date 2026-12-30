/* Copyright (c) 2026 bhgv
 * EN: Serve one explicit Linux camera over an inherited authorized Styx descriptor.
 * RU: Обслужить одну явно выбранную Linux-камеру через выданный дескриптор Styx.
 */
#include "camera_v4l2.h"
#include "camera_device.h"
#include "drivers/posix/fd.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>


/* EN: Strict nonnegative decimal parser with upper bound, nonempty string.
 * RU: Строгий разбор непустого десятичного числа с верхним пределом. */
static int number(const char *text, unsigned limit, unsigned *out)
{
    unsigned value = 0;
    if (!*text)
    {
        return 0;
    }
    while (*text >= '0' && *text <= '9')
    {
        unsigned digit = (unsigned)(*text++ - '0');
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


/* EN: Adopt connected descriptor; open hardware only on a data fid admission.
 * RU: Принять соединённый дескриптор; открыть устройство лишь при допуске fid данных. */
int main(int argc, char **argv)
{
    unsigned fd, width, height;
    if (argc != 5 || !number(argv[1], INT_MAX, &fd) || fd < 3 ||
        !fvm_linux_camera_path(argv[2]) ||
        !number(argv[3], STYXRPC_CAMERA_MAX_EXTENT, &width) || !width ||
        !number(argv[4], STYXRPC_CAMERA_MAX_EXTENT, &height) || !height)
    {
        fputs("usage: disvm-camera-device FD /dev/videoN WIDTH HEIGHT\n", stderr);
        return 2;
    }
    DvmCameraV4l2 provider = {argv[2], 0};
    DvmCameraTree *tree = dvm_camera_tree_create(&dvm_camera_v4l2, &provider, width, height);
    if (!tree)
    {
        return 1;
    }
    StyxRpcServer *server = dvm_camera_tree_serve(tree, phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    int started = server != NULL;
    if (server)
    {
        while (styxrpc_server_step(server))
        {
        }
        styxrpc_server_destroy(server);
    }
    dvm_camera_tree_destroy(tree);
    return started ? 0 : 1;
}
