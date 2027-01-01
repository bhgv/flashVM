/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify straight ARGB and atomic rejection of native noise.
 * RU: Проверить прямой ARGB и атомарный отказ нативного генератора шума.
 */


/* [GC:] EN: Use a clone so the guest can still check its original pixels.
 * RU: Работать с копией, оставляя исходные пиксели для проверки гостем. */
bool noises(FREObject original)
{
    const uint8_t *method = key("noise");
    FREObject copy = 0, out = original, exception = original, args[6] = {};
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, &copy, 0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1, args) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 0, 0, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy, method, 6, args, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(2.5, args + 1) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 2, args, &out, &exception) == FRE_TYPE_MISMATCH);
    CHECK(out == original && exception == original);
    CHECK(FRECallObjectMethod(copy, method, 1, args, &out, &exception) == FRE_OK);
    CHECK(!out && exception == original);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == 0xffa7f1d9U && view.bits32[1] == 0xff2a82c8U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromInt32(-1, args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0, args + 1) == FRE_OK);
    CHECK(FRENewObjectFromUint32(255, args + 2) == FRE_OK);
    CHECK(FRENewObjectFromUint32(15, args + 3) == FRE_OK);
    args[4] = args[1];
    CHECK(FRECallObjectMethod(copy, method, 5, args, 0, 0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(copy, method, 4, args, 0, 0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == (probe.alpha ? 0x544ee2b3U : 0xff4ee2b3U));
    CHECK(view.bits32[1] == (probe.alpha ? 0xfd0590b0U : 0xff540590U));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromUint32(64, args + 1) == FRE_OK);
    CHECK(FRENewObjectFromUint32(90, args + 2) == FRE_OK);
    CHECK(FRENewObjectFromBool(1, args + 4) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 5, args, 0, 0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    CHECK(view.bits32[0] == (probe.alpha ? 0x4e5a5a5aU : 0xff5a5a5aU));
    CHECK(view.bits32[1] == (probe.alpha ? 0x4d494949U : 0xff4e4e4eU));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    return true;
}


/* [GC:] EN: Preserve a sentinel token on both resource failures.
 * RU: Сохранить контрольный токен при обоих отказах по ресурсам. */
FREObject try_noise(FREContext, void *expected, uint32_t argc, FREObject argv[])
{
    FREObject out = argv[0];
    const FREResult result = FRECallObjectMethod(argv[0], key("noise"), argc - 1, argv + 1, &out, 0);
    probe.valid = result == *static_cast<FREResult *>(expected) && (result == FRE_OK ? !out : out == argv[0]);
    return argv[0];
}


/* [GC:] EN: Allow six pixels only after checking one byte and one work
 * unit short. A locked picture must keep its previous contents.
 * RU: Проверить нехватку байта и шага до успешной замены шести пикселей.
 * До разблокировки видимый снимок остаётся прежним. */
bool noise_budget(FVM_Context *owner)
{
    FVM_Value args[2], out;
    CHECK(image(owner, true, args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner, args[0].object);
    fvm_value_number(args + 1, 1);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[0].object);
    CHECK(bitmap && fvm_bitmap_lock_picture(*args[0].object, true) == FVM_OK);
    const unsigned long total = 2U * (sizeof(FREObject) + sizeof(FVM_Value)) + Width * Height * 4U;
    const unsigned long memory = owner->runtime->config.memory_limit_bytes;
    const unsigned long steps = owner->runtime->config.instruction_limit;
    FREResult expected[] = {FRE_INSUFFICIENT_MEMORY, FRE_ILLEGAL_STATE, FRE_OK};
    for (unsigned i = 0; i < 3; ++i)
    {
        probe.valid = false;
        owner->runtime->config.memory_limit_bytes = total - (i == 0);
        owner->runtime->config.instruction_limit = Width * Height - (i == 1);
        const FVM_Result rc = fvm_fre_invoke(owner, &probe, try_noise, expected + i, 2, args, &out);
        owner->runtime->config.memory_limit_bytes = memory;
        owner->runtime->config.instruction_limit = steps;
        CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
        CHECK(pixel(*bitmap, 0) == (i == 2 ? 0xffa7f1d9U : Original));
        CHECK(pixel(*fvm_bitmap_paint_source(args[0].object), 0) == Original);
    }
    CHECK(fvm_bitmap_lock_picture(*args[0].object, false) == FVM_OK);
    CHECK(pixel(*fvm_bitmap_paint_source(args[0].object), 0) == 0xffa7f1d9U);
    return true;
}
