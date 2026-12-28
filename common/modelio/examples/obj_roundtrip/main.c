/* Copyright (c) 2026 bhgv
 * EN: Decode a borrowed source mesh, edit a point, encode canonical OBJ.
 * RU: Прочитать заимствованную сетку, изменить вершину, записать канонический OBJ.
 */
#include "modelio/obj.h"
#include <stdio.h>

int main(void)
{
    static const char source[] =
        "o quad\n"
        "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"
        "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
        "vn 0 0 1\n"
        "f -4/1/1 -3/2/1 -2/3/1 -1/4/1\n";
    modelio_obj_mesh *mesh = NULL;
    void *encoded = NULL;
    size_t size = 0;
    int success = 0;

    /* EN/RU: A 16 KiB retained budget / 16 КиБ постоянной памяти. */
    if (modelio_obj_decode(source, sizeof(source) - 1, 16u * 1024u, &mesh) != MODELIO_OBJ_OK) {
        return 1;
    }
    printf("OBJ: %zu positions, %zu UVs, %zu faces, %zu corners\n",
        mesh->position_count, mesh->texcoord_count, mesh->face_count,
        mesh->corner_count);

    /* EN: Modify unshared host data, not a graphics resource.
     * RU: Изменить собственные данные хоста, не графический ресурс.
     */
    mesh->positions[2].xyzw[0] = 2.0f;
    if (modelio_obj_encode(mesh, 16u * 1024u, &encoded, &size) == MODELIO_OBJ_OK) {
        success = fwrite(encoded, 1, size, stdout) == size;
    }
    modelio_obj_free_bytes(encoded);
    modelio_obj_free(mesh);
    return success ? 0 : 1;
}
