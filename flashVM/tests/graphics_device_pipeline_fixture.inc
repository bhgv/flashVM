/* Copyright (c) 2026 bhgv
 * EN: Pipeline-state regressions sharing the independent mock fixture.
 * RU: Регрессии состояния pipeline с общим независимым mock.
 */


/* EN: Independent provider copies admitted state, rejects injected errors.
 * RU: Независимый провайдер копирует принятое состояние, отклоняет отказы. */
static FVM_Result mock_pipeline(void *state, const FVM_GraphicsPipelineState *pipeline)
{
    MockDevice *mock = (MockDevice *)state;
    if (mock->fail)
    {
        return FVM_ERROR;
    }
    mock->pipeline = *pipeline;
    ++mock->pipeline_calls;
    return FVM_OK;
}


static const FVM_GraphicsPipelineBackend MockPipeline = {
    sizeof(FVM_GraphicsPipelineBackend), FVM_GRAPHICS_PIPELINE_ABI, mock_pipeline
}; /* EN: Independent state extension. / RU: Независимое расширение состояния. */


/* EN: Validate state admission, provider rollback, old ABI and context changes.
 * RU: Проверить допуск состояния, откат провайдера, старое ABI и смену контекста. */
static int test_pipeline(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsPipelineBackend incompatible;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsPipelineState snapshot;
    MockDevice mock;
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK);
    snapshot.struct_size = sizeof(snapshot);
    CHECK(state.color_mask == FVM_GRAPHICS_WRITE_ALL && state.viewport.width == 2 &&
        state.compare == FVM_GRAPHICS_COMPARE_ALWAYS);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_ERROR);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    state.viewport.width = 3;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK && snapshot.viewport.width == 2);
    state.viewport.width = 2;
    state.depth_test = 1;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK && !snapshot.depth_test);
    state.depth_test = 0;
    state.scissor_enabled = 1;
    state.scissor.width = 1;
    state.scissor.height = 1;
    state.blend = FVM_GRAPHICS_BLEND_SOURCE_OVER;
    state.color_mask = FVM_GRAPHICS_WRITE_RED;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK &&
        snapshot.scissor.width == 1 && snapshot.color_mask == FVM_GRAPHICS_WRITE_RED);
    CHECK(fvm_graphics_device_configure(device, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_NOT_FOUND);
    fvm_graphics_device_destroy(device);
    device = NULL;
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_UNSUPPORTED);
    fvm_graphics_device_destroy(device);
    memset(&mock, 0, sizeof(mock));
    device = NULL;
    incompatible = MockPipeline;
    incompatible.abi += 1;
    CHECK(fvm_graphics_device_create_with_pipeline(&config, &MockBackend, &incompatible, &mock, &device) ==
        FVM_INVALID_ARGUMENT && device == NULL && !mock.disposes);
    CHECK(fvm_graphics_device_create_with_pipeline(&config, &MockBackend, &MockPipeline, &mock, &device) ==
        FVM_OK);
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK && mock.pipeline_calls == 1);
    CHECK(fvm_graphics_device_set_blend_factors(device, FVM_GRAPHICS_FACTOR_ONE,
        FVM_GRAPHICS_FACTOR_ONE) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK &&
        snapshot.blend == FVM_GRAPHICS_BLEND_SOURCE_OVER && mock.pipeline_calls == 1);
    state.cull = FVM_GRAPHICS_CULL_BACK;
    CHECK(mock.pipeline.cull == FVM_GRAPHICS_CULL_NONE);
    mock.fail = 1;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_ERROR);
    CHECK(fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK &&
        snapshot.cull == FVM_GRAPHICS_CULL_NONE);
    CHECK(mock.pipeline_calls == 1);
    CHECK(fvm_graphics_device_set_culling(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK) == FVM_ERROR);
    CHECK(fvm_graphics_device_set_color_mask(device, FVM_GRAPHICS_WRITE_ALL) == FVM_ERROR);
    CHECK(fvm_graphics_device_set_scissor_rect(device, 1, -3, -3, 1, 1) == FVM_ERROR);
    CHECK(mock.pipeline_calls == 1 && fvm_graphics_device_get_pipeline(device, &snapshot) == FVM_OK &&
        snapshot.cull == FVM_GRAPHICS_CULL_NONE && snapshot.color_mask == FVM_GRAPHICS_WRITE_RED);
    mock.fail = 0;
    state.scissor.width = 999;
    state.scissor_enabled = 0;
    CHECK(fvm_graphics_device_set_pipeline(device, &state) == FVM_OK);
    CHECK(mock.pipeline.scissor.width == state.viewport.width && mock.pipeline_calls == 2);
    fvm_graphics_device_destroy(device);
    CHECK(mock.disposes == 1 && !mock.order_error);
    puts("GraphicsDevice pipeline extension, rollback and old ABI: PASS");
    return 1;
}
