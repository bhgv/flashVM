/* Copyright (c) 2027 bhgv
 * [GC:] EN: Source-built GLB to native BitmapData model bridge, failure
 * atomicity and real shared CPU/GLES draw. No stored binary models.
 * RU: GLB из исходников в модель BitmapData, атомарность отказов и общий
 * CPU/GLES вывод. Без бинарных моделей в Git.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bitmap_model_render.hpp"
#include "../src/capi/model_preview_private.hpp"
#include "../src/capi/preview_bounds.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/standard/bitmap_preview_model.hpp"
#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "modelio/glb.h"
#include "../src/avm2/bitmap_skin_import.hpp"
#include "modelio/stl.h"
#include "modelio/ply.h"
#endif
#include "../src/core/object_root_scope.hpp"
#include "flashvm/model_preview.h"
#include "flashvm/gc.h"
#include "flashvm/stage3d_renderer.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"GLB preview:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using avm2_test::Bytes;


/* EN: Add one little-endian uint32 word to the fixture wire.
 * RU: Добавить uint32 little-endian к формату теста. */
void word(Bytes &bytes, uint32_t value)
{
    for (unsigned int i = 0; i < 32; i += 8)
    {
        bytes.push_back(static_cast<unsigned char>(value >> i));
    }
}


/* EN: Build one GLB with a shared indexed quad, two translated instances
 * (one reflected) and a second empty selectable scene.
 * RU: Собрать GLB с индексированным квадратом, двумя экземплярами (один
 * отражён) и второй пустой сценой. */
Bytes fixture(bool materials = false, bool invalid = false, bool normals = false)
{
    std::string json =
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":60}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":48,\"byteLength\":12}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\","
        "\"min\":[-1,-1,0],\"max\":[1,1,0]},"
        "{\"bufferView\":1,\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}],"
        "\"nodes\":[{\"mesh\":0,\"translation\":[-2,0,0]},"
        "{\"mesh\":0,\"translation\":[2,0,0],\"scale\":[-1,1,1]}],"
        "\"scenes\":[{\"nodes\":[0,1]},{\"nodes\":[]}],\"scene\":0}";
    if (materials)
    {
        const size_t start = json.find("\"meshes\"");
        const size_t end = json.find("\"translation\":[2,");
        json.replace(start,end-start,
            "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0,0.5,0,1]}}],"
            "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]},"
            "{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1,\"material\":0}]}],"
            "\"nodes\":[{\"mesh\":0,\"translation\":[-2,0,0]},{\"mesh\":1,");
        if (invalid)
        {
            json[json.find("0.5")] = '2';
        }
    }
    if (normals)
    {
        json.replace(json.find("60"),2,"108");
        json.insert(json.find("],\"accessors\""),",{\"buffer\":0,\"byteOffset\":60,\"byteLength\":48}");
        json.insert(json.find("],\"meshes\""),
            ",{\"bufferView\":2,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"}");
        json.insert(json.find("},\"indices\""),",\"NORMAL\":2");
    }
    const unsigned int binary = normals ? 108 : 60;
    const size_t padded = (json.size()+3U)&~static_cast<size_t>(3U);
    Bytes glb;
    word(glb,0x46546c67U);
    word(glb,2U);
    word(glb,static_cast<uint32_t>(28U+padded+binary));
    word(glb,static_cast<uint32_t>(padded));
    word(glb,0x4e4f534aU);
    glb.insert(glb.end(),json.begin(),json.end());
    glb.resize(20U+padded,' ');
    word(glb,binary);
    word(glb,0x004e4942U);
    const float positions[12] = {-1,-1,0,1,-1,0,1,1,0,-1,1,0};
    for (size_t i = 0; i < 12; ++i)
    {
        uint32_t bits = 0;
        std::memcpy(&bits,positions+i,sizeof(bits));
        word(glb,bits);
    }
    const unsigned char indices[12] = {0,0,1,0,2,0,0,0,2,0,3,0};
    glb.insert(glb.end(),indices,indices+sizeof(indices));
    if (normals)
    {
        const float axes[12] = {1,0,0, 0,0,1, 0,0,1, 1,0,0};
        for (size_t i = 0; i < 12; ++i)
        {
            uint32_t bits = 0;
            std::memcpy(&bits,axes+i,sizeof(bits));
            word(glb,bits);
        }
    }
    return glb;
}


#include "preview_embedded.inc"


#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "model_preview_ply.inc"
#include "model_preview_skin.inc"


/* EN: Draw using the actual AVM2 shared native path and check lit separated
 * instances, no pixels in the gap or above them. RU: Вывести общим путём
 * AVM2 и проверить два освещённых экземпляра и пустой зазор. */
