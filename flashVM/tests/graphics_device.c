/* Copyright (c) 2026 bhgv
 * EN: Exercise the CPU reference and independent bounded mock through the same ABI.
 * RU: Испытать эталон CPU и независимый ограниченный mock через один ABI.
 */
#include "flashvm/graphics_device.h"
#include "flashvm/graphics_buffer.h"
#include "flashvm/graphics_texture.h"
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include "../src/capi/graphics_device_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Stop at the first incorrect result, preserving evaluated calls.
 * RU: Остановиться на первой ошибке, не пропуская вычисление вызовов. */
#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "GraphicsDevice line %d: %s\n", __LINE__, #expression); \
        return 0; \
    } \
} while (0)


/* EN: Return a configured scalar snapshot or report a failure.
 * RU: Вернуть скалярный снимок или сообщить об ошибке. */
static int info(FVM_GraphicsDevice *device, FVM_GraphicsDeviceInfo *value)
{
    value->struct_size = sizeof(*value);
    return fvm_graphics_device_info(device, value) == FVM_OK;
}


/* EN: Two CPU devices exercise budget, image publication, distinct tokens and loss.
 * RU: Два CPU-устройства проверяют бюджет, показ, разные токены и потерю. */
static int test_cpu(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo snapshot;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle buffer;
    FVM_GraphicsHandle next;
    FVM_GraphicsHandle foreign;
    FVM_GraphicsHandle extra;
    unsigned char pixels[16];
    const unsigned char expected[16] = {23, 45, 67, 89, 23, 45, 67, 89,
        23, 45, 67, 89, 23, 45, 67, 89};
    FVM_RasterColor color = {23, 45, 67, 89};
    unsigned int i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 128UL;
    config.buffer_limit = 2U;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, color) == FVM_ERROR);
    CHECK(fvm_graphics_device_configure(device, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_configure(device, FVM_GRAPHICS_DEVICE_MAX_DIM + 1U, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, color) == FVM_OK);
    memset(pixels, 255, sizeof(pixels));
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); ++i)
    {
        CHECK(pixels[i] == 0);
    }
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels) - 1) == FVM_INVALID_ARGUMENT);
    CHECK(pixels[0] == 0);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(!memcmp(pixels, expected, sizeof(pixels)));
    CHECK(fvm_graphics_device_configure(device, 8, 8) == FVM_OUT_OF_MEMORY);
    CHECK(info(device, &snapshot) && snapshot.width == 2 && snapshot.height == 2 &&
        snapshot.present_id == 1 && snapshot.used_bytes == 32);
    CHECK(fvm_graphics_buffer_create(device, 96, &buffer) == FVM_OK);
    next = buffer;
    CHECK(fvm_graphics_buffer_create(device, 1, &next) == FVM_OUT_OF_MEMORY);
    CHECK(next.token == buffer.token && next.owner == device);
    CHECK(fvm_graphics_buffer_upload(device, buffer, 95, pixels, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload(device, buffer, 95, pixels, 1) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload(device, buffer, 96, NULL, 0) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(other, 1, &foreign) == FVM_OK);
    CHECK(foreign.token == buffer.token);
    CHECK(fvm_graphics_buffer_dispose(device, foreign) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 1, &next) == FVM_OK);
    CHECK(next.token != buffer.token);
    CHECK(fvm_graphics_buffer_create(device, 1, &extra) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 1, &buffer) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_buffer_dispose(device, buffer) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, extra) == FVM_OK);
    CHECK(fvm_graphics_device_finish(device) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(info(device, &snapshot) && snapshot.lost && !snapshot.width &&
        !snapshot.buffers && !snapshot.used_bytes);
    CHECK(fvm_graphics_buffer_dispose(device, next) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_present(device) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 1, &buffer) == FVM_OK);
    CHECK(buffer.token != next.token);
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDevice CPU RGBA8, ownership, budget and loss: PASS");
    return 1;
}


/* EN: Standalone mock has no CPU provider dependency; use fixed native bytes.
 * RU: Независимый mock без CPU-провайдера; использовать фиксированные байты. */
