/* Copyright (c) 2026 bhgv
 * EN: Independent vertex relative addressing and matrix row oracles.
 * RU: Независимые эталоны косвенной адресации и строк матриц.
 */


/* EN: Validate signed offset, index truncation, swizzle, sparse vertex inputs,
 * matrix rows, malformed encodings and transactional failure.
 * RU: Проверить смещение со знаком, округление, swizzle, атрибуты, строки
 * матриц, ошибочные кодировки и транзакционный отказ. */
static int indirect_constants(void)
{
    static const Operand reversed = {AGAL_CONSTANT, 0, REVERSE}; /* Swizzle / Перестановка. */
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle buffer;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    FVM_GraphicsShaderOutputs saved;
    Movie vertex;
    Movie fragment;
    Movie bad;
    unsigned int row;
    const float indices[] = {5.75f}; /* Bound va7.x / Связанный va7.x. */
    const float values[] = {10, 20, 30, 40}; /* vc3 / Константа. */
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    inputs_init(&in, &out);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, reversed, UNUSED);
    relative(&vertex, 0, AGAL_ATTRIBUTE, 7, 0, -2);
    memcpy(in.constants[3], values, sizeof(values));
    in.attributes[7][0] = 5.75f;
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 40 && out.output[1] == 30 && out.output[2] == 20 && out.output[3] == 10);
    saved = out;
    in.attributes[7][0] = 1.99f;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out, &saved, sizeof(out)));
    in.attributes[7][0] = 130.0f;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out, &saved, sizeof(out)));
    in.attributes[7][0] = FLT_MAX;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out, &saved, sizeof(out)));
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 14] = 4;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 15] = 0x81;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 8] = 8;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 13] = AGAL_TEMP;
    bad.data[AGAL_HEADER_BYTES + 8] = 0;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 13] = AGAL_CONSTANT;
    CHECK(upload(device, program, &bad, &fragment) == FVM_UNSUPPORTED);
    bad = fragment;
    relative(&bad, 0, AGAL_ATTRIBUTE, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &bad) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 0, &out) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 1, 1, &buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, buffer, 0, 1, indices, sizeof(indices)) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 3, 1, values, 4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 7, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_1) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 0, &out) == FVM_OK);
    CHECK(!memcmp(out.output, saved.output, sizeof(out.output)));
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_TEMP, 0, 1, VA0, UNUSED);
    emit(&vertex, AGAL_M44, AGAL_OUTPUT, 0, AGAL_ALL, VA0, VC0);
    relative(&vertex, 1, AGAL_TEMP, 0, 0, 2);
    for (row = 0; row < 4U; ++row)
    {
        memset(in.constants[123 + row], 0, sizeof(in.constants[123 + row]));
        in.constants[123 + row][row] = (float)(row + 1U);
        in.attributes[0][row] = (float)(row + 1U);
    }
    in.attributes[0][0] = 121.5f;
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 121.5f && out.output[1] == 4 && out.output[2] == 9 && out.output[3] == 16);
    saved = out;
    in.attributes[0][0] = 123;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out, &saved, sizeof(out)));
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    relative(&vertex, 0, AGAL_ATTRIBUTE, 0, 1, 2);
    in.attributes[0][1] = -2.9f;
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(!memcmp(out.output, in.constants[0], sizeof(out.output)));
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram AGAL1 relative vc: validation, signed addressing, matrix bounds and rollback: PASS");
    return 1;
}