bool render(FVM_Context &context, FVM_Object &image, int policy, double expected, bool colors = false)
{
    CHECK(fvm_stage3d_set_renderer(&context,policy) == FVM_OK);
    FVM_ExecutionWorkScope work(&context);
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},24,32,32};
    FVM_Value path;
    CHECK(fvm_avm2::draw_preview_model(image,camera,false,work,path) == FVM_OK);
    CHECK(path.type == FVM_VALUE_NUMBER && path.number == expected);
    const FVM_BitmapState *state = fvm_bitmap_pixels(&image);
    const unsigned char *left = state->pixels.begin()+(32U*64U+17U)*4U;
    const unsigned char *right = state->pixels.begin()+(32U*64U+47U)*4U;
    const unsigned char *gap = state->pixels.begin()+(32U*64U+32U)*4U;
    CHECK(left[0] >= 223 && left[0] <= 225 && !left[1] && !left[2] && left[3] == 255);
    CHECK(!gap[3] && !state->pixels[3]);
    if (colors)
    {
        CHECK(!right[0] && right[1] >= 164 && right[1] <= 166 && !right[2] && right[3] == 255);
    }
    else
    {
        CHECK(!std::memcmp(left,right,4));
    }
    return true;
}


/* EN: Create count binary facets, including a misleading ASCII prefix.
 * RU: Сформировать count двоичных граней с обманчивым текстовым началом. */
Bytes stl_fixture(size_t count)
{
    Bytes result(80,0);
    std::memcpy(&result[0],"solid",5);
    word(result,static_cast<uint32_t>(count));
    const float face[] = {0,0,1,-1,-1,0,1,-1,0,1,1,0};
    for (size_t n = 0; n < count; ++n)
    {
        for (size_t i = 0; i < 12; ++i)
        {
            uint32_t bits = 0;
            std::memcpy(&bits,face+i,sizeof(bits));
            word(result,bits);
        }
        result.push_back(0);
        result.push_back(0);
    }
    return result;
}


/* [GC:] EN: Accept an ASCII solid beyond the AS parser limit and at the
 * byte ceiling. Preserve the active model on text, size and budget errors.
 * RU: Принять текстовую модель сверх лимита AS и на границе длины.
 * Сохранить модель при ошибках текста, размера или бюджета. */
bool ascii_limits(FVM_Context &context, FVM_BitmapState &bitmap)
{
    const size_t count = 392;
    const size_t unit = sizeof(modelio_stl_triangle)+3U*(sizeof(FvmPreviewPoint)+sizeof(FvmPreviewVertex));
    const size_t exact = unit*count;
    std::string text = "solid source\r\n";
    for (size_t i = 0; i < count; ++i)
    {
        text += "facet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\n"
            "endloop\nendfacet\n";
    }
    text += "endsolid source\n";
    CHECK(text.size() < 262145U);
    text.resize(262145U,' ');
    CHECK(fvm_preview_import_stl(context,bitmap,text.data(),text.size(),0x7dc7d4UL,exact,true) == FVM_OK);
    CHECK(bitmap.preview_vertices.size() == count*3 && bitmap.preview_vertices[0].color[1] == 199);
    const uint64_t active = bitmap.preview_revision;
    const FvmPreviewVertex *prior = bitmap.preview_vertices.begin();
    CHECK(fvm_preview_import_stl(context,bitmap,text.data(),text.size(),0,exact-1,true) == FVM_OUT_OF_MEMORY);
    text.resize(text.find("endsolid"));
    CHECK(fvm_preview_import_stl(context,bitmap,text.data(),text.size(),0,exact,true) == FVM_INVALID_ARGUMENT);
    text = "solid empty\nendsolid empty\n";
    CHECK(fvm_preview_import_stl(context,bitmap,text.data(),text.size(),0,exact,true) == FVM_INVALID_ARGUMENT);
    CHECK(active && bitmap.preview_revision == active && bitmap.preview_vertices.begin() == prior);
    return true;
}


/* [GC:] EN: Check exact scratch and face boundaries on a rooted bitmap.
 * Rejected input must preserve its prior revision and native arrays.
 * RU: Проверить точные пределы памяти и граней на удерживаемом bitmap.
 * При отказе сохранить версию и нативные массивы. */
