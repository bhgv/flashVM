/* Copyright (c) 2026 bhgv
 * EN: Reconcile software device charges with independent byte counts across
 * typed storage, AGAL replacement, target scopes, failure and device loss.
 * RU: Сверить расходы программного устройства с независимым подсчётом байтов
 * для буферов, замены AGAL, целей рендера, ошибок и потери устройства.
 */
#include "flashvm/graphics_buffer.h"
#include "flashvm/graphics_multisample.h"
#include "flashvm/graphics_target.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>


/* EN: Exercise one generation of device d. Verify every release and leave
 * the device restored. Return zero on the first failure.
 * RU: Проверить поколение устройства d и каждое освобождение, восстановить
 * устройство. При первой ошибке вернуть ноль. */
static int generation(FVM_GraphicsDevice *d)
{
    FVM_GraphicsHandle raw, vertex, index, texture, program, extra;
    FVM_GraphicsMemory m;
    FVM_GraphicsDeviceInfo info;
    Movie vs, fs;
    const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY};
    const Operand color = {AGAL_CONSTANT, 0, IDENTITY};
    const Operand unused = {0, 0, 0};
    unsigned long initial, loaded;
    m.struct_size = 0;
    m.used = 123;
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_INVALID_ARGUMENT && m.used == 123);
    m.struct_size = sizeof(m);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_memory(NULL, &m) == FVM_INVALID_ARGUMENT && m.used == 123);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.used == 0);
    CHECK(fvm_graphics_device_configure_reference_multisample(d, 2, 2, 4, 1) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.used == 160 &&
        m.surfaces == 32 && m.samples == 64 && m.depth == 64);
    CHECK(fvm_graphics_buffer_create(d, 7, &raw) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vertex) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &index) == FVM_OK);
    CHECK(fvm_graphics_texture_create(d, 4, 4, FVM_GRAPHICS_TEXTURE_2D, 0, &texture) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.raw == 7 && m.vertices == 48 &&
        m.indices == 6 && m.textures == 84 && m.used == 305);
    CHECK(fvm_graphics_program_create(d, &program) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.programs && m.used == 305 + m.programs);
    initial = m.programs;
    begin(&vs, 0);
    emit(&vs, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    begin(&fs, 1);
    emit(&fs, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, color, unused);
    CHECK(upload(d, program, &vs, &fs) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.programs > initial && m.used == 305 + m.programs);
    loaded = m.programs;
    CHECK(upload(d, program, &vs, &fs) == FVM_OK);
    --fs.size;
    CHECK(upload(d, program, &vs, &fs) != FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.programs == loaded);
    CHECK(fvm_graphics_device_set_render_texture_multisample(d, texture, 0, 4, 1) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(d, m.limit, &extra) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && m.target_depth == 256 &&
        m.target_colors == 256 && m.used == 817 + loaded);
    CHECK(fvm_graphics_device_info(d, &info) == FVM_OK && info.used_bytes == m.used && info.buffers == 5);
    CHECK(fvm_graphics_program_dispose(d, program) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && !m.programs && m.used == 817);
    CHECK(fvm_graphics_texture_dispose(d, texture) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && !m.textures && !m.target_depth &&
        !m.target_colors && m.used == 221);
    CHECK(fvm_graphics_buffer_dispose(d, raw) == FVM_OK);
    CHECK(fvm_graphics_buffer_dispose(d, index) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && !m.raw && !m.indices && m.used == 208);
    CHECK(fvm_graphics_device_lose(d) == FVM_OK);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && !m.used && !m.vertices && m.limit);
    CHECK(fvm_graphics_device_restore(d) == FVM_OK);
    CHECK(fvm_graphics_buffer_dispose(d, vertex) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_memory(d, &m) == FVM_OK && !m.used);
    return 1;
}


/* EN: Repeat without replacing the device. Exit nonzero on any failure.
 * RU: Повторить без замены устройства. При ошибке завершиться с ненулевым кодом. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    unsigned int i;
    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    for (i = 0; i < 128; ++i)
    {
        if (!generation(device))
        {
            fvm_graphics_device_destroy(device);
            return EXIT_FAILURE;
        }
    }
    fvm_graphics_device_destroy(device);
    puts("PASS CPU budget by resource, failed replacement, MSAA targets and 128 recoveries");
    return EXIT_SUCCESS;
}
