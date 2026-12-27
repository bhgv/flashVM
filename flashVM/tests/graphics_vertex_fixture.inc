/* Copyright (c) 2026 bhgv
 * EN: Typed reads, attribute formats, transactional fetch and independent ABI.
 * RU: Типизированное чтение, форматы, атомарное чтение атрибутов и независимый ABI.
 */


/* EN: CPU reference uses two different strides and exact wire bytes.
 * RU: Эталон CPU использует два различных шага и точные wire-байты. */
static int test_vertices(void)
{
    const unsigned char vertices[] = {
        0, 0, 128, 63, 0, 0, 0, 64, 0, 0, 64, 64, 0, 0, 128, 64,
        0, 51, 153, 255,
        0, 0, 128, 191, 0, 0, 0, 192, 0, 0, 64, 192, 0, 0, 128, 192,
        255, 153, 51, 0
    };
    const unsigned char indices[] = {1, 0, 0, 0, 255, 255};
    const unsigned char replace[] = {0, 0, 0, 63};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle buffer;
    FVM_GraphicsHandle short_buffer;
    FVM_GraphicsHandle index;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle foreign;
    FVM_GraphicsHandle empty = {NULL, 0};
    FVM_GraphicsVertexBinding binding;
    FVM_GraphicsShaderInputs result;
    FVM_GraphicsShaderInputs prior;
    unsigned char wire[20];
    unsigned int slot;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 5, &buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 1, 1, &short_buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &index) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(other, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 5, &foreign) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 8, &raw) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, buffer, 0, 2, vertices, sizeof(vertices)) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, index, 0, 3, indices, sizeof(indices)) == FVM_OK);
    memset(wire, 0x7f, sizeof(wire));
    CHECK(fvm_graphics_buffer_read_elements(device, buffer, 1, 1, wire, sizeof(wire)) == FVM_OK);
    CHECK(memcmp(wire, vertices + 20, sizeof(wire)) == 0);
    CHECK(fvm_graphics_buffer_read_elements(device, index, 1, 2, wire, 4) == FVM_OK);
    CHECK(memcmp(wire, indices + 2, 4) == 0 && wire[4] == vertices[24]);
    CHECK(fvm_graphics_buffer_read_elements(device, short_buffer, 0, 1, wire, 4) == FVM_OK);
    CHECK(!wire[0] && !wire[1] && !wire[2] && !wire[3]);
    CHECK(fvm_graphics_buffer_read_elements(device, index, 3, 0, NULL, 0) == FVM_OK);
    CHECK(fvm_graphics_buffer_read_elements(device, index, 2, 2, wire, 4) == FVM_INVALID_ARGUMENT && !wire[0]);
    CHECK(fvm_graphics_buffer_read_elements(device, index, 0, 1, wire, 3) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_read_elements(device, raw, 0, 0, NULL, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_read_elements(device, foreign, 0, 1, wire, sizeof(wire)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 0, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, buffer, 1, FVM_GRAPHICS_VERTEX_FLOAT_3) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 2, buffer, 2, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 3, buffer, 3, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, 4, FVM_GRAPHICS_VERTEX_BYTES_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 5, short_buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    binding.struct_size = sizeof(binding);
    CHECK(fvm_graphics_vertex_get_binding(device, 4, &binding) == FVM_OK &&
        binding.handle.token == buffer.token && binding.offset == 4 && binding.format == FVM_GRAPHICS_VERTEX_BYTES_4);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, 4, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, 5, FVM_GRAPHICS_VERTEX_BYTES_4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, (unsigned int)-1, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, 0, (FVM_GraphicsVertexFormat)99) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, empty, 1, FVM_GRAPHICS_VERTEX_NONE) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, index, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, raw, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 4, foreign, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_bind(device, 8, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_get_binding(device, 4, &binding) == FVM_OK && binding.offset == 4);
    memset(&result, 0, sizeof(result));
    result.struct_size = sizeof(result);
    result.constants[127][3] = 77.0f;
    result.varyings[7][2] = 88.0f;
    CHECK(fvm_graphics_vertex_read(device, 1, 0x1fU, &result) == FVM_OK);
    CHECK(result.attributes[0][0] == -1.0f && result.attributes[0][3] == -4.0f);
    CHECK(result.attributes[1][0] == -2.0f && result.attributes[1][2] == -4.0f && result.attributes[1][3] == 1.0f);
    CHECK(result.attributes[2][0] == -3.0f && result.attributes[2][1] == -4.0f &&
        result.attributes[2][2] == 0.0f && result.attributes[2][3] == 1.0f);
    CHECK(result.attributes[3][0] == -4.0f && result.attributes[3][1] == 0.0f && result.attributes[3][3] == 1.0f);
    CHECK(result.attributes[4][0] == 1.0f && result.attributes[4][1] == 0.6f &&
        result.attributes[4][2] == 0.2f && result.attributes[4][3] == 0.0f);
    CHECK(result.attributes[5][0] == 0.0f && result.attributes[5][3] == 1.0f);
    CHECK(result.constants[127][3] == 77.0f && result.varyings[7][2] == 88.0f);
    prior = result;
    CHECK(fvm_graphics_vertex_read(device, 1, 0x3fU, &result) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_vertex_read(device, 0, 0x80U, &result) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_vertex_read(device, 0, 0x100U, &result) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(result.attributes, prior.attributes, sizeof(result.attributes)) == 0);
    CHECK(fvm_graphics_buffer_upload(device, buffer, 20, replace, sizeof(replace)) == FVM_OK);
    CHECK(fvm_graphics_vertex_read(device, 1, 1U, &result) == FVM_OK && result.attributes[0][0] == 0.5f);
    CHECK(fvm_graphics_vertex_bind(device, 3, empty, 0, FVM_GRAPHICS_VERTEX_NONE) == FVM_OK);
    CHECK(fvm_graphics_vertex_get_binding(device, 3, &binding) == FVM_NOT_FOUND && binding.offset == 4);
    CHECK(fvm_graphics_device_configure(device, 1, 1) == FVM_OK);
    CHECK(fvm_graphics_vertex_get_binding(device, 4, &binding) == FVM_OK);
    CHECK(fvm_graphics_buffer_dispose(device, buffer) == FVM_OK);
    for (slot = 0; slot < 5; ++slot)
    {
        CHECK(fvm_graphics_vertex_get_binding(device, slot, &binding) == FVM_NOT_FOUND);
    }
    CHECK(fvm_graphics_vertex_get_binding(device, 5, &binding) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 4, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_vertex_read(device, 0, 0, &result) == FVM_ERROR);
    CHECK(fvm_graphics_vertex_get_binding(device, 5, &binding) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_vertex_get_binding(device, 5, &binding) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_vertex_read(device, (size_t)-1, 0, &result) == FVM_OK);
    for (slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        CHECK(result.attributes[slot][0] == 0.0f && result.attributes[slot][3] == 1.0f);
    }
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsDevice typed wire reads and vertex bindings, formats, loss: PASS");
    return 1;
}