bool stl_limits(FVM_Context &context, FVM_BitmapState &bitmap)
{
    const size_t unit = sizeof(modelio_stl_triangle)+3*(sizeof(FvmPreviewPoint)+sizeof(FvmPreviewVertex));
    Bytes data = stl_fixture(32768U);
    const size_t budget = unit*32768U;
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0x123456UL,budget) == FVM_OK);
    CHECK(bitmap.preview_vertices.size() == 32768U*3U && bitmap.preview_projection.empty());
    const FvmPreviewVertex *prior = bitmap.preview_vertices.begin();
    const uint64_t revision = bitmap.preview_revision;
    CHECK(prior[2].normal[2] == 1 && prior[0].color[2] == 0x56);
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0,budget-1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size()-1,0,budget) == FVM_INVALID_ARGUMENT);
    data = stl_fixture(32768U+1);
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0,budget) == FVM_OUT_OF_MEMORY);
    data = stl_fixture(1);
    data[80] = 2;
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0,budget) == FVM_INVALID_ARGUMENT);
    data[80] = 1;
    data[99] = 0x7f;
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0,budget) == FVM_INVALID_ARGUMENT);
    std::memset(&data[96],0,36);
    CHECK(fvm_preview_import_stl(context,bitmap,&data[0],data.size(),0,budget) == FVM_INVALID_ARGUMENT);
    CHECK(bitmap.preview_revision == revision && bitmap.preview_vertices.begin() == prior);
    return true;
}


/* [GC:] EN: Compare every pixel of two joined facets with and without
 * the optional map. Rotate and change scale between draws. Corner order,
 * face normals, charged work and the non-indexed fallback must be stable.
 * RU: Сравнить пиксели двух смежных граней с картой и без неё. Между
 * кадрами сменить ракурс и масштаб. Сверить порядок, нормали и работу. */
bool compare_projections(FVM_Context &context, FVM_Object &image, int policy)
{
    CHECK(fvm_stage3d_set_renderer(&context,policy) == FVM_OK);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&image);
    Bytes data = stl_fixture(2);
    const float second[] = {-1,-1,0,1,1,0,-1,1,0.5f};
    Bytes payload;
    for (unsigned int i = 0; i < 9; ++i)
    {
        uint32_t bits = 0;
        std::memcpy(&bits,second+i,sizeof(bits));
        word(payload,bits);
    }
    std::memcpy(&data[84+50+12],&payload[0],payload.size());
    const size_t base = 2*sizeof(modelio_stl_triangle)+6*(sizeof(FvmPreviewPoint)+sizeof(FvmPreviewVertex));
    const size_t extra = 6*(2*sizeof(uint32_t)+sizeof(FvmPreviewProjected));
    Bytes frames[4];
    unsigned long cost[4];
    for (unsigned int indexed = 0; indexed < 2; ++indexed)
    {
        CHECK(fvm_preview_import_stl(context,*bitmap,&data[0],data.size(),0x83aacc,
            base+extra-1+indexed) == FVM_OK);
        CHECK(bitmap->preview_projection.size() == (indexed ? 4U : 0U));
        CHECK(bitmap->preview_vertices[0].normal[2] != bitmap->preview_vertices[3].normal[2]);
        if (indexed)
        {
            CHECK(bitmap->preview_corner_points[0] == bitmap->preview_corner_points[3]);
            CHECK(bitmap->preview_corner_points[2] == bitmap->preview_corner_points[4]);
        }
        for (unsigned int i = 0; i < 4; ++i)
        {
            FVM_ExecutionWorkScope work(&context);
            const double values[] = {-35.0+i*22,15.0-i*7,23.0+i,32,32};
            FvmPreviewCamera camera;
            FVM_Value path;
            CHECK(fvm_preview::make_camera(values,camera));
            CHECK(fvm_avm2::draw_preview_model(image,camera,i >= 2,work,path,true) == FVM_OK);
            CHECK(policy == FVM_STAGE3D_CPU ? path.number == 1 : path.number >= 2);
            const unsigned char *pixels = bitmap->pixels.begin();
            if (!indexed)
            {
                frames[i] = Bytes(pixels,pixels+bitmap->pixels.size());
                cost[i] = context.avm1_steps;
            }
            else
            {
                CHECK(!std::memcmp(&frames[i][0],pixels,frames[i].size()) && cost[i] == context.avm1_steps);
                const size_t first = bitmap->preview_first_corners[0];
                double expected[3];
                fvm_preview::project(camera,bitmap->preview_vertices[first],expected);
                for (unsigned int j = 0; j < 3; ++j)
                {
                    CHECK(bitmap->preview_projection[0].values[j] == expected[j]);
                }
            }
        }
    }
    CHECK(frames[0] != frames[1] && frames[2] != frames[3]);
    return true;
}


