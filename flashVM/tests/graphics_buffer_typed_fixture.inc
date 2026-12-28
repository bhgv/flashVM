/* Copyright (c) 2026 bhgv
 * EN: Verify typed layouts and exact byte copies using existing CPU and mock.
 * RU: Проверить типизированную разметку и точные копии байтов на CPU и mock.
 */


/* EN: Test typed vertex/index storage, range checks, rollback and lost tokens.
 * RU: Испытать хранилища вершин/индексов, диапазоны, откат и потерянные токены. */
static int test_typed_buffers(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsBufferInfo layout;
    FVM_GraphicsBufferUsage usage;
    FVM_GraphicsDeviceInfo state;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle vertex;
    FVM_GraphicsHandle index;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle unchanged;
    MockDevice mock;
    unsigned char coordinates[8] = {0, 0, 128, 63, 0, 0, 0, 192};
    const unsigned char expected[8] = {0, 0, 128, 63, 0, 0, 0, 192};
    unsigned char indices[4] = {1, 0, 255, 255};
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 64UL;
    config.buffer_limit = 4;
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 2, &vertex) == FVM_OK);
    layout.struct_size = sizeof(layout);
    CHECK(fvm_graphics_buffer_info(device, vertex, &layout) == FVM_OK &&
        layout.kind == FVM_GRAPHICS_BUFFER_VERTEX_F32 && layout.elements == 2 &&
        layout.components == 2 && layout.stride == 8 && layout.bytes == 16);
    CHECK(fvm_graphics_buffer_usage(device, vertex, &usage) == FVM_OK &&
        usage == FVM_GRAPHICS_BUFFER_STATIC_DRAW);
    CHECK(fvm_graphics_buffer_usage(other, vertex, &usage) == FVM_INVALID_ARGUMENT &&
        usage == FVM_GRAPHICS_BUFFER_STATIC_DRAW);
    unchanged = vertex;
    CHECK(fvm_graphics_buffer_create_typed_usage(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 2,
        (FVM_GraphicsBufferUsage)2, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 0, 2, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 65, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 2, 2, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, (size_t)-1, 64, &unchanged) == FVM_INVALID_ARGUMENT);
    CHECK(unchanged.owner == vertex.owner && unchanged.token == vertex.token && mock.creates == 1);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, 1, 1, coordinates, sizeof(coordinates)) == FVM_OK);
    memset(coordinates, 0x55, sizeof(coordinates));
    CHECK(!memcmp(mock.bytes + 8, expected, sizeof(expected)));
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, 2, 0, NULL, 0) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, 1, 2, coordinates, sizeof(coordinates)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, 1, 1, coordinates, sizeof(coordinates) - 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, (size_t)-1, 1, coordinates, sizeof(coordinates)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload_elements(other, vertex, 0, 1, coordinates, sizeof(coordinates)) == FVM_INVALID_ARGUMENT);
    mock.fail = 1;
    CHECK(fvm_graphics_buffer_upload_elements(device, vertex, 1, 1, coordinates, sizeof(coordinates)) == FVM_ERROR);
    CHECK(!memcmp(mock.bytes + 8, expected, sizeof(expected)));
    mock.fail = 0;
    CHECK(fvm_graphics_buffer_dispose(device, vertex) == FVM_OK);
    CHECK(fvm_graphics_buffer_info(device, vertex, &layout) == FVM_INVALID_ARGUMENT && layout.bytes == 16);
    CHECK(fvm_graphics_buffer_usage(device, vertex, &usage) == FVM_INVALID_ARGUMENT);
    mock.fail = 1;
    CHECK(fvm_graphics_buffer_create_typed_usage(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 4, 1,
        FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW, &unchanged) == FVM_ERROR && unchanged.token == vertex.token);
    mock.fail = 0;
    CHECK(fvm_graphics_buffer_create_typed_usage(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 4, 1,
        FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW, &index) == FVM_OK);
    CHECK(fvm_graphics_buffer_usage(device, index, &usage) == FVM_OK && usage == FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW);
    CHECK(index.token != vertex.token);
    CHECK(fvm_graphics_buffer_info(device, index, &layout) == FVM_OK &&
        layout.kind == FVM_GRAPHICS_BUFFER_INDEX_U16 && layout.elements == 4 &&
        layout.components == 1 && layout.stride == 2 && layout.bytes == 8);
    CHECK(fvm_graphics_buffer_upload_elements(device, index, 1, 2, indices, sizeof(indices)) == FVM_OK &&
        !memcmp(mock.bytes + 2, indices, sizeof(indices)));
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_buffer_info(device, index, &layout) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_usage(device, index, &usage) == FVM_INVALID_ARGUMENT && usage == FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 8, &raw) == FVM_OK);
    CHECK(fvm_graphics_buffer_info(device, raw, &layout) == FVM_OK && layout.kind == FVM_GRAPHICS_BUFFER_RAW &&
        !layout.elements && !layout.components && !layout.stride && layout.bytes == 8);
    CHECK(fvm_graphics_buffer_usage(device, raw, &usage) == FVM_INVALID_ARGUMENT && usage == FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW);
    CHECK(fvm_graphics_buffer_upload_elements(device, raw, 0, 1, indices, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload(device, raw, 0, indices, 2) == FVM_OK);
    fvm_graphics_device_destroy(device);
    CHECK(mock.releases == 3 && mock.disposes == 1 && !mock.order_error);
    CHECK(fvm_graphics_buffer_create_typed_usage(other, FVM_GRAPHICS_BUFFER_VERTEX_F32, 4, 4,
        FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW, &vertex) == FVM_OK);
    CHECK(info(other, &state) && state.used_bytes == 64 && state.buffers == 1);
    unchanged = vertex;
    CHECK(fvm_graphics_buffer_create_typed_usage(other, FVM_GRAPHICS_BUFFER_INDEX_U16, 1, 1,
        FVM_GRAPHICS_BUFFER_STATIC_DRAW, &unchanged) == FVM_OUT_OF_MEMORY);
    CHECK(unchanged.owner == vertex.owner && unchanged.token == vertex.token);
    CHECK(fvm_graphics_buffer_dispose(other, vertex) == FVM_OK);
    CHECK(info(other, &state) && !state.used_bytes && !state.buffers);
    fvm_graphics_device_destroy(other);
    puts("GraphicsDevice R14 typed geometry buffers, snapshots and bounds: PASS");
    return 1;
}
