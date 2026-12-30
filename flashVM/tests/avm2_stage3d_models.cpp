/* Copyright (c) 2026 bhgv
 * EN: Draw the IDE's two OBJ examples through SWF13 ABC, AGAL1 and D24S8 without ASC.
 * RU: Рисование двух OBJ из IDE через ABC SWF13, AGAL1 и D24S8 без внешнего ASC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/graphics_depth.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d_renderer.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "graphics_program_fixture.h"
#include <cstdio>

#undef CHECK
/* EN: Report the first failed condition once. RU: Сообщить о первой ошибке проверки. */
#define CHECK(test)                                                                    \
    do                                                                                 \
    {                                                                                  \
        if (!(test))                                                                   \
        {                                                                              \
            std::fprintf(stderr, "Stage3D models:%d: %s\n", __LINE__, #test);           \
            return false;                                                              \
        }                                                                              \
    } while (0)

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;
using avm2_test::Bytes;

const unsigned int Side = 96;                   /* Pixels per row / Пикселей в строке. */
const unsigned int FrameSize = Side * Side * 4; /* Bytes per surface / Байтов на поверхность. */
const unsigned int MaxPoints = 128;             /* OBJ vertex capacity / Предел вершин OBJ. */
const unsigned int MaxFaces = 256;              /* Triangle capacity / Предел треугольников. */


/* EN: Match desktop.Mesh3D before lighting. A shared point has a separate va1 for each material.
 * RU: Цвета desktop.Mesh3D до освещения. Общей точке нужен свой va1 на каждый материал. */
struct Material
{
    const char *name; /* OBJ usemtl label / Имя из usemtl в OBJ. */
    unsigned int rgb; /* Packed 0xRRGGBB / Цвет в формате 0xRRGGBB. */
};

const Material materials[] = { /* Unlit palette / Палитра без освещения. */
    {"ink", 0x426184}, {"ocean", 0x28bfc4}, {"coral", 0xff694e},
    {"gold", 0xffc857}, {"sand", 0xffdcaa}, {"ivory", 0xf3faff}
};
const unsigned int Palette = sizeof(materials) / sizeof(*materials); /* Colours per point / Цветов на точку. */


/* EN: One model-space vertex. RU: Вершина в системе координат модели. */
struct Point
{
    double x; /* Horizontal position / Положение по горизонтали. */
    double y; /* Height / Высота. */
    double z; /* Depth toward viewer / Глубина к наблюдателю. */
};


/* EN: Retain the source positions and expanded material indices separately.
 * RU: Хранить исходные позиции отдельно от индексов с учётом материала. */
struct Mesh
{
    Point points[MaxPoints];          /* OBJ positions / Позиции из OBJ. */
    unsigned int pointCount;          /* Positions read / Прочитано позиций. */
    unsigned int faceCount;           /* Complete triangles / Полных треугольников. */
    unsigned int order[MaxFaces * 3]; /* Three indices per face / Три индекса на грань. */
};


/* EN: Read the borrowed OBJ stream into mesh. Reject I/O errors, unknown
 * materials and faces outside the examples' one-based triangle subset.
 * RU: Прочитать заимствованный поток OBJ в mesh. Вернуть false при ошибке
 * чтения, неизвестном материале или нарушении формата треугольников примеров. */
bool readMesh(std::FILE *input, Mesh &mesh)
{
    char row[256];
    char name[32];
    char extra;
    unsigned int material = Palette;
    mesh.faceCount = 0;
    mesh.pointCount = 0;
    while (std::fgets(row, sizeof(row), input))
    {
        if (row[0] == '#' || row[0] == '\n')
        {
            continue;
        }
        if (std::sscanf(row, "usemtl %31s %c", name, &extra) == 1)
        {
            material = 0;
            while (material < Palette && std::strcmp(name, materials[material].name))
            {
                ++material;
            }
            CHECK(material < Palette);
        }
        else if (row[0] == 'v')
        {
            CHECK(mesh.pointCount < MaxPoints);
            Point &p = mesh.points[mesh.pointCount++];
            CHECK(std::sscanf(row, "v %lf %lf %lf %c", &p.x, &p.y, &p.z, &extra) == 3);
        }
        else
        {
            unsigned int f[3];
            CHECK(mesh.faceCount < MaxFaces && material < Palette &&
                std::sscanf(row, "f %u %u %u %c", f, f+1, f+2, &extra) == 3);
            for (unsigned int i = 0; i < 3; ++i)
            {
                CHECK(f[i] > 0 && f[i] <= mesh.pointCount);
                mesh.order[mesh.faceCount*3 + i] = (f[i]-1)*Palette + material;
            }
            ++mesh.faceCount;
        }
    }
    return !std::ferror(input);
}


/* EN: Return SWF13 bytes containing two guest closures. The second runs the whole frame in one
 * invocation, including allocation, upload, depth comparison and present.
 * RU: Вернуть байты SWF13 с двумя гостевыми замыканиями. Второе выполняет весь кадр за один вызов,
 * включая создание буферов, загрузку, проверку глубины и показ. */
Bytes sceneMovie(bool software)
{
    const char *names[] = {"requestContext3D", "configureBackBuffer", "createVertexBuffer",
        "createIndexBuffer", "uploadFromVector", "setVertexBufferAt", "createProgram", "upload",
        "setProgram", "setDepthTest", "clear", "drawTriangles", "present", "less", "open", "frame", "software"};
    const unsigned char pool = 1 + sizeof(names)/sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0,pool};
    Bytes abc(prefix, prefix+sizeof(prefix));
    for (unsigned char i = 1; i < pool; ++i)
    {
        avm2_test::string(abc, names[i-1]);
    }
    const unsigned char ns[] = {2,0x16,0,0,pool};
    abc.insert(abc.end(), ns, ns+sizeof(ns));
    for (unsigned char i = 1; i < pool; ++i)
    {
        const unsigned char qname[] = {7,1,i};
        abc.insert(abc.end(), qname, qname+sizeof(qname));
    }
    const unsigned char script[] = {
        3, 0,0,0,0, 1,0,0,0,0, 7,0,0,0,0,0,0,0,0,0,0,
        0,0,1,0,2, 15,0,1,0,0, 16,0,2,0,0, 3
    };
    abc.insert(abc.end(), script, script+sizeof(script));
    const unsigned char init[] = {0xd0,0x30, 0xd0,0x40,1,0x6d,1, 0xd0,0x40,2,0x6d,2, 0x47};
    const unsigned char cpu[] = {0xd1,0x2c,17,0x4f,1,1,0x47}; // plane.requestContext3D("software")
    const unsigned char open[] = {0xd1,0x4f,1,0,0x47}; // plane.requestContext3D()
    // EN: Locals 1..7 hold frame arguments. Locals 8..10 hold the vertex buffer, index buffer and program.
    // RU: В регистрах 1..7 аргументы кадра, в 8..10 буфер вершин, буфер индексов и программа.
    const unsigned char frame[] = {
        0xd1,0x24,Side,0x24,Side,0x24,0,0x26,0x4f,2,4, // configureBackBuffer(side,side,0,true)
        0xd1,0x62,6,0x24,8,0x46,3,2,0x63,8,           // vb = createVertexBuffer(n,8)
        0xd1,0x62,7,0x46,4,1,0x63,9,                  // ib = createIndexBuffer(m)
        0x62,8,0xd2,0x24,0,0x62,6,0x4f,5,3,           // vb.uploadFromVector(vertices,0,n)
        0x62,9,0xd3,0x24,0,0x62,7,0x4f,5,3,           // ib.uploadFromVector(indices,0,m)
        0xd1,0x24,0,0x62,8,0x24,0,0x4f,6,3,           // setVertexBufferAt(0,vb,0)
        0xd1,0x24,1,0x62,8,0x24,4,0x4f,6,3,           // setVertexBufferAt(1,vb,4)
        0xd1,0x46,7,0,0x63,10,                        // program = createProgram()
        0x62,10,0x62,4,0x62,5,0x4f,8,2,               // program.upload(vs,fs)
        0xd1,0x62,10,0x4f,9,1,                        // setProgram(program)
        0xd1,0x26,0x2c,14,0x4f,10,2,                  // setDepthTest(true,"less")
        0xd1,0x4f,11,0,                               // clear()
        0xd1,0x62,9,0x4f,12,1,                        // drawTriangles(ib)
        0xd1,0x4f,13,0,0x47                           // present()
    };
    avm2_test::body(abc, 0,2,1,0,1, init,sizeof(init));
    avm2_test::body(abc, 1,2,2,1,1, software ? cpu : open, software ? sizeof(cpu) : sizeof(open));
    avm2_test::body(abc, 2,5,11,1,1, frame,sizeof(frame));
    return avm2_test::movie(abc, 0, false, 13);
}