typedef struct MockDevice
{
    unsigned char bytes[16]; /* One fixed provider buffer / Один буфер. */
    int allocated;           /* Live flag / Флаг жизни. */
    int fail;                /* Inject method failure / Внедрить ошибку. */
    int fail_present;        /* Fail only present / Отказ только present. */
    unsigned int width;      /* Active width / Активная ширина. */
    int creates;             /* Successful publishes / Успешные создания. */
    int releases;            /* Releases / Освобождения. */
    int losses;              /* Explicit losses / Потери. */
    int restores;            /* Successful restores / Восстановления. */
    int finishes;            /* Sync calls / Синхронизации. */
    int disposes;            /* State releases / Удаления state. */
    int order_error;         /* Release ordering error / Ошибка порядка. */
    unsigned int read_calls;  /* Geometry callbacks / Вызовы чтения. */
    unsigned int fail_read_at; /* One-based injected failure / Номер отказа. */
    int pipeline_calls;      /* Accepted pipeline calls / Принятые вызовы. */
    FVM_GraphicsPipelineState pipeline; /* Copied state / Скопированное состояние. */
} MockDevice;


/* EN: Accept only 2x2; injected error leaves the previous width.
 * RU: Принять только 2x2; искусственная ошибка сохраняет ширину. */
static FVM_Result mock_configure(void *state, unsigned int width, unsigned int height)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail || width != 2 || height != 2)
    {
        return FVM_ERROR;
    }
    mock->width = width;
    return FVM_OK;
}


/* EN: Mock color submission is counted by return; no CPU rendering claim.
 * RU: Mock-подача цвета проверяется результатом, без заявления CPU-рендера. */
static FVM_Result mock_clear(void *state, FVM_RasterColor color)
{
    MockDevice *mock = (MockDevice *)state;
    (void)color;
    return mock->fail ? FVM_ERROR : FVM_OK;
}


/* EN: Inject present failure before publication.
 * RU: Внедрить отказ present до публикации. */
static FVM_Result mock_present(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    return mock->fail || mock->fail_present ? FVM_ERROR : FVM_OK;
}


/* EN: Return deterministic mock pixels, only after validating output size.
 * RU: Вернуть фиксированные mock-пиксели после проверки размера. */
static FVM_Result mock_readback(void *state, void *pixels, size_t bytes)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail || bytes != 16)
    {
        return FVM_ERROR;
    }
    memset(pixels, 0xa5, bytes);
    return FVM_OK;
}


/* EN: Create one provider-managed fixed buffer; out remains untouched on failure.
 * RU: Создать один фиксированный буфер; out неизменен при ошибке. */
static FVM_Result mock_buffer_create(void *state, size_t bytes, void **out)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail || mock->allocated || bytes > sizeof(mock->bytes))
    {
        return FVM_ERROR;
    }
    memset(mock->bytes, 0, sizeof(mock->bytes));
    mock->allocated = 1;
    ++mock->creates;
    *out = mock->bytes;
    return FVM_OK;
}


/* EN: Copy caller data synchronously into mock storage; never retain source.
 * RU: Скопировать caller data синхронно в mock без удержания source. */
static FVM_Result mock_buffer_upload(void *state, void *buffer, size_t offset,
    const void *data, size_t bytes)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail || buffer != mock->bytes || !mock->allocated)
    {
        return FVM_ERROR;
    }
    memcpy(mock->bytes + offset, data, bytes);
    return FVM_OK;
}


/* EN: Check exact native resource and release it once.
 * RU: Проверить точный нативный ресурс и удалить один раз. */
static void mock_buffer_dispose(void *state, void *buffer)
{
    MockDevice *mock = (MockDevice *)state;
    if (buffer != mock->bytes || !mock->allocated)
    {
        mock->order_error = 1;
    }
    mock->allocated = 0;
    ++mock->releases;
}


/* EN: Count explicit synchronization; support injected failure.
 * RU: Считать явную синхронизацию; поддержать отказ. */
static FVM_Result mock_finish(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    ++mock->finishes;
    return mock->fail ? FVM_ERROR : FVM_OK;
}


/* EN: Drop surfaces before mock context loss.
 * RU: Удалить поверхности до потери mock-контекста. */
static void mock_drop(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    mock->width = 0;
}


/* EN: Require all provider resources gone before explicit loss.
 * RU: Требовать удаления всех ресурсов до явной потери. */
