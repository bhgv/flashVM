/* Copyright (c) 2026 bhgv
 * EN: Exact finite binary16 MRT colors with real GLES or documented fallback.
 * RU: Точные конечные цвета binary16 MRT в настоящем GLES либо fallback.
 */
extern "C"
{
#include "../src/capi/graphics_acceleration.h"
#include "../src/capi/graphics_depth_private.h"
#include "../src/capi/graphics_multisample_private.h"
#include "../src/capi/graphics_stencil_private.h"
}
#include "../src/capi/gles/batch.hpp"
#include "flashvm/graphics_render_mrt_ex.h"
#include "flashvm/graphics_texture_half.h"
#include "graphics_program_fixture.h"
#include <cstdlib>
#include <cstring>
#include <cstdio>

namespace
{

const unsigned Side = 4U; /* Dimensions / Размеры. */
const unsigned PlaneBytes = Side * Side * FVM_REFERENCE_RGBA_BYTES;
const unsigned HalfBytes = Side * Side * FVM_GRAPHICS_RGBA16F_BYTES;
const Operand zero = {0, 0, 0}; /* Padding / Заполнитель. */
const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex / Вершина. */
const unsigned char original[] = {0,0x3c, 1,0, 0,0xbc, 0,0x80}; /* 1, min subnormal, -1, -0. */
const unsigned char expected[] = {0,0x3c, 2,0x3c, 0xff,0xfb, 0,0x80}; /* ties-even, -65504, -0. */
const unsigned char expectedZero[] = {0,0x3c, 2,0x3c, 0xff,0xfb, 0,0}; /* exact zero / Точный ноль. */
const unsigned char initial8[] = {11, 22, 33, 44}; /* RGBA8 before draw / До вызова. */
const unsigned char expected8[] = {255, 0, 255, 44}; /* Masked replace / Замена с маской. */
const float colors[] = {1.00048828125f, 1.00146484375f, -65504.0f, -0.00000001490116119384765625f,
                        1, 0, 1, 1}; /* Half tie, signed underflow, exact endpoints / Округление. */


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



/* EN: Emit sparse direct outputs, optionally using an unproven temporary.
 * RU: Выпустить разреженные прямые выходы, либо недоказанный временный. */
bool shader(FVM_GraphicsDevice *device, FVM_GraphicsHandle program, bool temporary, bool mixed)
{
    Movie vertex, fragment;
    begin(&vertex, 0);
    begin(&fragment, 1);
    vertex.data[1] = fragment.data[1] = AGAL2_VERSION;
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, zero);
    Operand value = {AGAL_CONSTANT, 0, IDENTITY};
    if (temporary)
    {
        emit(&fragment, AGAL_MOV, AGAL_TEMP, 0, AGAL_ALL, value, zero);
        value.type = AGAL_TEMP;
    }
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, value, zero);
    if (mixed)
    {
        const Operand color = {AGAL_CONSTANT, 1, IDENTITY};
        emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 3, AGAL_ALL, color, zero);
    }
    CHECK(fvm_graphics_program_upload_options(device, program, vertex.data, vertex.size,
        fragment.data, fragment.size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 2, colors, 8) == FVM_OK);
    return true;
}


/* EN: Reset both complete mip planes and packed depth/stencil. If signedZero
 * is false, enabled alpha starts positive zero (eligible for GPU).
 * RU: Восстановить обе плоскости mip и D24S8; при false начать с +0 альфы. */