/* [GC:] EN: Invoke the script slot rooted by the active SWF at root with count
 * borrowed args. Return false on an unexpected script layout or invocation failure.
 * RU: Вызвать слот скрипта активного SWF с корнем root и count аргументами args.
 * Вернуть false при неожиданной структуре скрипта или ошибке вызова. */
bool guest(FVM_Object *root, unsigned int slot, unsigned int count, FVM_Value *args)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    CHECK(plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == 3);
    FVM_Value receiver;
    FVM_Value result;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(root->owner);
    CHECK(invoke_function(root->owner, plan->entries[0].state.values[slot].object, receiver,
        count, args, 1024UL*1024UL, 0, work, result) == FVM_OK);
    return true;
}


/* [GC:] EN: Write an AGAL1 ByteArray owned by context to value. The vertex
 * program passes position and colour, the fragment program reads v0. Return false
 * if the array is unavailable. The caller roots the result.
 * RU: Записать в value принадлежащий context массив AGAL1. Вершинная программа
 * передаёт позицию и цвет, фрагментная читает v0. При отсутствии массива вернуть
 * false. Вызывающая сторона удерживает результат. */
bool shader(FVM_Context *context, FVM_Value &value, bool fragment)
{
    const Operand position = {AGAL_ATTRIBUTE,0,IDENTITY};
    const Operand color = {AGAL_ATTRIBUTE,1,IDENTITY};
    const Operand varying = {AGAL_VARYING,0,IDENTITY};
    const Operand unused = {0,0,0};
    Movie code;
    begin(&code, fragment ? 1 : 0);
    emit(&code, AGAL_MOV, AGAL_OUTPUT, 0, 15, fragment ? varying : position, unused);
    if (!fragment)
    {
        emit(&code, AGAL_MOV, AGAL_VARYING, 0, 15, color, unused);
    }
    CHECK(new_byte_array(context, 0, value) == FVM_OK);
    ByteArray *bytes = byte_array(context, value);
    CHECK(bytes);
    bytes->data.resize(code.size);
    for (size_t i = 0; i < code.size; ++i)
    {
        bytes->data[i] = code.data[i];
    }
    return true;
}


