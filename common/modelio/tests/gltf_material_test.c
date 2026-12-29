/* Copyright (c) 2026 bhgv
 * EN: Strict core PBR metadata, no image access or binary fixture.
 * RU: Строгие метаданные PBR без доступа к изображениям и бинарных fixtures.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"material:%d: %s\n",__LINE__,#x); exit(1); } } while (0)

static const char good[] =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"images\":[{\"uri\":\"nonexistent://must-not-be-opened.png\"}],"
    "\"textures\":[{\"source\":0},{\"source\":0}],"
    "\"materials\":[{},"
    "{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.25,0.5,0.75,1],"
    "\"metallicFactor\":0.5,\"roughnessFactor\":0,"
    "\"baseColorTexture\":{\"index\":1,\"texCoord\":3},"
    "\"metallicRoughnessTexture\":{\"index\":0}},"
    "\"normalTexture\":{\"index\":1,\"scale\":-2},"
    "\"occlusionTexture\":{\"index\":0,\"strength\":0.25,\"texCoord\":2},"
    "\"emissiveTexture\":{\"index\":1},\"emissiveFactor\":[1,0.5,0],"
    "\"alphaMode\":\"MASK\",\"alphaCutoff\":1.5,\"doubleSided\":true},"
    "{\"alphaMode\":\"BLEND\",\"normalTexture\":{\"index\":0},"
    "\"occlusionTexture\":{\"index\":1},\"extras\":{\"alphaMode\":12}}]}";

/* EN/RU: Exact GLB from JSON / Точный GLB из JSON. */
static void fixture(const char *json, void **bytes, size_t *size)
{
    CHECK(modelio_glb_encode(json,strlen(json),NULL,0,65536,bytes,size)==MODELIO_GLB_OK);
}

/* EN: Expect failure with unchanged output. RU: Отказ с неизменным выходом. */
static void reject_json(const char *json, modelio_glb_status expected)
{
    modelio_gltf_material out, saved;
    void *bytes;
    size_t size;
    memset(&out,0x55,sizeof(out));
    memcpy(&saved,&out,sizeof(out));
    fixture(json,&bytes,&size);
    CHECK(modelio_gltf_decode_material(bytes,size,0,65536,&out)==expected);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    modelio_glb_free_bytes(bytes);
}

/* EN: Reject malformed material records, even if not selected.
 * RU: Отклонить неверные материалы, даже если они не выбраны. */
static void reject(const char *material, modelio_glb_status expected)
{
    char json[1024];
    int written = snprintf(json,sizeof(json),
        "{\"asset\":{\"version\":\"2.0\"},\"textures\":[{}],\"materials\":[{},%s]}",material);
    CHECK(written>0 && (size_t)written<sizeof(json));
    reject_json(json,expected);
}

/* EN: Exercise the primitive material reference in a complete tiny asset.
 * RU: Проверить переход от ссылки примитива к материалу на малом GLB. */
static void mesh_material(void)
{
    static const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":36}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]}],"
        "\"materials\":[{},{\"pbrMetallicRoughness\":{\"metallicFactor\":0.25}}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"material\":1}]}]}";
    unsigned char bin[36] = {0};
    modelio_gltf_mesh *mesh = NULL;
    modelio_gltf_material material;
    void *bytes;
    size_t size;
    bin[14]=0x80; bin[15]=0x3f; /* Position 1: x=1. */
    bin[30]=0x80; bin[31]=0x3f; /* Position 2: y=1. */
    CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,&bytes,&size)==MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_primitive(bytes,size,0,0,65536,&mesh)==MODELIO_GLB_OK);
    CHECK(mesh->has_material && mesh->material_index==1 && mesh->vertex_count==3);
    CHECK(modelio_gltf_decode_material(bytes,size,mesh->material_index,65536,&material)==MODELIO_GLB_OK);
    modelio_gltf_free(mesh);
    modelio_glb_free_bytes(bytes);
    CHECK(material.metallic==0.25f && material.roughness==1);
}