static void mock_lose(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->allocated || mock->width)
    {
        mock->order_error = 1;
    }
    ++mock->losses;
}


/* EN: Restore only on success; error does not change mock state.
 * RU: Восстановить только при успехе; ошибка не меняет mock. */
static FVM_Result mock_restore(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail)
    {
        return FVM_ERROR;
    }
    ++mock->restores;
    return FVM_OK;
}


/* EN: Test state is a retained stack record; record one ownership release.
 * RU: Состояние теста — живая запись стека; отметить передачу владения. */
static void mock_dispose(void *state)
{
    MockDevice *mock = (MockDevice *)state;
    ++mock->disposes;
}


static const FVM_GraphicsBackend MockBackend = {
    sizeof(FVM_GraphicsBackend), FVM_GRAPHICS_DEVICE_ABI,
    mock_configure, mock_clear, mock_present, mock_readback,
    mock_buffer_create, mock_buffer_upload, mock_buffer_dispose,
    mock_finish, mock_drop, mock_lose, mock_restore, mock_dispose
}; /* EN: Independent test provider. / RU: Независимый тестовый провайдер. */


/* EN: Validate callback order, snapshots, rollback and old-handle rejection.
 * RU: Проверить порядок callback, снимки, откат и отклонение старых токенов. */
static int test_mock(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo snapshot;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle handle;
    MockDevice mock;
    FVM_GraphicsBackend incompatible;
    unsigned char source[4] = {1, 2, 3, 4};
    unsigned char pixels[16];
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    incompatible = MockBackend;
    incompatible.abi = FVM_GRAPHICS_DEVICE_ABI + 1UL;
    CHECK(fvm_graphics_device_create(&config, &incompatible, &mock, &device) == FVM_INVALID_ARGUMENT);
    CHECK(device == NULL && !mock.disposes);
    incompatible = MockBackend;
    incompatible.finish = NULL;
    CHECK(fvm_graphics_device_create(&config, &incompatible, &mock, &device) == FVM_INVALID_ARGUMENT);
    CHECK(device == NULL && !mock.disposes);
    config.struct_size = 0;
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_INVALID_ARGUMENT);
    CHECK(device == NULL && !mock.disposes);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    snapshot.struct_size = 0;
    snapshot.used_bytes = 999;
    CHECK(fvm_graphics_device_info(device, &snapshot) == FVM_INVALID_ARGUMENT && snapshot.used_bytes == 999);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 4, &handle) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload(device, handle, 0, source, sizeof(source)) == FVM_OK);
    source[0] = 99;
    CHECK(mock.bytes[0] == 1 && mock.bytes[3] == 4);
    mock.fail = 1;
    CHECK(fvm_graphics_buffer_upload(device, handle, 0, source, sizeof(source)) == FVM_ERROR);
    CHECK(mock.bytes[0] == 1);
    CHECK(fvm_graphics_device_configure(device, 3, 3) == FVM_ERROR);
    CHECK(fvm_graphics_device_present(device) == FVM_ERROR);
    memset(pixels, 0xff, sizeof(pixels));
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_ERROR && pixels[0] == 0xff);
    CHECK(info(device, &snapshot) && snapshot.width == 2 && !snapshot.present_id &&
        snapshot.used_bytes == 36);
    mock.fail = 0;
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(pixels[0] == 0xa5 && pixels[15] == 0xa5);
    CHECK(fvm_graphics_device_finish(device) == FVM_OK && mock.finishes == 1);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK && mock.releases == 1 && mock.losses == 1);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK && mock.losses == 1);
    mock.fail = 1;
    CHECK(fvm_graphics_device_restore(device) == FVM_ERROR);
    CHECK(info(device, &snapshot) && snapshot.lost);
    mock.fail = 0;
    CHECK(fvm_graphics_device_restore(device) == FVM_OK && mock.restores == 1);
    CHECK(fvm_graphics_buffer_upload(device, handle, 0, source, sizeof(source)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create(device, 4, &handle) == FVM_OK);
    fvm_graphics_device_destroy(device);
    CHECK(mock.creates == 2 && mock.releases == 2 && mock.losses == 2 &&
        mock.disposes == 1 && !mock.order_error);
    puts("GraphicsDevice independent provider rollback and lifecycle: PASS");
    return 1;
}