/* [GC:] EN: Render mesh on the borrowed device via root. Reverse face order
 * only when requested. Keep vectors and shaders rooted through the call.
 * Return false on setup or script failure.
 * RU: Нарисовать mesh на заимствованном устройстве через root. При reverse
 * обходить грани в обратном порядке. Удерживать векторы и шейдеры до возврата.
 * При ошибке подготовки или вызова вернуть false. */
bool draw(FVM_Object *root, FVM_Object *device, const Mesh &mesh, bool reverse)
{
    FVM_Context *context = root->owner;
    FVM_Value args[7];
    args[0] = object(device);
    const unsigned int vertices = mesh.pointCount * Palette;
    const unsigned int indices = mesh.faceCount * 3;
    CHECK(new_vector(context, VectorNumberType, vertices*8, false, args[1]) == FVM_OK);
    FVM_ObjectRootScope vb(context, args[1].object);
    CHECK(new_vector(context, VectorUIntType, indices, false, args[2]) == FVM_OK);
    FVM_ObjectRootScope ib(context, args[2].object);
    for (unsigned int i = 0; i < vertices; ++i)
    {
        // EN: Oblique projection, Y up. Larger world Z is closer.
        // RU: Косоугольная проекция, Y вверх. Большие Z ближе.
        const Point &p = mesh.points[i / Palette];
        const unsigned int rgb = materials[i % Palette].rgb;
        const double row[] = {0.31*p.x - 0.09*p.z, 0.31*(p.y-1.9) - 0.065*p.z, 0.5-0.15*p.z, 1,
            (rgb>>16)/255.0, ((rgb>>8)&255)/255.0, (rgb&255)/255.0, 1};
        for (unsigned int j = 0; j < 8; ++j)
        {
            vector_value(context, args[1])->elements.set(8 * i + j, number(row[j]));
        }
    }
    for (unsigned int i = 0; i < indices; ++i)
    {
        const unsigned int face = reverse ? mesh.faceCount-1-i/3 : i/3;
        vector_value(context, args[2])->elements.set(i, number(mesh.order[face*3+i%3]));
    }
    CHECK(shader(context, args[3], false));
    FVM_ObjectRootScope vs(context, args[3].object);
    CHECK(shader(context, args[4], true));
    FVM_ObjectRootScope fs(context, args[4].object);
    args[5] = number(vertices);
    args[6] = number(indices);
    return guest(root, 2, 7, args);
}


