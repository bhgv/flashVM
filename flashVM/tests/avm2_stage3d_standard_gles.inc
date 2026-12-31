/* Copyright (c) 2026 bhgv
 * [GC:] EN: Guest Standard diagnostic GLES admission and RGBA8 MRT.
 * RU: Допуск диагностического GLES и RGBA8 MRT гостевого Standard.
 */


/* EN: Read exact colors from the retained guest textures after a draw.
 * RU: Прочитать точные цвета удерживаемых гостевых текстур после рисования. */
bool gles_colors(FVM_GraphicsDevice *device, FVM_GraphicsHandle *tokens)
{
    const unsigned char expected[2][4] = {{255, 0, 0, 255}, {0, 255, 0, 255}};
    unsigned char pixels[16];
    for (unsigned int slot = 0; slot < 2; ++slot)
    {
        CHECK(fvm_graphics_texture_read(device, tokens[slot], 0, 0, pixels, sizeof(pixels)) == FVM_OK);
        for (size_t offset = 0; offset < sizeof(pixels); offset += 4)
        {
            CHECK(!std::memcmp(pixels + offset, expected[slot], 4));
        }
    }
    return true;
}


/* [GC:] EN: Request both sparse output attachments and the AGAL2 program
 * through guest closures. Compare GLES and CPU on the same live device.
 * RU: Запросить разреженные цели и AGAL2 через гостевые замыкания.
 * Сопоставить GLES и CPU на одном живом устройстве. */
bool diagnostic_draw(FVM_Object *modern, FVM_Object *old, FVM_Object *handle)
{
    FVM_Context *context = handle->owner;
    FVM_GraphicsDevice *device = context3d_live(*handle);
    const bool gles = device->renderer.gles != 0;
    FVM_Value args[6], out, program, vertex, fragment;
    fvm_detail::vector<FVM_Value> textures(2);
    FVM_ValueVectorRootScope roots(context, textures);
    FVM_GraphicsHandle tokens[2];
    args[0] = object(handle);
    args[1] = args[2] = number(2);
    args[3] = number(0);
    fvm_value_boolean(&args[4], false);
    CHECK(call(modern, Configure, 5, args, out) == FVM_OK);
    for (unsigned int i = 0; i < 2; ++i)
    {
        args[0] = object(handle);
        args[1] = args[2] = number(2);
        fvm_value_string(&args[3], "bgra");
        fvm_value_boolean(&args[4], true);
        CHECK(call(modern, Texture, 5, args, textures[i]) == FVM_OK);
        args[1] = number(0);
        args[2] = textures[i];
        CHECK(call(modern, Attach, 3, args, out) == FVM_OK);
        CHECK(fvm_graphics_texture_get_bound2(device, 0, &tokens[i]) == FVM_OK);
        args[2] = object(0);
        CHECK(call(modern, Attach, 3, args, out) == FVM_OK);
        args[1] = textures[i];
        fvm_value_boolean(&args[2], false);
        args[3] = args[4] = number(0);
        args[5] = number(i ? 3 : 0);
        CHECK(call(modern, Output, 6, args, out) == FVM_OK);
    }
    CHECK(call(modern, Create, 1, args, program) == FVM_OK);
    FVM_ObjectRootScope shader_root(context, program.object);
    CHECK(new_byte_array(context, 0, vertex) == FVM_OK);
    FVM_ObjectRootScope vertex_root(context, vertex.object);
    CHECK(new_byte_array(context, 0, fragment) == FVM_OK);
    FVM_ObjectRootScope fragment_root(context, fragment.object);
    Movie v, f;
    begin(&v, 0);
    begin(&f, 1);
    v.data[1] = f.data[1] = 2;
    const Operand va0 = {AGAL_ATTRIBUTE, 0, IDENTITY};
    const Operand red = {AGAL_CONSTANT, 0, IDENTITY};
    const Operand green = {AGAL_CONSTANT, 1, IDENTITY};
    const Operand unused = {0, 0, 0};
    emit(&v, AGAL_MOV, AGAL_OUTPUT, 0, 15, va0, unused);
    emit(&f, AGAL_MOV, AGAL_OUTPUT, 0, 15, red, unused);
    emit(&f, AGAL_MOV, AGAL_OUTPUT, 3, 15, green, unused);
    CHECK(set_wire(context, vertex, v) && set_wire(context, fragment, f));
    args[0] = program;
    args[1] = vertex;
    args[2] = fragment;
    CHECK(call(modern, Upload, 3, args, out) == FVM_OK);
    args[0] = object(handle);
    args[1] = program;
    CHECK(call(modern, Bind, 2, args, out) == FVM_OK);
    FVM_Value vec;
    CHECK(new_vector(context, VectorNumberType, 8, false, vec) == FVM_OK);
    FVM_ObjectRootScope values(context, vec.object);
    const double constant[8] = {1, 0, 0, 1, 0, 1, 0, 1};
    for (size_t i = 0; i < 8; ++i)
    {
        vector_value(context, vec)->elements.set(i, number(constant[i]));
    }
    fvm_value_string(&args[1], "fragment");
    args[2] = number(0);
    args[3] = vec;
    CHECK(call(modern, Constants, 4, args, out) == FVM_OK);
    args[1] = args[2] = args[3] = number(0);
    args[4] = number(1);
    CHECK(call(modern, Clear, 5, args, out) == FVM_OK);
    const unsigned long old_gpu = device->renderer.gles_draws;
    const unsigned long old_cpu = device->renderer.cpu_draws;
    CHECK(triangle(modern, old, handle) && gles_colors(device, tokens));
    CHECK(device->renderer.gles_draws == old_gpu + (gles ? 1 : 0));
    CHECK(device->renderer.cpu_draws == old_cpu + (gles ? 0 : 1));
    CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_GLES3) == FVM_UNSUPPORTED);
    CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(gles_colors(device, tokens));
    CHECK(call(modern, Clear, 5, args, out) == FVM_OK);
    CHECK(triangle(modern, old, handle) && gles_colors(device, tokens));
    CHECK(device->renderer.cpu_draws == old_cpu + (gles ? 1 : 2));
    CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_ALLOW_SOFTWARE_GL) == FVM_OK);
    CHECK(context3d_live(*handle) == device && gles_colors(device, tokens));
    CHECK(call(modern, Back, 1, args, out) == FVM_OK);
    /* Restore constants for the independent mixed-target fixture. /
     * Восстановить константы для независимой проверки смешанных целей. */
    for (size_t i = 0; i < 8; ++i)
    {
        vector_value(context, vec)->elements.set(i, number(0));
    }
    fvm_value_string(&args[1], "fragment");
    args[2] = number(0);
    args[3] = vec;
    CHECK(call(modern, Constants, 4, args, out) == FVM_OK);
    return true;
}