/* EN: Read only an admitted mock span; inject failure before copying.
 * RU: Читать только допустимый mock-диапазон; отказ до копирования. */
static FVM_Result mock_vertex_read(void *state, const void *buffer, size_t offset,
    void *dst, size_t bytes)
{
    MockDevice *mock = (MockDevice *)state;
    ++mock->read_calls;
    if (!mock->allocated || buffer != mock->bytes || offset > sizeof(mock->bytes) ||
        bytes > sizeof(mock->bytes) - offset || mock->read_calls == mock->fail_read_at)
    {
        return FVM_ERROR;
    }
    memcpy(dst, mock->bytes + offset, bytes);
    return FVM_OK;
}


/* EN: Exercise missing extension, exact admission and all-or-nothing fetch.
 * RU: Проверить отсутствие расширения, точный допуск и атомарность чтения. */
static int test_geometry_provider(void)
{
    FVM_GraphicsGeometryBackend geometry = {
        sizeof(FVM_GraphicsGeometryBackend), FVM_GRAPHICS_GEOMETRY_ABI, mock_vertex_read
    };
    FVM_GraphicsDeviceConfig config;
    MockDevice mock;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle buffer;
    FVM_GraphicsShaderInputs value;
    FVM_GraphicsShaderInputs prior;
    unsigned char bytes[8] = {0, 0, 128, 63, 255, 0, 0, 255};
    unsigned char read[8];
    memset(&mock, 0, sizeof(mock));
    memset(&value, 0, sizeof(value));
    value.struct_size = sizeof(value);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 1, 2, &buffer) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    CHECK(fvm_graphics_vertex_read(device, 0, 1U, &value) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_buffer_read_elements(device, buffer, 0, 1, read, sizeof(read)) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_buffer_read_elements(device, buffer, 1, 0, NULL, 0) == FVM_OK);
    fvm_graphics_device_destroy(device);
    device = NULL;
    geometry.abi++;
    CHECK(fvm_graphics_device_create_with_geometry(&config, &MockBackend, NULL, &geometry, &mock, &device) == FVM_INVALID_ARGUMENT);
    CHECK(!device && mock.disposes == 1);
    geometry.abi--;
    CHECK(fvm_graphics_device_create_with_geometry(&config, &MockBackend, NULL, &geometry, &mock, &device) == FVM_OK);
    geometry.buffer_read = NULL;
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 1, 2, &buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, buffer, 0, 1, bytes, sizeof(bytes)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, buffer, 1, FVM_GRAPHICS_VERTEX_BYTES_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_read(device, 0, 7U, &value) == FVM_NOT_FOUND && !mock.read_calls);
    CHECK(fvm_graphics_vertex_read(device, 1, 3U, &value) == FVM_INVALID_ARGUMENT && !mock.read_calls);
    prior = value;
    mock.fail_read_at = 2;
    CHECK(fvm_graphics_vertex_read(device, 0, 3U, &value) == FVM_ERROR && mock.read_calls == 2);
    CHECK(memcmp(value.attributes, prior.attributes, sizeof(value.attributes)) == 0);
    CHECK(fvm_graphics_vertex_read(device, 0, 3U, &value) == FVM_OK && mock.read_calls == 4);
    CHECK(value.attributes[0][0] == 1.0f && value.attributes[1][0] == 1.0f && value.attributes[1][3] == 1.0f);
    memset(read, 0x5a, sizeof(read));
    mock.fail_read_at = 5;
    CHECK(fvm_graphics_buffer_read_elements(device, buffer, 0, 1, read, sizeof(read)) == FVM_ERROR && read[0] == 0x5a);
    CHECK(fvm_graphics_buffer_read_elements(device, buffer, 0, 1, read, sizeof(read)) == FVM_OK);
    CHECK(memcmp(read, bytes, sizeof(read)) == 0);
    fvm_graphics_device_destroy(device);
    CHECK(mock.disposes == 2 && !mock.order_error);
    puts("GraphicsDevice geometry extension, preflight and callback rollback: PASS");
    return 1;
}
