/* Copyright (c) 2026 bhgv
 * EN: Use a GLB camera and build its projection without a renderer.
 * RU: Камера GLB и построение её проекции без рендерера.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"cameras\":[{\"type\":\"perspective\","
        "\"perspective\":{\"yfov\":1.0,\"znear\":0.1}}],"
        "\"nodes\":[{\"camera\":0}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
    void *bytes = NULL;
    size_t size = 0;
    modelio_gltf_scene *scene = NULL;
    modelio_gltf_camera camera;
    float projection[16];
    modelio_glb_status status = modelio_glb_encode(json,strlen(json),NULL,0,65536,&bytes,&size);
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_decode_scene(bytes,size,MODELIO_GLTF_NO_INDEX,65536,&scene);
    }
    if (status == MODELIO_GLB_OK && scene->node_count) {
        status = modelio_gltf_decode_camera(bytes,size,scene->nodes[0].camera_index,65536,&camera);
    } else if (status == MODELIO_GLB_OK) {
        status = MODELIO_GLB_MALFORMED;
    }
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_camera_projection(&camera,16.0f/9.0f,projection);
    }
    if (status == MODELIO_GLB_OK) {
        printf("GLB camera scale: %g %g, infinite far: %u\n",
            projection[0],projection[5],!camera.has_zfar);
    }
    modelio_gltf_scene_free(scene);
    modelio_glb_free_bytes(bytes);
    return status == MODELIO_GLB_OK ? 0 : 1;
}
