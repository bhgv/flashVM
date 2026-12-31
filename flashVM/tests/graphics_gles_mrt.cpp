/* Copyright (c) 2026 bhgv
 * EN: Real driver tests for four and sparse AGAL2 RGBA8 render targets.
 * Compare exact color bytes to CPU, depth tolerance, stencil, fallback and
 * transaction rollback after a late driver or work-budget failure.
 * RU: Реальный драйвер для четырёх и разреженных целей AGAL2 RGBA8.
 * Сравнение цветов с CPU, допуск глубины, трафарет, fallback и откат.
 */
extern "C"
{
#include "../src/capi/graphics_acceleration.h"
#include "../src/capi/graphics_depth_private.h"
#include "../src/capi/graphics_multisample_private.h"
#include "../src/capi/agal_private.h"
#include "../src/capi/graphics_stencil_private.h"
}
#include "../src/capi/gles/batch.hpp"
#include "flashvm/graphics_render_mrt_ex.h"
#include "graphics_program_fixture.h"
#include <cstdlib>
#include <cstring>
#include <cstdio>

namespace
{

const unsigned Side = 4U;        /* Square mip dimensions / Размер mip. */
const unsigned PlaneBytes = Side * Side * FVM_REFERENCE_RGBA_BYTES;
const unsigned Full = 15U;       /* oc0..oc3 / Все выходы. */
const unsigned Sparse = 9U;      /* oc0, oc3 / Разреженные выходы. */
const unsigned char original[4][4] = {
    {11, 21, 31, 41}, {12, 22, 32, 42}, {13, 23, 33, 43}, {14, 24, 34, 44}
}; /* Independent initial values / Независимое начальное содержимое. */
const unsigned char colors[4][4] = {
    {255, 0, 0, 255}, {0, 255, 0, 255}, {0, 0, 255, 255}, {255, 255, 0, 255}
}; /* AGAL output colors / Цвета AGAL. */
const float constants[] = {1,0,0,1, 0,1,0,1, 0,0,1,1, 1,1,0,1};
const Operand zero = {0, 0, 0}; /* Padding / Заполнитель. */
const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex / Вершина. */


/* EN: One oversized triangle covers every pixel; all payloads are generated.
 * RU: Увеличенный треугольник покрывает все пиксели; данные генерируются. */
bool geometry(FVM_GraphicsDevice *device, FVM_GraphicsHandle &indices)
{
    const unsigned long words[] = {
        0xbf800000UL,0xbf800000UL,0x3e800000UL,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0x3e800000UL,0x3f800000UL,
        0xbf800000UL,0x40400000UL,0x3e800000UL,0x3f800000UL
    };
    const unsigned char order[] = {0,0,1,0,2,0};
    unsigned char wire[sizeof(words) / sizeof(words[0]) * 4U];
    for (size_t byte = 0; byte < sizeof(wire); ++byte)
    {
        wire[byte] = static_cast<unsigned char>(words[byte / 4U] >> ((byte % 4U) * 8U));
    }
    FVM_GraphicsHandle vertices;
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vertices) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertices, 0, 3, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vertices, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &indices) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, indices, 0, 3, order, sizeof(order)) == FVM_OK);
    return true;
}


/* EN: Emit exact AGAL2 outputs and the common constants, without remapping.
 * RU: Записать точные выходы AGAL2 и общие константы без перенумерации. */
bool shader(FVM_GraphicsDevice *device, FVM_GraphicsHandle program, unsigned mask)
{
    Movie vertex, fragment;
    begin(&vertex, 0);
    begin(&fragment, 1);
    vertex.data[1] = AGAL2_VERSION;
    fragment.data[1] = AGAL2_VERSION;
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, zero);
    for (unsigned slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if (mask & (1U << slot))
        {
            Operand color = {AGAL_CONSTANT, static_cast<unsigned char>(slot), IDENTITY};
            emit(&fragment, AGAL_MOV, AGAL_OUTPUT, slot, AGAL_ALL, color, zero);
        }
    }
    CHECK(fvm_graphics_program_upload_options(device, program, vertex.data, vertex.size,
        fragment.data, fragment.size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 4,
        constants, sizeof(constants) / sizeof(constants[0])) == FVM_OK);
    return true;
}


/* EN: Initialize selected mip levels and D24S8 without touching other faces.
 * RU: Заполнить выбранные mip и D24S8, не меняя соседние уровни и грани. */