bool reset(FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 &full,
    unsigned char *depth, bool signedZero)
{
    unsigned char half[HalfBytes], rgba[PlaneBytes];
    for (size_t i = 0; i < sizeof(half); i += sizeof(original))
    {
        std::memcpy(half + i, original, sizeof(original));
        if (!signedZero)
        {
            half[i + 7U] = 0;
        }
    }
    for (size_t i = 0; i < sizeof(rgba); i += sizeof(initial8))
    {
        std::memcpy(rgba + i, initial8, sizeof(initial8));
        fvm_draw_depth_write(depth + i, 0x800000UL);
        depth[i + FVM_DRAW_STENCIL_OFFSET] = 9;
    }
    CHECK(fvm_graphics_texture_upload_half(device, full.color[0].texture, 0, 1, half, sizeof(half)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, full.color[3].texture, 0, 1, rgba, sizeof(rgba)) == FVM_OK);
    return true;
}


/* EN: Compare every pixel, including outside a left-half scissor. Preserve
 * exact half words and the other output; allow two D24 units from GLES.
 * RU: Сверка каждого пикселя, включая вне левого scissor. Точные half-слова,
 * соседний выход; допустимы две единицы D24 от GLES. */
bool verify(FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 &full,
    const unsigned char *depth, const unsigned char *halfColor, bool mixed,
    bool signedZero, bool drawn, bool scissor)
{
    unsigned char half[HalfBytes], rgba[PlaneBytes], initial[sizeof(original)];
    std::memcpy(initial, original, sizeof(initial));
    if (!signedZero)
    {
        initial[7] = 0;
    }
    CHECK(fvm_graphics_texture_read_half(device, full.color[0].texture, 0, 1, half, sizeof(half)) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, full.color[3].texture, 0, 1, rgba, sizeof(rgba)) == FVM_OK);
    for (size_t i = 0; i < Side * Side; ++i)
    {
        const bool covered = drawn && (!scissor || i % Side < Side / 2U);
        CHECK(!std::memcmp(half + i * sizeof(original), covered ? halfColor : initial, sizeof(original)));
        CHECK(!std::memcmp(rgba + i * sizeof(initial8), covered && mixed ? expected8 : initial8, sizeof(initial8)));
        const unsigned char *z = depth + i * FVM_DRAW_DEPTH_STRIDE;
        const unsigned long wanted = covered ? 0x400000UL : 0x800000UL;
        const unsigned long actual = fvm_draw_depth_read(z);
        CHECK(actual >= wanted - 2U && actual <= wanted + 2U);
        CHECK(z[FVM_DRAW_STENCIL_OFFSET] == (covered ? 42U : 9U));
    }
    return true;
}


/* EN: Check whether the current context advertises float color attachments.
 * RU: Проверить объявление float-целей текущего контекста. */
bool supports_float(FvmEgl *owner)
{
    if (!fvm_egl_enter(owner))
    {
        return false;
    }
    const FvmGl *gl = fvm_egl_gl(owner);
    GLint count = 0;
    bool supported = false;
    gl->glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; ++i)
    {
        const GLubyte *bytes = gl->glGetStringi(GL_EXTENSIONS, i);
        supported = supported || (bytes && !std::strcmp(reinterpret_cast<const char *>(bytes), "GL_EXT_color_buffer_float"));
    }
    fvm_egl_leave(owner);
    return supported;
}


/* EN: Exercise mixed sparse MRT and a single half target; verify actual
 * successful renderer counters, masks, signed zeros, scissor and rollback.
 * RU: Смешанный MRT с пропусками и одиночная half-цель; счётчики движков,
 * маски, знаковые нули, scissor и откат. */