/* EN: Validate a whole command batch before effects and report a failing
 * provider's successful prefix. Both mock and CPU use the existing handlers.
 * RU: Проверить весь пакет до эффектов и сообщить успешный префикс при
 * отказе провайдера. Mock и CPU используют существующие обработчики. */
static int test_submit(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo snapshot;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle handle;
    FVM_GraphicsCommand commands[3];
    MockDevice mock;
    unsigned char source[4] = {5, 6, 7, 8};
    unsigned char pixel[4];
    FVM_RasterColor color = {9, 10, 11, 12};
    size_t i;
    size_t completed = 999;
    memset(&mock, 0, sizeof(mock));
    memset(commands, 0, sizeof(commands));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 4, &handle) == FVM_OK);
    for (i = 0; i < 3; ++i)
    {
        commands[i].struct_size = sizeof(commands[i]);
    }
    commands[0].kind = FVM_GRAPHICS_COMMAND_UPLOAD;
    commands[0].args.upload.handle = handle;
    commands[0].args.upload.data = source;
    commands[0].args.upload.bytes = sizeof(source);
    commands[1].kind = FVM_GRAPHICS_COMMAND_PRESENT;
    commands[2].kind = (FVM_GraphicsCommandKind)0;
    CHECK(fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_INVALID_ARGUMENT);
    CHECK(completed == 999 && mock.bytes[0] == 0 && !mock.finishes);
    CHECK(info(device, &snapshot) && !snapshot.present_id);
    commands[2].kind = FVM_GRAPHICS_COMMAND_FINISH;
    mock.fail_present = 1;
    CHECK(fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_ERROR);
    CHECK(completed == 1 && mock.bytes[0] == 5 && !mock.finishes);
    CHECK(info(device, &snapshot) && !snapshot.present_id);
    mock.fail_present = 0;
    CHECK(fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_OK);
    CHECK(completed == 3 && mock.finishes == 1 && info(device, &snapshot) && snapshot.present_id == 1);
    source[0] = 99;
    commands[2].kind = FVM_GRAPHICS_COMMAND_UPLOAD;
    commands[2].args.upload = commands[0].args.upload;
    commands[2].args.upload.offset = 4;
    CHECK(fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_INVALID_ARGUMENT);
    CHECK(completed == 3 && mock.bytes[0] == 5 && info(device, &snapshot) && snapshot.present_id == 1);
    CHECK(fvm_graphics_device_submit(device, NULL, 0, &completed) == FVM_OK && !completed);
    fvm_graphics_device_destroy(device);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 1, 1) == FVM_OK);
    commands[0].kind = FVM_GRAPHICS_COMMAND_CLEAR;
    commands[0].args.color = color;
    commands[1].kind = FVM_GRAPHICS_COMMAND_PRESENT;
    commands[2].kind = FVM_GRAPHICS_COMMAND_FINISH;
    CHECK(fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_OK && completed == 3);
    CHECK(fvm_graphics_device_readback(device, pixel, sizeof(pixel)) == FVM_OK);
    CHECK(pixel[0] == 9 && pixel[1] == 10 && pixel[2] == 11 && pixel[3] == 12);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDevice command validation, partial prefix and CPU dispatch: PASS");
    return 1;
}


#include "graphics_device_pipeline_fixture.inc"
#include "graphics_buffer_typed_fixture.inc"
#include "graphics_texture_fixture.inc"
#include "graphics_storage_fixture.inc"
#include "graphics_vertex_fixture.inc"
#include "graphics_sampler_fixture.inc"
#include "graphics_atf_image_provider_fixture.inc"


/* EN: Test both providers; any failure yields nonzero process status.
 * RU: Проверить оба провайдера; при ошибке ненулевой статус процесса. */
int main(void)
{
    return test_cpu() && test_mock() && test_submit() && test_pipeline() && test_typed_buffers() && test_texture_cpu() && test_texture_mock() && test_local_storage() && test_vertices() && test_geometry_provider() && test_sampler_cpu() && test_sampler_provider() && test_atf_image_provider() ? EXIT_SUCCESS : EXIT_FAILURE;
}