bool reset(FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 &full, unsigned char *depth)
{
    unsigned char bytes[PlaneBytes];
    for (unsigned slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        for (size_t i = 0; i < sizeof(bytes); i += FVM_REFERENCE_RGBA_BYTES)
        {
            std::memcpy(bytes + i, original[slot], FVM_REFERENCE_RGBA_BYTES);
        }
        const FVM_GraphicsMrtAttachment &a = full.color[slot];
        CHECK(fvm_graphics_texture_upload(device, a.texture, a.face, a.level, bytes, sizeof(bytes)) == FVM_OK);
    }
    for (size_t i = 0; i < PlaneBytes; i += FVM_DRAW_DEPTH_STRIDE)
    {
        fvm_draw_depth_write(depth + i, 0x800000UL);
        depth[i + FVM_DRAW_STENCIL_OFFSET] = 9;
    }
    return true;
}


/* EN: Check all four real levels including unattached holes; allow two D24
 * rounding units from the GLES normalized transfer. Stencil must be exact.
 * RU: Проверить четыре уровня, включая свободные позиции; допустимы две
 * единицы округления D24 при чтении GLES. Трафарет совпадает точно. */
bool verify(FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 &full,
    const unsigned char *depth, unsigned mask, bool written, const unsigned char *last = NULL)
{
    unsigned char bytes[PlaneBytes];
    for (unsigned slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        const FVM_GraphicsMrtAttachment &a = full.color[slot];
        CHECK(fvm_graphics_texture_read(device, a.texture, a.face, a.level, bytes, sizeof(bytes)) == FVM_OK);
        const unsigned char *wanted = slot == 3U && last ? last :
            (mask & (1U << slot)) ? colors[slot] : original[slot];
        for (size_t i = 0; i < sizeof(bytes); i += FVM_REFERENCE_RGBA_BYTES)
        {
            CHECK(!std::memcmp(bytes + i, wanted, FVM_REFERENCE_RGBA_BYTES));
        }
    }
    const unsigned long wanted = written ? 0x400000UL : 0x800000UL;
    for (size_t i = 0; i < PlaneBytes; i += FVM_DRAW_DEPTH_STRIDE)
    {
        unsigned long value = fvm_draw_depth_read(depth + i);
        CHECK(value >= wanted - 2U && value <= wanted + 2U);
        CHECK(depth[i + FVM_DRAW_STENCIL_OFFSET] == (written ? 42U : 9U));
    }
    return true;
}


/* EN: Count work calls, optionally refuse the final aggregate after GLES.
 * RU: Считать вызовы учёта, при необходимости отклонить итоговый после GLES. */
struct Work
{
    unsigned calls; /* Number observed / Число вызовов. */
    unsigned refuse; /* Exact call to refuse, zero means none / Номер отказа. */
};


/* EN: Do not mutate device from callback; fail on requested call.
 * RU: Не изменять устройство из callback; отказать на указанном вызове. */
FVM_Result charge(void *state, size_t)
{
    Work *work = static_cast<Work *>(state);
    return ++work->calls == work->refuse ? FVM_UNSUPPORTED : FVM_OK;
}


/* EN: Run public MRT draw against the driver and check actual counters, exact
 * output mapping, a late budget refusal and independent blend/masks.
 * RU: Публичный MRT-вызов: реальные счётчики, выходы, поздний отказ бюджета
 * и независимое смешивание/маски. */