int main(void)
{
    modelio_gltf_material m, before;
    void *bytes;
    size_t size, low=0, high=65536, mid;
    fixture(good,&bytes,&size);
    CHECK(modelio_gltf_decode_material(bytes,size,0,high,&m)==MODELIO_GLB_OK);
    CHECK(m.base_color[0]==1 && m.base_color[1]==1 && m.base_color[2]==1 && m.base_color[3]==1);
    CHECK(m.emissive[0]==0 && m.emissive[1]==0 && m.emissive[2]==0);
    CHECK(m.metallic==1 && m.roughness==1 && m.alpha_cutoff==0.5f);
    CHECK(m.normal_scale==1 && m.occlusion_strength==1 && !m.double_sided && m.alpha_mode==MODELIO_GLTF_OPAQUE);
    CHECK(m.base_color_texture.texture_index==MODELIO_GLTF_NO_INDEX &&
        m.metallic_roughness_texture.texture_index==MODELIO_GLTF_NO_INDEX &&
        m.normal_texture.texture_index==MODELIO_GLTF_NO_INDEX &&
        m.occlusion_texture.texture_index==MODELIO_GLTF_NO_INDEX &&
        m.emissive_texture.texture_index==MODELIO_GLTF_NO_INDEX);
    CHECK(modelio_gltf_decode_material(bytes,size,1,high,&m)==MODELIO_GLB_OK);
    CHECK(m.base_color[0]==0.25f && m.base_color[1]==0.5f && m.base_color[2]==0.75f && m.base_color[3]==1);
    CHECK(m.metallic==0.5f && m.roughness==0 && m.emissive[0]==1 && m.emissive[1]==0.5f && m.emissive[2]==0);
    CHECK(m.alpha_mode==MODELIO_GLTF_MASK && m.alpha_cutoff==1.5f && m.double_sided);
    CHECK(m.base_color_texture.texture_index==1 && m.base_color_texture.texcoord==3);
    CHECK(m.metallic_roughness_texture.texture_index==0 && m.metallic_roughness_texture.texcoord==0);
    CHECK(m.normal_texture.texture_index==1 && m.normal_scale==-2);
    CHECK(m.occlusion_texture.texture_index==0 && m.occlusion_texture.texcoord==2 && m.occlusion_strength==0.25f);
    CHECK(m.emissive_texture.texture_index==1 && m.emissive_texture.texcoord==0);
    memcpy(&before,&m,sizeof(m));
    CHECK(modelio_gltf_decode_material(bytes,size,3,high,&m)==MODELIO_GLB_ARGUMENT && !memcmp(&before,&m,sizeof(m)));
    CHECK(modelio_gltf_decode_material(bytes,size,0,high,NULL)==MODELIO_GLB_ARGUMENT);
    CHECK(modelio_gltf_decode_material(bytes,size-1,0,high,&m)!=MODELIO_GLB_OK && !memcmp(&before,&m,sizeof(m)));
    while (high-low>1) {
        modelio_glb_status status;
        mid=low+(high-low)/2;
        status=modelio_gltf_decode_material(bytes,size,1,mid,&m);
        if (status==MODELIO_GLB_OK) {
            high=mid;
        } else {
            CHECK(status==MODELIO_GLB_LIMIT);
            CHECK(!memcmp(&before,&m,sizeof(m)));
            low=mid;
        }
    }
    CHECK(modelio_gltf_decode_material(bytes,size,1,high,&m)==MODELIO_GLB_OK);
    memcpy(&before,&m,sizeof(m));
    CHECK(modelio_gltf_decode_material(bytes,size,1,high-1,&m)==MODELIO_GLB_LIMIT && !memcmp(&before,&m,sizeof(m)));
    CHECK(modelio_gltf_decode_material(bytes,size,2,high,&m)==MODELIO_GLB_OK);
    modelio_glb_free_bytes(bytes);
    CHECK(m.alpha_mode==MODELIO_GLTF_BLEND && m.normal_scale==1 && m.occlusion_strength==1);
    CHECK(m.normal_texture.texture_index==0 && m.occlusion_texture.texture_index==1);
    reject("{\"pbrMetallicRoughness\":null}",MODELIO_GLB_MALFORMED);
    reject("{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0,0,1]}}",MODELIO_GLB_MALFORMED);
    reject("{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0,0,2,1]}}",MODELIO_GLB_MALFORMED);
    reject("{\"pbrMetallicRoughness\":{\"metallicFactor\":\"0.2\"}}",MODELIO_GLB_MALFORMED);
    reject("{\"pbrMetallicRoughness\":{\"roughnessFactor\":-0.1}}",MODELIO_GLB_MALFORMED);
    reject("{\"emissiveFactor\":[true,0,0]}",MODELIO_GLB_MALFORMED);
    reject("{\"alphaMode\":\"UNKNOWN\"}",MODELIO_GLB_MALFORMED);
    reject("{\"alphaCutoff\":0.25}",MODELIO_GLB_MALFORMED);
    reject("{\"alphaMode\":\"MASK\",\"alphaCutoff\":-1}",MODELIO_GLB_MALFORMED);
    reject("{\"doubleSided\":1}",MODELIO_GLB_MALFORMED);
    reject("{\"doubleSided\":true,\"doubleSided\":false}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":-1}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":2147483647}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":0,\"texCoord\":1.5}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":0,\"index\":0}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":0,\"scale\":1e999}}",MODELIO_GLB_MALFORMED);
    reject("{\"normalTexture\":{\"index\":0,\"strength\":0.5}}",MODELIO_GLB_MALFORMED);
    reject("{\"occlusionTexture\":{\"index\":0,\"strength\":1.25}}",MODELIO_GLB_MALFORMED);
    reject("{\"emissiveTexture\":{\"index\":5}}",MODELIO_GLB_MALFORMED);
    reject("{\"emissiveTexture\":{\"ind\\u0065x\":0}}",MODELIO_GLB_UNSUPPORTED);
    reject("{\"extensions\":{\"KHR_materials_unlit\":{}}}",MODELIO_GLB_UNSUPPORTED);
    reject_json("{\"asset\":{\"version\":\"2.0\"},\"materials\":[{}],\"materials\":[{}]}",MODELIO_GLB_MALFORMED);
    reject_json("{\"asset\":{\"version\":\"2.0\"},\"materials\":[{}],\"textures\":[{\"source\":\"0\"}]}",MODELIO_GLB_MALFORMED);
    reject_json("{\"asset\":{\"version\":\"2.0\"},\"materials\":[{}],\"textures\":[{\"sampler\":0,\"sampler\":0}]}",MODELIO_GLB_MALFORMED);
    reject_json("{\"asset\":{\"version\":\"2.0\"}}",MODELIO_GLB_ARGUMENT);
    mesh_material();
    printf("Material: defaults, 5 texture refs, factors, alpha, invalid records, peak budget %lu: PASS\n",
        (unsigned long)high);
    return 0;
}