/* EN: Snapshot both surfaces of one present. RU: Снимок двух поверхностей одного кадра. */
struct Frame
{
    unsigned char rgba[FrameSize];  /* RGBA8 colour / Цвет RGBA8. */
    unsigned char depth[FrameSize]; /* D24S8 depth and stencil / Глубина и трафарет D24S8. */
};


/* EN: Copy present serial from plane zero of context into frame. Reject
 * read errors, unexpected coverage or a mismatch between colour and depth.
 * RU: Скопировать кадр serial нулевого слоя context в frame. Вернуть false
 * при ошибке чтения, неверном покрытии или расхождении цвета и глубины. */
bool capture(FVM_Context *context, unsigned int serial, Frame &frame)
{
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    unsigned char *pixels = frame.rgba;
    unsigned char *depth = frame.depth;
    CHECK(fvm_stage3d_info(context, 0, &info) == FVM_OK && info.width == Side &&
        info.height == Side && info.present_id == serial);
    CHECK(fvm_stage3d_readback(context, 0, pixels, FrameSize) == FVM_OK &&
        fvm_graphics_device_read_reference_depth(stage3d_device(context, 0), depth, FrameSize) == FVM_OK);
    unsigned int covered = 0;
    for (unsigned int i = 0; i < FrameSize; i+=4)
    {
        const bool painted = pixels[i] || pixels[i+1] || pixels[i+2];
        const bool written = depth[i] != 255 || depth[i+1] != 255 || depth[i+2] != 255;
        CHECK(painted == written && pixels[i+3] == 255 && depth[i+3] == 0);
        if (painted)
        {
            ++covered;
        }
    }
    std::printf("SWF13 present %u, %u covered pixels\n", serial, covered);
    return covered > 500 && covered < Side*Side/2;
}


/* EN: Return packed RGB at valid (x,y) in borrowed top-first RGBA pixels.
 * RU: Вернуть RGB в допустимой точке (x,y) буфера RGBA со строками сверху вниз. */
unsigned int pixel(const unsigned char *pixels, unsigned int x, unsigned int y)
{
    const unsigned char *p = pixels + 4*(y*Side+x);
    return (p[0]<<16) | (p[1]<<8) | p[2];
}


#include "avm2_stage3d_models_compare.inc"


/* [GC:] EN: Draw both meshes on one plane of context. Fail if setup fails
 * or reversing face order after collection changes colour or depth.
 * RU: Нарисовать обе модели на одном слое context. Вернуть false при ошибке
 * подготовки или изменении цвета или глубины при обратном обходе после сборки. */
