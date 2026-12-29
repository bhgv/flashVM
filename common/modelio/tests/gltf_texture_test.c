/* Copyright (c) 2026 bhgv
 * EN: Strict sampler metadata from source-built GLB; no decoded image.
 * RU: Строгие метаданные sampler из исходного GLB; без декодирования изображения.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"texture:%d: %s\n",__LINE__,#x); exit(1); } } while (0)

static const char good[] =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"images\":[{\"uri\":\"never-open://external-image.png\"}],"
    "\"samplers\":[{\"magFilter\":9728,\"minFilter\":9987,\"wrapS\":33071,\"wrapT\":33648},{}],"
    "\"textures\":[{\"source\":0,\"sampler\":0},{\"source\":0,\"sampler\":1},{\"source\":0},{}],"
    "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}]}";

/* EN: Encode only source JSON in memory. RU: Кодировать только исходный JSON в памяти. */
static void fixture(const char *json, void **bytes, size_t *size)
{
    CHECK(modelio_glb_encode(json,strlen(json),NULL,0,65536,bytes,size)==MODELIO_GLB_OK);
}

/* EN: Check malformed enum, index or object without publishing output.
 * RU: Проверить неверные enum, индекс или объект без изменения выхода. */
static void bad(const char *sampler, const char *texture, modelio_glb_status expect)
{
    char json[512];
    const int n = snprintf(json,sizeof(json),
        "{\"asset\":{\"version\":\"2.0\"},\"images\":[{\"uri\":\"x.png\"}],"
        "\"samplers\":[%s],\"textures\":[%s]}",sampler,texture);
    void *bytes;
    size_t size;
    modelio_gltf_texture output, before;
    CHECK(n>0 && (size_t)n<sizeof(json));
    fixture(json,&bytes,&size);
    memset(&output,0x5a,sizeof(output));
    memcpy(&before,&output,sizeof(output));
    CHECK(modelio_gltf_decode_texture(bytes,size,0,65536,&output)==expect);
    CHECK(!memcmp(&output,&before,sizeof(output)));
    modelio_glb_free_bytes(bytes);
}

/* EN: Exercise every valid minification value and both magnification values.
 * RU: Проверить все допустимые фильтры уменьшения и оба увеличения. */
static void filters(void)
{
    static const unsigned choices[]={9728u,9729u,9984u,9985u,9986u,9987u};
    size_t i;
    for (i=0;i<sizeof(choices)/sizeof(*choices);++i) {
        char json[256];
        void *bytes;
        size_t size;
        modelio_gltf_texture output;
        const unsigned mag=i%2?9729u:9728u;
        int n=snprintf(json,sizeof(json),
            "{\"asset\":{\"version\":\"2.0\"},\"samplers\":[{\"magFilter\":%u,\"minFilter\":%u}],"
            "\"textures\":[{\"sampler\":0}]}",mag,choices[i]);
        CHECK(n>0 && (size_t)n<sizeof(json));
        fixture(json,&bytes,&size);
        CHECK(modelio_gltf_decode_texture(bytes,size,0,65536,&output)==MODELIO_GLB_OK &&
            output.mag_filter==(modelio_gltf_filter)mag &&
            output.min_filter==(modelio_gltf_filter)choices[i]);
        modelio_glb_free_bytes(bytes);
    }
}

int main(void)
{
    modelio_gltf_texture t, before;
    modelio_gltf_material material;
    void *bytes;
    size_t size, low=0, high=65536, mid, i;
    fixture(good,&bytes,&size);
    CHECK(modelio_gltf_decode_material(bytes,size,0,high,&material)==MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_texture(bytes,size,material.base_color_texture.texture_index,high,&t)==MODELIO_GLB_OK);
    CHECK(t.image_index==0 && t.sampler_index==0);
    CHECK(t.mag_filter==MODELIO_GLTF_FILTER_NEAREST && t.min_filter==MODELIO_GLTF_FILTER_LINEAR_MIPMAP_LINEAR);
    CHECK(t.wrap_s==MODELIO_GLTF_WRAP_CLAMP_TO_EDGE && t.wrap_t==MODELIO_GLTF_WRAP_MIRRORED_REPEAT);
    for (i=1;i<4;++i) {
        CHECK(modelio_gltf_decode_texture(bytes,size,i,high,&t)==MODELIO_GLB_OK);
        CHECK(t.image_index==(i==3?MODELIO_GLTF_NO_INDEX:0));
        CHECK(t.sampler_index==(i==1?1:MODELIO_GLTF_NO_INDEX));
        CHECK(t.mag_filter==MODELIO_GLTF_FILTER_AUTO && t.min_filter==MODELIO_GLTF_FILTER_AUTO);
        CHECK(t.wrap_s==MODELIO_GLTF_WRAP_REPEAT && t.wrap_t==MODELIO_GLTF_WRAP_REPEAT);
    }
    memcpy(&before,&t,sizeof(t));
    CHECK(modelio_gltf_decode_texture(bytes,size,4,high,&t)==MODELIO_GLB_ARGUMENT && !memcmp(&t,&before,sizeof(t)));
    CHECK(modelio_gltf_decode_texture(bytes,size,0,high,NULL)==MODELIO_GLB_ARGUMENT);
    CHECK(modelio_gltf_decode_texture(bytes,size-1,0,high,&t)!=MODELIO_GLB_OK && !memcmp(&t,&before,sizeof(t)));
    while (high-low>1) {
        const modelio_glb_status status=(mid=(low+high)/2,modelio_gltf_decode_texture(bytes,size,0,mid,&t));
        if (status==MODELIO_GLB_OK) {
            high=mid;
        } else {
            CHECK(status==MODELIO_GLB_LIMIT);
            low=mid;
        }
    }
    CHECK(modelio_gltf_decode_texture(bytes,size,0,high,&t)==MODELIO_GLB_OK);
    memcpy(&before,&t,sizeof(t));
    CHECK(modelio_gltf_decode_texture(bytes,size,0,low,&t)==MODELIO_GLB_LIMIT && !memcmp(&t,&before,sizeof(t)));
    modelio_glb_free_bytes(bytes);
    bad("{\"magFilter\":9984}","{\"source\":0,\"sampler\":0}",MODELIO_GLB_MALFORMED);
    bad("{\"minFilter\":0}","{\"sampler\":0}",MODELIO_GLB_MALFORMED);
    bad("{\"minFilter\":9728.0}","{\"sampler\":0}",MODELIO_GLB_MALFORMED);
    bad("{\"wrapS\":-10497}","{\"sampler\":0}",MODELIO_GLB_MALFORMED);
    bad("{\"wrapT\":true}","{}",MODELIO_GLB_MALFORMED);
    bad("{\"magFilter\":9728,\"magFilter\":9729}","{}",MODELIO_GLB_MALFORMED);
    bad("{\"wrapS\":\"10497\"}","{}",MODELIO_GLB_MALFORMED);
    bad("{\"minFilter\":9988}","{}",MODELIO_GLB_MALFORMED);
    bad("{\"wrapT\":12345}","{}",MODELIO_GLB_MALFORMED);
    bad("false","{}",MODELIO_GLB_MALFORMED);
    bad("{}","{\"sampler\":2}",MODELIO_GLB_MALFORMED);
    bad("{}","{\"source\":1}",MODELIO_GLB_MALFORMED);
    bad("{}","{\"sampler\":false}",MODELIO_GLB_MALFORMED);
    bad("{\"wrap\\u0053\":10497}","{}",MODELIO_GLB_UNSUPPORTED);
    filters();
    puts("GLB core texture and sampler metadata PASS");
    return 0;
}