bool exercise(FVM_GraphicsDevice *device, bool native)
{
    FVM_GraphicsHandle indices, program;
    FVM_GraphicsMrtAttachments2 full = FVM_GraphicsMrtAttachments2();
    full.struct_size = sizeof(full);
    full.color[0].level = full.color[3].level = 1U;
    CHECK(geometry(device, indices));
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device, Side * 2U, Side * 2U, 1, 0,
        FVM_GRAPHICS_TEXTURE_RGBA16F, &full.color[0].texture) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, Side * 2U, Side * 2U, 1, 0, &full.color[3].texture) == FVM_OK);
    FVM_GraphicsPipelineState state;
    FVM_GraphicsStencilState stencil;
    unsigned char depth[PlaneBytes];
    CHECK(fvm_graphics_pipeline_init(&state, Side, Side) == FVM_OK);
    state.depth_test = state.depth_write = 1;
    state.compare = FVM_GRAPHICS_COMPARE_LESS;
    state.color_mask = FVM_GRAPHICS_WRITE_RED | FVM_GRAPHICS_WRITE_GREEN | FVM_GRAPHICS_WRITE_BLUE;
    state.scissor_enabled = 1;
    state.scissor.width = Side / 2U;
    state.scissor.height = Side;
    fvm_draw_stencil_reset(&stencil);
    stencil.reference = 42;
    stencil.front.both_pass = FVM_GRAPHICS_STENCIL_SET;
    stencil.back = stencil.front;
    unsigned long gpu = 0, cpu = 0;
    CHECK(reset(device, full, depth, true) && shader(device, program, false, true));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &full, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    std::printf("Mixed half draw: %s (%lu GL, %lu CPU)\n", device->renderer.status,
        device->renderer.gles_draws, device->renderer.cpu_draws);
    gpu += native ? 1U : 0U;
    cpu += native ? 0U : 1U;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, expected, true, true, true, true));

    FVM_GraphicsMrtAttachments2 single = full;
    std::memset(&single.color[3], 0, sizeof(single.color[3]));
    state.scissor_enabled = 0;
    state.color_mask = FVM_GRAPHICS_WRITE_ALL;
    CHECK(reset(device, full, depth, false) && shader(device, program, false, false));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &single, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    gpu += native ? 1U : 0U;
    cpu += native ? 0U : 1U;
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, expected, false, false, true, false));

    /* EN: Enabled old -0 and indirect value provenance must select reference.
     * RU: Исходный включённый -0 и недоказанное происхождение требуют CPU. */
    CHECK(reset(device, full, depth, true));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &single, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == ++cpu);
    CHECK(verify(device, full, depth, expected, false, true, true, false));
    CHECK(reset(device, full, depth, false) && shader(device, program, true, false));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &single, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == ++cpu);
    CHECK(verify(device, full, depth, expected, false, false, true, false));

    /* EN: Computed zero becomes +0, not a stale sign bit; overflow must
     * abort all color and depth publication. / RU: Точный ноль — +0; переполнение
     * прерывает публикацию всех целей и глубины. */
    CHECK(reset(device, full, depth, false) && shader(device, program, false, false));
    float modified[4] = {colors[0], colors[1], colors[2], -0.0f};
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, modified, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &single, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_OK);
    gpu += native ? 1U : 0U;
    cpu += native ? 0U : 1U;
    CHECK(verify(device, full, depth, expectedZero, false, false, true, false));
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(reset(device, full, depth, false));
    modified[2] = 65520.0f;
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, modified, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(device, &single, indices, 0, 1,
        &state, &stencil, depth, sizeof(depth), NULL, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(device->renderer.gles_draws == gpu && device->renderer.cpu_draws == cpu);
    CHECK(verify(device, full, depth, expected, false, false, false, false));
    return true;
}

}


/* EN: Test the actual driver, force portable depth/stencil encoding.
 * RU: Проверить настоящий драйвер с переносимой упаковкой глубины/трафарета. */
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
        std::printf("SKIP GLES half: %s\n", device->renderer.status);
        fvm_graphics_device_destroy(device);
        return 77;
    }
    device->accelerator->depthCache.checked = true;
    device->accelerator->depthCache.direct = false;
    const bool native = supports_float(device->accelerator->owner);
    const bool success = exercise(device, native);
    std::printf("%s GLES half: %s, %lu GLES, %lu CPU (%s)\n", success ? "PASS" : "FAIL",
        device->renderer.renderer, device->renderer.gles_draws, device->renderer.cpu_draws, device->renderer.status);
    fvm_graphics_device_destroy(device);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