/* [GC:] EN: Check complete publication, cursor-free retry at the exact
 * execution threshold, scratch reuse and an offscreen clear on the rooted
 * GLB image with CPU policy. Always restore the runtime budget after a call.
 * RU: Для удерживаемой модели GLB на CPU проверить атомарность, точную
 * границу работы, повторное использование буфера и очистку вне экрана.
 * После вызова восстанавливать бюджет runtime. */
bool wire_limit(FVM_Context &context, FVM_Object &image)
{
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&image);
    FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},24,32,32};
    FVM_Value path;
    {
        FVM_ExecutionWorkScope work(&context);
        CHECK(fvm_avm2::draw_preview_model(image,camera,true,work,path,true) == FVM_OK && path.number == 1);
    }
    const unsigned long cost = context.avm1_steps;
    const unsigned long original = context.runtime->config.instruction_limit;
    const size_t growth = context.stage3d_host.preview_rgba_growths;
    const unsigned char *prior = bitmap->pixels.begin();
    const Bytes frame(prior,prior+bitmap->pixels.size());
    CHECK(cost > 1 && frame[(24U*64U+9U)*4U] == 0x7b && frame[(24U*64U+9U)*4U+3] == 255);
    for (unsigned int attempt = 0; attempt < 2; ++attempt)
    {
        FVM_ExecutionWorkScope work(&context);
        context.runtime->config.instruction_limit = cost-1+attempt;
        const FVM_Result result = fvm_avm2::draw_preview_model(image,camera,true,work,path,true);
        context.runtime->config.instruction_limit = original;
        CHECK(attempt ? (result == FVM_OK && path.number == 1 && bitmap->pixels.begin() != prior) :
            (result == FVM_ERROR && path.number == 0 && bitmap->pixels.begin() == prior));
        CHECK(!std::memcmp(bitmap->pixels.begin(), &frame[0], frame.size()));
        CHECK(context.stage3d_host.preview_rgba_growths == growth);
    }
    camera.x = -4096;
    FVM_ExecutionWorkScope work(&context);
    CHECK(fvm_avm2::draw_preview_model(image,camera,true,work,path,true) == FVM_OK && path.number == 1);
    for (size_t i = 0; i < bitmap->pixels.size(); ++i)
    {
        CHECK(!bitmap->pixels[i]);
    }
    return true;
}

#endif

/* [GC:] EN: Import into a rooted same-context image, test failure and empty
 * replacement, then verify both CPU and available EGL output.
 * RU: Импортировать в удерживаемый растр своего контекста, проверить отказы,
 * пустую замену и CPU/EGL вывод. */
bool run(FVM_Context &context, FVM_Context &other)
{
    CHECK(embedded_json());
    CHECK(fvm_standard_install(&context) == FVM_OK);
    FVM_Value image;
    CHECK(fvm_bitmap_create_solid(&context,64,64,true,0xff123456UL,&image) == FVM_OK);
    FVM_ObjectRootScope root(&context,image.object);
    const Bytes glb = fixture();
    FVM_BitmapState *state = fvm_bitmap_pixels(image.object);
    CHECK(state && state->pixels[0] == 0x12 && !state->preview_revision);
    const size_t budget = 65536U;
    FVM_Result status = fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),
        FVM_MODEL_PREVIEW_DEFAULT_SCENE,0xff0000UL,budget);
#ifndef FVM_MODEL_PREVIEW_MODELIO
    (void)other;
    CHECK(status == FVM_UNSUPPORTED && !state->preview_revision && state->pixels[0] == 0x12);
    CHECK(fvm_preview_import_ply(context,*state,&glb[0],glb.size(),0,budget) == FVM_UNSUPPORTED);
    std::printf("ModelIO-disabled ABI stub verified\n");
    return true;
