/* Copyright (c) 2026 bhgv
 * EN: Select a static GLB scene, inspect local and world transform.
 * RU: Выбор статической GLB-сцены, просмотр локальной и мировой матриц.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Original two-node GLB in memory, no model files or GPU required.
 * RU: Собственный двухузловой GLB в памяти, без файлов моделей или GPU. */
int main(void)
{
    static const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"nodes\":[{\"translation\":[2,0,0],\"children\":[1]},"
        "{\"translation\":[0,3,0]}],"
        "\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
    void *bytes = NULL;
    size_t length = 0;
    modelio_gltf_scene *scene = NULL;
    modelio_glb_status status;
    size_t i;
    status = modelio_glb_encode(json,strlen(json),NULL,0,4096,&bytes,&length);
    if (status != MODELIO_GLB_OK) {
        fprintf(stderr,"GLB encode: %d\n",status);
        return EXIT_FAILURE;
    }
    status = modelio_gltf_decode_scene(bytes,length,MODELIO_GLTF_NO_INDEX,65536,&scene);
    modelio_glb_free_bytes(bytes);
    if (status != MODELIO_GLB_OK) {
        fprintf(stderr,"Scene decode: %d\n",status);
        return EXIT_FAILURE;
    }
    for (i = 0; i < scene->node_count; ++i) {
        const modelio_gltf_scene_node *node = scene->nodes+i;
        printf("node %lu: world translation %.1f %.1f %.1f\n",
            (unsigned long)node->node_index,node->world[12],node->world[13],node->world[14]);
    }
    modelio_gltf_scene_free(scene);
    return EXIT_SUCCESS;
}
