/* Copyright (c) 2026 bhgv
 * EN: Verify common-only storage ownership, shared limits and token isolation.
 * RU: Проверить владение общими ресурсами, общие пределы и изоляцию токенов.
 */


/* EN: Count release of a borrowed test payload without calling the provider.
 * RU: Считать освобождение тестовых данных без вызова провайдера. */
static void release_local(void *payload)
{
    unsigned int *releases = (unsigned int *)payload;
    ++*releases;
}


/* EN: Verify no provider buffer operation can dispatch a common-only token.
 * The fixture owns the stack payload throughout the test, with release
 * notification transferred to the device on successful publication.
 * RU: Проверить, что общий токен не вызывает операций буфера провайдера.
 * Тест владеет данными стека, уведомление об освобождении переходит
 * устройству при успешной публикации. */
static int test_local_storage(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo snapshot;
    FVM_GraphicsHandle local;
    FVM_GraphicsHandle native;
    FVM_GraphicsHandle next;
    FVM_GraphicsBufferInfo buffer;
    FVM_GraphicsTextureInfo texture;
    FVM_GraphicsCommand command;
    DeviceBuffer *entry = NULL;
    unsigned int releases = 0;
    MockDevice mock;
    size_t completed = 123U;
    memset(&mock, 0, sizeof(mock));
    memset(&command, 0, sizeof(command));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.byte_limit = 16UL;
    config.buffer_limit = 2U;
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_device_prepare_storage(device, 17U, &entry) == FVM_OUT_OF_MEMORY);
    CHECK(entry == NULL && !mock.creates);
    CHECK(fvm_graphics_device_prepare_storage(device, 4U, &entry) == FVM_OK);
    CHECK(info(device, &snapshot) && !snapshot.buffers && !snapshot.used_bytes);
    entry->local = &releases;
    entry->local_dispose = release_local;
    fvm_graphics_device_publish_storage(device, entry, 4U, &local);
    CHECK(info(device, &snapshot) && snapshot.buffers == 1U && snapshot.used_bytes == 4UL);
    CHECK(!mock.creates && !releases);
    buffer.struct_size = sizeof(buffer);
    texture.struct_size = sizeof(texture);
    CHECK(fvm_graphics_buffer_info(device, local, &buffer) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_info(device, local, &texture) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload(device, local, 0, NULL, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_upload_elements(device, local, 0, 0, NULL, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, local) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device, local) == FVM_INVALID_ARGUMENT);
    command.struct_size = sizeof(command);
    command.kind = FVM_GRAPHICS_COMMAND_UPLOAD;
    command.args.upload.handle = local;
    CHECK(fvm_graphics_device_submit(device, &command, 1U, &completed) == FVM_INVALID_ARGUMENT);
    CHECK(completed == 123U && !releases && !mock.releases);
    CHECK(fvm_graphics_buffer_create(device, 12U, &native) == FVM_OK);
    CHECK(mock.creates == 1 && info(device, &snapshot) && snapshot.buffers == 2U &&
        snapshot.used_bytes == 16UL);
    CHECK(fvm_graphics_device_prepare_storage(device, 1U, &entry) == FVM_OUT_OF_MEMORY);
    CHECK(entry == fvm_graphics_device_lookup(device, local));
    fvm_graphics_device_release_storage(device, entry);
    CHECK(releases == 1U && !mock.releases && !fvm_graphics_device_lookup(device, local));
    CHECK(info(device, &snapshot) && snapshot.buffers == 1U && snapshot.used_bytes == 12UL);
    CHECK(fvm_graphics_device_prepare_storage(device, 4U, &entry) == FVM_OK);
    entry->local = &releases;
    entry->local_dispose = release_local;
    fvm_graphics_device_publish_storage(device, entry, 4U, &next);
    CHECK(next.token != local.token && next.token != native.token);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(releases == 2U && mock.releases == 1 && mock.losses == 1);
    CHECK(info(device, &snapshot) && snapshot.lost && !snapshot.buffers && !snapshot.used_bytes);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(!fvm_graphics_device_lookup(device, next));
    fvm_graphics_device_destroy(device);
    CHECK(releases == 2U && mock.releases == 1 && mock.disposes == 1 && !mock.order_error);
    puts("GraphicsDevice common storage, budget and token isolation: PASS");
    return 1;
}