bool exercise(FVM_GraphicsDevice *device)
{
    FVM_GraphicsMrtAttachments2 full = FVM_GraphicsMrtAttachments2();
    full.struct_size = sizeof(full);
    FVM_GraphicsHandle indices, program;
    CHECK(geometry(device, indices));
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    for (unsigned slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        full.color[slot].face = slot == 3U ? 5U : 0U;
        full.color[slot].level = 1U;
        CHECK(fvm_graphics_texture_create(device, Side * 2U, Side * 2U,
            slot == 3U ? FVM_GRAPHICS_TEXTURE_CUBE : FVM_GRAPHICS_TEXTURE_2D, 0,
            &full.color[slot].texture) == FVM_OK);
    }
    FVM_GraphicsPipelineState state;
    FVM_GraphicsStencilState stencil;
    unsigned char depth[PlaneBytes];
    CHECK(fvm_graphics_pipeline_init(&state, Side, Side) == FVM_OK);
    state.depth_test = state.depth_write = 1;
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    fvm_draw_stencil_reset(&stencil);
    stencil.reference = 42;
    stencil.front.both_pass = FVM_GRAPHICS_STENCIL_SET;
    stencil.back = stencil.front;
    Work work = {0, 0};
    CHECK(reset(device, full, depth) && shader(device, program, Full));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &full, indices, 0, 1, &state, &stencil,
        depth, sizeof(depth), charge, &work) == FVM_OK);
    CHECK(device->renderer.gles_draws == 1 && device->renderer.cpu_draws == 0);
    CHECK(verify(device, full, depth, Full, true));

    CHECK(reset(device, full, depth));
    work.refuse = work.calls;
    work.calls = 0;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &full, indices, 0, 1, &state, &stencil,
        depth, sizeof(depth), charge, &work) == FVM_UNSUPPORTED);
    CHECK(device->renderer.gles_draws == 1 && device->renderer.cpu_draws == 0);
    CHECK(verify(device, full, depth, 0, false));

    FVM_GraphicsMrtAttachments2 sparse = full;
    std::memset(sparse.color + 1U, 0, sizeof(sparse.color[0]) * 2U);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &sparse, indices, 0, 1, &state, &stencil,
        depth, sizeof(depth), NULL, NULL) == FVM_UNSUPPORTED);
    CHECK(verify(device, full, depth, 0, false));
    CHECK(shader(device, program, Sparse));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &sparse, indices, 0, 1, &state, &stencil,
        depth, sizeof(depth), NULL, NULL) == FVM_OK);
    CHECK(device->renderer.gles_draws == 2 && device->renderer.cpu_draws == 0);
    CHECK(verify(device, full, depth, Sparse, true));

    const FvmGlIndexed &indexed = fvm_egl_gl(device->accelerator->owner)->indexed;
    const bool separate = indexed.enable && indexed.disable && indexed.equation && indexed.blend && indexed.mask;
    unsigned long gpu = device->renderer.gles_draws;
    unsigned long cpu = device->renderer.cpu_draws;
    FVM_GraphicsMrtOptions options = FVM_GraphicsMrtOptions();
    options.struct_size = sizeof(options);
    options.samples = FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    options.overrides = 1U << 3U; /* No color writes for oc3 only. / Запрет записи oc3. */
    options.color[3].blend = FVM_GRAPHICS_BLEND_REPLACE;
    CHECK(reset(device, full, depth));
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(device, &sparse, &options, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    gpu += separate ? 1U : 0U;
    cpu += separate ? 0U : 1U;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, 1U, true));

    /* EN: Saturating additive green and alpha, preserve original red/blue.
     * Common oc0 must still replace. Compare exact UNORM8 byte endpoints.
     * RU: Сложение G/A с насыщением, исходные R/B сохранены. Общий oc0
     * по-прежнему заменяется. Сверка точных конечных байтов UNORM8. */
    options.color[3].blend = static_cast<FVM_GraphicsBlend>(FVM_GRAPHICS_BLEND_FACTORS_BASE +
        FVM_GRAPHICS_FACTOR_ONE * FVM_GRAPHICS_FACTOR_COUNT + FVM_GRAPHICS_FACTOR_ONE);
    options.color[3].color_mask = FVM_GRAPHICS_WRITE_GREEN | FVM_GRAPHICS_WRITE_ALPHA;
    const unsigned char added[] = {14, 255, 34, 255};
    CHECK(reset(device, full, depth));
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(device, &sparse, &options, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    gpu += separate ? 1U : 0U;
    cpu += separate ? 0U : 1U;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, 1U, true, added));

    /* EN: No stale indexed state on a common draw following a mask or blend.
     * RU: Индексированные маска и смешивание не переносятся в общий вызов. */
    CHECK(reset(device, full, depth) && shader(device, program, Full));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &full, indices, 0, 1, &state, &stencil,
        depth, sizeof(depth), NULL, NULL) == FVM_OK);
    ++gpu;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, Full, true));

    /* EN: Straight source-over is not representable by fixed-function GL.
     * RU: Source-over с прямой альфой не представим фиксированным GL. */
    options.color[3].blend = FVM_GRAPHICS_BLEND_SOURCE_OVER;
    options.color[3].color_mask = FVM_GRAPHICS_WRITE_ALL;
    CHECK(reset(device, full, depth) && shader(device, program, Sparse));
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(device, &sparse, &options, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    ++cpu;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, Sparse, true));
    std::printf("Indexed GLES state: %s\n", separate ? "verified driver" : "CPU fallback");
    return true;
}