/* [GC:] EN: Capture the diagnostic policy in the guest AUTO request, even
 * after host default change. Verify explicit software wins, loss recreation,
 * and mixed half targets use CPU. No driver is required for CPU-only builds.
 * RU: Запомнить режим диагностики с AUTO гостя даже после смены настройки
 * хоста. Проверить явный software, пересоздание и fallback half-целей. */
bool diagnostic_standard(FVM_Object *modern, FVM_Object *old, FVM_Object *plane)
{
    FVM_Context *context = plane->owner;
    FVM_Value args[3], out;
    args[0] = object(plane);
    fvm_value_string(&args[1], "auto");
    fvm_value_string(&args[2], "standard");
    CHECK(fvm_stage3d_set_renderer(context, FVM_STAGE3D_ALLOW_SOFTWARE_GL) == FVM_OK);
    CHECK(call(modern, Request, 3, args, out) == FVM_OK);
    CHECK(fvm_stage3d_set_renderer(context, FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *handle = load_object(plane, PlaneContext);
    CHECK(handle);
    FVM_ObjectRootScope retained(context, handle);
    FVM_GraphicsDevice *device = context3d_live(*handle);
    CHECK(device && device->renderer.policy == FVM_STAGE3D_ALLOW_SOFTWARE_GL);
    CHECK(diagnostic_draw(modern, old, handle));
    const unsigned long old_cpu = device->renderer.cpu_draws;
    const unsigned long old_gpu = device->renderer.gles_draws;
    CHECK(multiple_targets(modern, old, handle, 1));
    CHECK(device->renderer.cpu_draws > old_cpu && device->renderer.gles_draws == old_gpu);
    std::printf("Standard diagnostic: %s (%lu GLES, %lu CPU)\n",
        device->renderer.renderer, device->renderer.gles_draws, device->renderer.cpu_draws);
    CHECK(fvm_stage3d_lose(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(!context3d_live(*handle));
    handle = load_object(plane, PlaneContext);
    CHECK(handle && context3d_live(*handle)->renderer.policy == FVM_STAGE3D_ALLOW_SOFTWARE_GL);
    CHECK(fvm_stage3d_set_renderer(context, FVM_STAGE3D_ALLOW_SOFTWARE_GL) == FVM_OK);
    fvm_value_string(&args[1], "software");
    CHECK(call(modern, Request, 3, args, out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    handle = load_object(plane, PlaneContext);
    CHECK(handle && context3d_live(*handle)->renderer.policy == FVM_STAGE3D_CPU &&
        !context3d_live(*handle)->renderer.gles);
    return true;
}
