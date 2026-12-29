/* Copyright (c) 2026 bhgv
 * EN: Camera fixture and analytic clip-space checks, without binary assets.
 * RU: Камеры и аналитическая проверка clip-space без бинарных ресурсов.
 */
#include "modelio/gltf.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"camera:%d: %s\n",__LINE__,#x); exit(1); } } while (0)

static const char good[] =
    "{\"asset\":{\"version\":\"2.0\"},\"cameras\":["
    "{\"type\":\"perspective\",\"perspective\":{\"yfov\":1.57079632679,\"znear\":1,\"zfar\":9,\"aspectRatio\":2}},"
    "{\"perspective\":{\"znear\":2,\"yfov\":1.57079632679},\"type\":\"perspective\"},"
    "{\"type\":\"orthographic\",\"orthographic\":{\"xmag\":-3,\"ymag\":4,\"znear\":0,\"zfar\":8}}],"
    "\"nodes\":[{\"camera\":2}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";

/* EN: Build a GLB from source JSON. RU: Собрать GLB из исходного JSON. */
static void fixture(const char *json, void **bytes, size_t *size)
{
    CHECK(modelio_glb_encode(json,strlen(json),NULL,0,65536,bytes,size)==MODELIO_GLB_OK);
}

/* EN: Compare analytic NDC depth (including perspective divide).
 * RU: Сравнить аналитическую NDC глубину, включая деление перспективы. */
static void depth(const float m[16], double z, double expected)
{
    CHECK(fabs((m[10]*z+m[14])/(m[11]*z+m[15])-expected)<0.00001);
}

/* EN: Expect failure with byte-identical output. RU: При отказе выход побайтно неизменен. */
static void reject(const char *camera, modelio_glb_status expected)
{
    char json[512];
    modelio_gltf_camera out, saved;
    void *bytes;
    size_t size;
    CHECK(snprintf(json,sizeof(json),"{\"asset\":{\"version\":\"2.0\"},\"cameras\":[%s]}",camera)>0);
    memset(&out,0x55,sizeof(out));
    memcpy(&saved,&out,sizeof(out));
    fixture(json,&bytes,&size);
    CHECK(modelio_gltf_decode_camera(bytes,size,0,65536,&out)==expected);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    modelio_glb_free_bytes(bytes);
}

/* EN: Validate selected/default scene references, finite and infinite
 * projection, mirrored orthographic axis, numeric errors and budget boundary.
 * RU: Ссылки сцены, конечная и бесконечная проекции, зеркальная ось,
 * числовые ошибки и границы бюджета. */
int main(void)
{
    modelio_gltf_camera c, saved;
    modelio_gltf_scene *scene = NULL;
    float m[16], before[16];
    void *bytes;
    size_t size, low=0, high=65536, mid;
    fixture(good,&bytes,&size);
    CHECK(modelio_gltf_decode_scene(bytes,size,MODELIO_GLTF_NO_INDEX,65536,&scene)==MODELIO_GLB_OK);
    CHECK(scene->node_count==1 && scene->nodes[0].camera_index==2);
    CHECK(modelio_gltf_decode_camera(bytes,size,0,high,&c)==MODELIO_GLB_OK);
    CHECK(c.kind==MODELIO_GLTF_PERSPECTIVE && c.has_zfar && c.has_aspect_ratio);
    CHECK(modelio_gltf_camera_projection(&c,0,m)==MODELIO_GLB_OK);
    CHECK(fabs(m[0]-0.5)<0.00001 && fabs(m[5]-1)<0.00001);
    depth(m,-1,-1); depth(m,-9,1);
    CHECK(modelio_gltf_decode_camera(bytes,size,1,high,&c)==MODELIO_GLB_OK);
    CHECK(!c.has_zfar && !c.has_aspect_ratio);
    CHECK(modelio_gltf_camera_projection(&c,4,m)==MODELIO_GLB_OK);
    CHECK(fabs(m[0]-0.25)<0.00001);
    depth(m,-2,-1); depth(m,-10000000,1);
    memcpy(before,m,sizeof(m));
    CHECK(modelio_gltf_camera_projection(&c,0,m)==MODELIO_GLB_ARGUMENT && !memcmp(m,before,sizeof(m)));
    CHECK(modelio_gltf_decode_camera(bytes,size,scene->nodes[0].camera_index,high,&c)==MODELIO_GLB_OK);
    CHECK(c.kind==MODELIO_GLTF_ORTHOGRAPHIC && c.xmag==-3 && c.ymag==4);
    CHECK(modelio_gltf_camera_projection(&c,0,m)==MODELIO_GLB_OK);
    CHECK(fabs(m[0]+1.0/3)<0.00001 && fabs(m[5]-0.25)<0.00001);
    depth(m,0,-1); depth(m,-8,1);
    memcpy(&saved,&c,sizeof(c));
    CHECK(modelio_gltf_decode_camera(bytes,size,3,high,&c)==MODELIO_GLB_ARGUMENT && !memcmp(&saved,&c,sizeof(c)));
    while (high-low>1) {
        modelio_glb_status status;
        mid=low+(high-low)/2;
        status=modelio_gltf_decode_camera(bytes,size,2,mid,&c);
        CHECK(status==MODELIO_GLB_LIMIT || status==MODELIO_GLB_OK);
        if (status==MODELIO_GLB_OK) high=mid; else low=mid;
    }
    memcpy(&saved,&c,sizeof(c));
    CHECK(modelio_gltf_decode_camera(bytes,size,2,high-1,&c)==MODELIO_GLB_LIMIT && !memcmp(&saved,&c,sizeof(c)));
    CHECK(modelio_gltf_decode_camera(bytes,size,2,high,&c)==MODELIO_GLB_OK);
    modelio_gltf_scene_free(scene);
    modelio_glb_free_bytes(bytes);
    /* Result remains independent of the released buffer. */
    CHECK(modelio_gltf_camera_projection(&c,0,m)==MODELIO_GLB_OK);
    memcpy(before,m,sizeof(m));
    c.xmag=FLT_MIN*0.125f;
    CHECK(modelio_gltf_camera_projection(&c,0,m)==MODELIO_GLB_LIMIT && !memcmp(m,before,sizeof(m)));
    reject("{\"type\":\"orthographic\",\"perspective\":{\"yfov\":1,\"znear\":1}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"orthographic\",\"orthographic\":{\"xmag\":1,\"ymag\":1,\"zfar\":8}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znear\":1,\"znear\":2}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znear\":1,\"zfar\":1}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":\"1\",\"znear\":1}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znear\":1e999}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znear\":1,\"aspectRatio\":0}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"orthographic\",\"orthographic\":{\"xmag\":0,\"ymag\":1,\"znear\":0,\"zfar\":1}}",MODELIO_GLB_MALFORMED);
    reject("{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znea\\u0072\":1}}",MODELIO_GLB_UNSUPPORTED);
    printf("Camera: finite/infinite/orthographic, depth, metadata, malformed and peak budget %lu: PASS\n",(unsigned long)high);
    return 0;
}