#else
    CHECK(status == FVM_OK);
    CHECK(state->preview_vertices.size() == 12 && state->preview_first_corners.size() == 8 &&
        state->preview_projection.size() == 8 && state->preview_corner_points.size() == 12);
    CHECK(state->preview_revision != 0 && state->pixels[0] == 0x12);
    CHECK(std::fabs(state->preview_vertices[0].position[0]+3.0/std::sqrt(10.0)) < 0.00001);
    for (size_t i = 0; i < 12; ++i)
    {
        CHECK(state->preview_vertices[i].normal[2] == 1.0f);
    }
    const FvmPreviewVertex *storage = state->preview_vertices.begin();
    const uint64_t revision = state->preview_revision;
    CHECK(fvm_bitmap_set_model_glb(&other,image.object,&glb[0],glb.size(),0,0,budget) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size()-1,0,0,budget) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),0,0,1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),0,0x1000000UL,budget) == FVM_INVALID_ARGUMENT);
    CHECK(state->preview_revision == revision && state->preview_vertices.begin() == storage && state->pixels[0] == 0x12);
    size_t low = 1U, high = budget;
    while (high-low > 1U)
    {
        const size_t middle = low+(high-low)/2U;
        const uint64_t before = state->preview_revision;
        const FvmPreviewVertex *prior = state->preview_vertices.begin();
        status = fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),0,0xff0000UL,middle);
        if (status == FVM_OK)
        {
            high = middle;
            CHECK(state->preview_revision != before);
        }
        else
        {
            low = middle;
            CHECK(status == FVM_OUT_OF_MEMORY && state->preview_revision == before &&
                state->preview_vertices.begin() == prior);
        }
    }
    const uint64_t before = state->preview_revision;
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),0,
        0xff0000UL,high-1U) == FVM_OUT_OF_MEMORY && state->preview_revision == before);
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),0,
        0xff0000UL,high) == FVM_OK && state->preview_revision != before);
    std::printf("Exact GLB preview budget fixture: %lu bytes\n",static_cast<unsigned long>(high));
    CHECK(render(context,*image.object,FVM_STAGE3D_CPU,1));
    CHECK(wire_limit(context,*image.object));
    FVM_Stage3DRendererInfo info = {};
    info.struct_size = sizeof(info);
    if (fvm_stage3d_probe_renderer(FVM_STAGE3D_ALLOW_SOFTWARE_GL,&info) == FVM_OK && info.gles)
    {
        CHECK(render(context,*image.object,FVM_STAGE3D_ALLOW_SOFTWARE_GL,info.hardware ? 3 : 2));
        std::printf("GLB rendered with %s\n",info.renderer);
    }
    const Bytes colored = fixture(true), invalid = fixture(true,true);
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&colored[0],colored.size(),0,
        0xff0000UL,budget) == FVM_OK);
    CHECK(render(context,*image.object,FVM_STAGE3D_CPU,1));
    CHECK(fvm_preview_import_glb(context,*state,&colored[0],colored.size(),0,
        0xff0000UL,budget,false,true) == FVM_OK);
    const uint64_t active = state->preview_revision;
    CHECK(fvm_preview_import_glb(context,*state,&invalid[0],invalid.size(),0,
        0xff0000UL,budget,false,true) == FVM_INVALID_ARGUMENT && state->preview_revision == active);
    CHECK(render(context,*image.object,FVM_STAGE3D_CPU,1,true));
    if (info.gles)
    {
        CHECK(render(context,*image.object,FVM_STAGE3D_ALLOW_SOFTWARE_GL,info.hardware ? 3 : 2,true));
    }
    CHECK(fvm_preview_import_glb(context,*state,&glb[0],glb.size(),1,0,budget,false) == FVM_INVALID_ARGUMENT);
    CHECK(active && state->preview_revision == active && state->preview_vertices.size() == 12);
    CHECK(ply_test(context,*image.object,info.gles ? (info.hardware ? 3 : 2) : 0));
    CHECK(shading_test(context,*image.object,info.gles ? (info.hardware ? 3 : 2) : 0));
    CHECK(ascii_limits(context,*state));
    CHECK(stl_limits(context,*state));
    CHECK(compare_projections(context,*image.object,FVM_STAGE3D_CPU));
    if (info.gles)
    {
        CHECK(compare_projections(context,*image.object,FVM_STAGE3D_ALLOW_SOFTWARE_GL));
    }
    CHECK(skin_import(context,*state));
    CHECK(fvm_bitmap_set_model_glb(&context,image.object,&glb[0],glb.size(),1,0,budget) == FVM_OK);
    CHECK(state->preview_vertices.empty() && state->preview_projection.empty() && !state->preview_revision);
    return true;
#endif
}

#include "model_preview_generated.inc"
}


/* EN: Create independent owners with ordinary runtime configuration.
 * RU: Создать независимые контексты с обычной настройкой runtime. */
int main(int argc, char **argv)
{
    if (argc != 1 && (argc != 6 || std::strcmp(argv[1],"--generated")))
    {
        std::fprintf(stderr,"Usage: %s [--generated model.glb model.gltf faces bones]\n",argv[0]);
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *other = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        fvm_context_create(runtime,&context) == FVM_OK && fvm_context_create(runtime,&other) == FVM_OK;
    bool success = ready && argc == 1 && run(*context,*other);
#ifdef FVM_MODEL_PREVIEW_MODELIO
    if (ready && argc == 6)
    {
        success = generated(*context,argv[2],argv[3],std::strtoul(argv[4],0,10),std::strtoul(argv[5],0,10));
    }
#endif
    if (other)
    {
        fvm_context_destroy(other);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