bool run(FVM_Context *context, const Mesh *meshes, int policy, bool &skipped)
{
    FVM_Stage3DRendererInfo info;
    info.struct_size = sizeof(info);
    const bool software = policy == FVM_STAGE3D_CPU;
    const Bytes movie = sceneMovie(software);
    int selected = -1;
    CHECK(fvm_stage3d_get_renderer(context, &selected) == FVM_OK && selected == FVM_STAGE3D_AUTO);
    CHECK(fvm_stage3d_set_renderer(context, -1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_CPU) == FVM_NOT_FOUND);
    CHECK(fvm_stage3d_set_renderer(context, software ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : policy) == FVM_OK);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_NOT_FOUND);
    avm2_test::Trace trace;
    CHECK(fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP11_0) == FVM_OK);
    CHECK(avm2_test::first_frame(movie, trace, context) == FVM_OK);
    FVM_Object *stage = 0;
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage, Stage3DPlaneSlot);
    CHECK(plane);
    FVM_Value arg = object(plane);
    CHECK(guest(trace.root, 1, 1, &arg) && !load_object(plane, PlaneContext));
    // EN: Changing policy cannot redirect a pending request, even before its first draw.
    // RU: Смена политики не затрагивает уже поставленный запрос даже до первого кадра.
    CHECK(fvm_stage3d_set_renderer(context, FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK && info.policy == policy);
    std::printf("policy=%d GLES=%d hardware=%d renderer=%s status=%s\n",
        policy, info.gles, info.hardware, info.renderer, info.status);
    CHECK(!software || (!info.gles && !info.renderer[0]));
    CHECK(policy != FVM_STAGE3D_AUTO || info.gles == info.hardware);
    if (policy == FVM_STAGE3D_ALLOW_SOFTWARE_GL && !info.gles)
    {
        skipped = true;
        return true;
    }
    FVM_Object *device = load_object(plane, PlaneContext);
    CHECK(device);
    Frame images[2];
    Frame reversed;
    for (unsigned int scene = 0; scene < 2; ++scene)
    {
        Frame &normal = images[scene];
        CHECK(draw(trace.root, device, meshes[scene], false) && capture(context, 2*scene+1, normal));
        CHECK(fvm_gc_collect(context, 0) == FVM_OK);
        CHECK(draw(trace.root, device, meshes[scene], true) && capture(context, 2*scene+2, reversed));
        CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK);
        std::printf("GLES=%lu CPU=%lu %s\n", info.gles_draws, info.cpu_draws, info.status);
        CHECK((info.gles ? info.gles_draws : info.cpu_draws) == 2U * (scene + 1U));
        CHECK(!std::memcmp(normal.rgba, reversed.rgba, FrameSize));
        CHECK(!std::memcmp(normal.depth, reversed.depth, FrameSize));
        CHECK(pixel(normal.rgba, 0, 0) == 0);
        // EN: Gold jib or coral stripe in front of Z=0, hence D24 < 0.5.
        // RU: Стаксель и полоса ближе плоскости Z=0, поэтому D24 < 0.5.
        const unsigned int probe = scene ? 53*Side+48 : 57*Side+59;
        CHECK(normal.depth[probe*4+2] < 128);
        if (scene == 0)
        {
            CHECK(pixel(normal.rgba, 35, 57) == 0xf3faff && pixel(normal.rgba, 59, 57) == 0xffc857);
        }
        else
        {
            CHECK(pixel(normal.rgba, 35, 57) == 0 && pixel(normal.rgba, 48, 53) == 0xff694e);
        }
    }
    if (info.gles)
    {
        CHECK(compareModels(trace.root, plane, device, meshes, images, policy));
    }
    CHECK(fvm_stage3d_lose(context, 0) == FVM_OK);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_NOT_FOUND);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK && info.policy == policy);
    CHECK(!info.gles_draws && !info.cpu_draws);
    return true;
}
}


/* EN: Expect two OBJ paths in argv. Return zero if the interpreter and
 * available JIT pass independently without ASC, a window or a GPU.
 * RU: Ожидать два пути OBJ в argv. Вернуть ноль после успешных независимых
 * проверок интерпретатора и доступного JIT без ASC, окна и GPU. */
int main(int argc, char **argv)
{
    int policy = FVM_STAGE3D_AUTO;
    if (argc == 4 && !std::strcmp(argv[3], "--gles"))
    {
        policy = FVM_STAGE3D_ALLOW_SOFTWARE_GL;
    }
    else if (argc == 4 && !std::strcmp(argv[3], "--software"))
    {
        policy = FVM_STAGE3D_CPU;
    }
    else if (argc != 3)
    {
        return 1;
    }
    Mesh meshes[2];
    for (unsigned int i = 0; i < 2; ++i)
    {
        std::FILE *input = std::fopen(argv[i+1], "r");
        if (!input)
        {
            return 1;
        }
        const bool ok = readMesh(input, meshes[i]);
        std::fclose(input);
        if (!ok || meshes[i].pointCount != (i ? 73U : 40U) ||
            meshes[i].faceCount != (i ? 142U : 53U))
        {
            return 1;
        }
    }
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    bool skipped = false;
    for (int jit = 0; ok && !skipped && jit <= (fvm_jit_available() ? 1 : 0); ++jit)
    {
        FVM_Context *context = 0;
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_execution_set_mode(context, jit ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER, 0) == FVM_OK &&
            run(context, meshes, policy, skipped) && fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (jit ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
        std::printf("Stage3D models %s %s\n", jit ? "JIT" : "interpreter", skipped ? "SKIP" : ok ? "PASS" : "FAIL");
        if (context)
        {
            fvm_context_destroy(context);
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? (skipped ? 77 : 0) : 1;
}
