/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise Perlin offsets, optional inputs and scratch limits.
 * RU: Проверить сдвиги октав, необязательные аргументы и лимиты памяти.
 */


/* [GC:] EN: Compare against the script fixture and translate all octaves
 * by a pixel. A bad array entry must leave the previous result intact.
 * RU: Сравнить с эталоном скрипта и сдвинуть все октавы на пиксель.
 * Неверный элемент массива не должен изменить прежний результат. */
bool perlin_images(FREObject original)
{
    const uint8_t *method = key("perlinNoise");
    FREObject copy = 0, out = original, exception = original, args[10] = {};
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, &copy, 0) == FRE_OK);
    CHECK(FRENewObjectFromDouble(3, args) == FRE_OK);
    CHECK(FRENewObjectFromDouble(5, args + 1) == FRE_OK);
    CHECK(FRENewObjectFromUint32(17, args + 2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1, args + 3) == FRE_OK);
    CHECK(FRENewObjectFromBool(0, args + 4) == FRE_OK);
    args[5] = args[4];
    CHECK(FRECallObjectMethod(copy, method, 5, args, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy, method, 10, args, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy, method, 6, args, &out, &exception) == FRE_INVALID_ARGUMENT);
    args[2] = args[0];
    args[6] = args[4];
    CHECK(FRECallObjectMethod(copy, method, 7, args, &out, &exception) == FRE_TYPE_MISMATCH);
    CHECK(out == original && exception == original);
    CHECK(FRECallObjectMethod(copy, method, 6, args, &out, &exception) == FRE_OK);
    CHECK(!out && exception == original);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff000000U && view.bits32[1] == 0xff126443U && view.bits32[2] == 0xff144d57U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromUint32(7, args + 6) == FRE_OK);
    args[7] = args[4];
    CHECK(FRENewObject(key("Array"), 0, 0, args + 8, 0) == FRE_OK);
    FREObject xy[2] = {args[3], 0}, point = 0;
    CHECK(FRENewObjectFromInt32(0, xy + 1) == FRE_OK);
    CHECK(FRENewObject(key("Point"), 2, xy, &point, 0) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[8], 3, args[1]) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 9, args, 0, 0) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[8], 2, args[1]) == FRE_OK);
    out = original;
    CHECK(FRECallObjectMethod(copy, method, 9, args, &out, 0) == FRE_TYPE_MISMATCH && out == original);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[1] == 0xff126443U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    for (unsigned i = 0; i < 3; ++i)
    {
        CHECK(FRESetArrayElementAt(args[8], i, point) == FRE_OK);
    }
    CHECK(FRECallObjectMethod(copy, method, 9, args, &out, 0) == FRE_OK && !out);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff126443U && view.bits32[1] == 0xff144d57U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromBool(1, args + 7) == FRE_OK);
    args[5] = args[7];
    args[8] = 0;
    CHECK(FRECallObjectMethod(copy, method, 9, args, 0, 0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff7f7f7fU);
    CHECK((view.bits32[1] & 0x00ffffffU) == (view.bits32[1] & 255U) * 0x010101U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    return true;
}


/* [GC:] EN: A void result clears the sentinel only after successful replacement.
 * RU: Метод void обнуляет контрольный токен только после успешной записи. */
FREObject try_perlin(FREContext, void *expected, uint32_t argc, FREObject argv[])
{
    FREObject out = argv[0];
    const FREResult result = FRECallObjectMethod(argv[0], key("perlinNoise"), argc - 1, argv + 1, &out, 0);
    probe.valid = result == *static_cast<FREResult *>(expected) && (result == FRE_OK ? !out : out == argv[0]);
    return argv[0];
}


/* [GC:] EN: Three RGB gradients and three octaves cost ten steps with
 * each pixel. Stage the gradient planes and permutation alongside RGBA.
 * RU: Три градиента и три октавы требуют десяти шагов на пиксель.
 * Учитывать плоскости градиентов и перестановку вместе с RGBA. */
bool perlin_budget(FVM_Context *owner)
{
    FVM_Value args[7], out;
    CHECK(image(owner, true, args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner, args[0].object);
    fvm_value_number(args + 1, 3);
    fvm_value_number(args + 2, 5);
    fvm_value_number(args + 3, 3);
    fvm_value_number(args + 4, 1);
    fvm_value_boolean(args + 5, 0);
    fvm_value_boolean(args + 6, 0);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[0].object);
    CHECK(bitmap && fvm_bitmap_lock_picture(*args[0].object, true) == FVM_OK);
    const unsigned long total = 7U * (sizeof(FREObject) + sizeof(FVM_Value)) +
        256U * sizeof(unsigned) + 2048U * sizeof(double) + Width * Height * 4U;
    const unsigned long memory = owner->runtime->config.memory_limit_bytes;
    const unsigned long steps = owner->runtime->config.instruction_limit;
    FREResult expected[] = {FRE_INSUFFICIENT_MEMORY, FRE_ILLEGAL_STATE, FRE_OK};
    for (unsigned i = 0; i < 3; ++i)
    {
        probe.valid = false;
        owner->runtime->config.memory_limit_bytes = total - (i == 0);
        owner->runtime->config.instruction_limit = Width * Height * 10U - (i == 1);
        const FVM_Result rc = fvm_fre_invoke(owner, &probe, try_perlin, expected + i, 7, args, &out);
        owner->runtime->config.memory_limit_bytes = memory;
        owner->runtime->config.instruction_limit = steps;
        CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
        CHECK(pixel(*bitmap, 1) == (i == 2 ? 0xff126443U : Original));
        CHECK(pixel(*fvm_bitmap_paint_source(args[0].object), 1) == Original);
    }
    CHECK(fvm_bitmap_lock_picture(*args[0].object, false) == FVM_OK);
    return true;
}
