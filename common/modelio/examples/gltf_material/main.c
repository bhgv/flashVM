/* Copyright (c) 2026 bhgv
 * EN: Read core PBR metadata from a generated GLB, without a renderer.
 * RU: Прочитать PBR-метаданные GLB из источника, без рендерера.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},\"materials\":["
        "{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.5,0.75,1,1],"
        "\"metallicFactor\":0,\"roughnessFactor\":0.5},\"doubleSided\":true}]}";
    void *data;
    size_t size;
    modelio_gltf_material material;
    modelio_glb_status result;
    result = modelio_glb_encode(json,strlen(json),NULL,0,65536,&data,&size);
    if (result != MODELIO_GLB_OK) {
        return 1;
    }
    result = modelio_gltf_decode_material(data,size,0,65536,&material);
    modelio_glb_free_bytes(data);
    if (result != MODELIO_GLB_OK) {
        return 2;
    }
    printf("Base RGBA %.2f %.2f %.2f %.2f, metallic %.2f roughness %.2f, double-sided %u\n",
        material.base_color[0],material.base_color[1],material.base_color[2],material.base_color[3],
        material.metallic,material.roughness,material.double_sided);
    return material.base_color[0]==0.5f && material.roughness==0.5f &&
        material.metallic==0 && material.double_sided ? 0 : 3;
}