PFNGLREADPIXELSPROC realRead; /* Driver function during one test / Функция драйвера теста. */
PFNGLGETERRORPROC realError; /* Driver error query / Запрос ошибки. */
unsigned reads; /* Number of staging reads in test / Число чтений. */
bool refused;   /* Injected once / Однократный отказ. */


/* EN: Perform actual transfer before simulating a late failure.
 * RU: Выполнить реальный перенос до имитации позднего отказа. */
void GL_APIENTRY observe(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void *pixels)
{
    realRead(x, y, w, h, fmt, type, pixels);
    ++reads;
}


/* EN: Refuse second color transfer; the first has already succeeded.
 * RU: Отказать на втором цвете, когда первый уже прочитан. */
GLenum GL_APIENTRY fail_read()
{
    const GLenum error = realError();
    if (reads == 2U && !refused && error == GL_NO_ERROR)
    {
        refused = true;
        return GL_INVALID_OPERATION;
    }
    return error;
}


/* EN: Check target scratch on a genuine GL context with a modified second
 * read result. No publication is permitted even for the first plane.
 * RU: Проверить scratch настоящего контекста GL при отказе второго чтения.
 * Даже первая плоскость не должна публиковаться. */
bool late_failure(FVM_GraphicsDevice *device)
{
    FvmEgl *owner = device->accelerator->owner;
    CHECK(fvm_egl_enter(owner));
    FvmGl gl = *fvm_egl_gl(owner);
    FvmDrawTarget target = FvmDrawTarget();
    target.width = target.height = Side;
    target.color_mask = Sparse;
    target.sample_count = FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    unsigned char first[PlaneBytes], last[PlaneBytes];
    std::memset(first, 19, sizeof(first));
    std::memset(last, 31, sizeof(last));
    target.pixels = first;
    target.extra_pixels[2] = last;
    FvmGlesTarget state = FvmGlesTarget();
    fvm_draw_stencil_reset(&target.stencil);
    bool ok = fvm_graphics_pipeline_init(&target.state, Side, Side) == FVM_OK;
    if (ok)
    {
        FvmGl incomplete = gl;
        incomplete.indexed.mask = NULL;
        FVM_GraphicsMrtOptions options = FVM_GraphicsMrtOptions();
        options.struct_size = sizeof(options);
        options.samples = FVM_GRAPHICS_REFERENCE_SAMPLE_1;
        options.overrides = 1U << 3U;
        target.mrt = &options;
        ok = !fvm_gles_begin_target(&incomplete, &target, &state) && !state.framebuffer;
        fvm_gles_release_target(&incomplete, &state);
        state = FvmGlesTarget();
        target.mrt = NULL;
    }
    ok = ok && fvm_gles_begin_target(&gl, &target, &state);
    if (ok)
    {
        gl.glClearColor(1, 0, 0, 1);
        gl.glClear(GL_COLOR_BUFFER_BIT);
        realRead = gl.glReadPixels;
        realError = gl.glGetError;
        reads = 0;
        refused = false;
        gl.glReadPixels = observe;
        gl.glGetError = fail_read;
        ok = !fvm_gles_read_target(&gl, &target, &state) && refused && reads == 2U;
        for (size_t i = 0; i < sizeof(first); ++i)
        {
            ok = ok && first[i] == 19 && last[i] == 31;
        }
    }
    fvm_gles_release_target(&gl, &state);
    fvm_egl_leave(owner);
    CHECK(ok);
    return true;
}

}


/* EN: Admit real GLES or skip on a machine without a usable driver.
 * RU: Допустить реальный GLES либо пропустить при отсутствии драйвера. */
int main()
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    fvm_graphics_accelerate(device, FVM_STAGE3D_ALLOW_SOFTWARE_GL);
    if (!device->renderer.gles)
    {
        std::printf("SKIP GLES MRT: %s\n", device->renderer.status);
        fvm_graphics_device_destroy(device);
        return 77;
    }
    /* EN: Stress portable D24/S8 encoder after changing indexed state.
     * RU: Проверить переносимый кодировщик D24/S8 после индексированных настроек. */
    device->accelerator->depthCache.checked = true;
    device->accelerator->depthCache.direct = false;
    const bool success = exercise(device) && late_failure(device);
    std::printf("%s GLES MRT: %s, %lu GLES, %lu CPU (%s)\n", success ? "PASS" : "FAIL",
        device->renderer.renderer, device->renderer.gles_draws, device->renderer.cpu_draws, device->renderer.status);
    fvm_graphics_device_destroy(device);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
