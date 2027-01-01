/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise resumable pixelDissolve through public FRE tokens.
 * RU: Проверить возобновление pixelDissolve через открытые токены FRE.
 */


/* [GC:] EN: Walk the six-pixel permutation one token at a time. Then
 * refill from another bitmap, testing aligned clipping and opaque alpha.
 * RU: Пройти перестановку шести пикселей по одному токену. Затем скопировать
 * другой растр с проверкой совмещённого отсечения и непрозрачной альфы. */
bool dissolves(FREObject original)
{
    const uint8_t *method = key("pixelDissolve");
    FREObject box[4] = {}, args[7] = {}, copy = 0, out = original, exception = original;
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, &copy, 0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0, box) == FRE_OK);
    box[1] = box[0];
    CHECK(FRENewObjectFromInt32(Width, box + 2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(Height, box + 3) == FRE_OK);
    args[0] = copy;
    CHECK(FRENewObject(key("Rectangle"), 4, box, args + 1, 0) == FRE_OK);
    CHECK(FRENewObject(key("Point"), 0, 0, args + 2, 0) == FRE_OK);
    args[3] = box[0];
    CHECK(FRENewObjectFromInt32(-1, args + 4) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Edited, args + 5) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 2, args, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy, method, 7, args, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy, method, 6, args, &out, &exception) == FRE_INVALID_ARGUMENT);
    args[4] = copy;
    CHECK(FRECallObjectMethod(copy, method, 5, args, &out, &exception) == FRE_TYPE_MISMATCH);
    CHECK(out == original && exception == original);
    args[4] = box[0];
    uint32_t next = 99;
    CHECK(FRECallObjectMethod(copy, method, 5, args, &out, &exception) == FRE_OK);
    CHECK(FREGetObjectAsUint32(out, &next) == FRE_OK && next == 0 && exception == original);
    CHECK(FRENewObjectFromInt32(1, args + 4) == FRE_OK);
    CHECK(FRESetObjectProperty(args[2], key("x"), args[4], 0) == FRE_OK);
    const unsigned seeds[] = {4, 6, 9, 11, 13, 0};
    const unsigned order[] = {0, 2, 1, 3, 5, 4};
    const uint32_t base = probe.alpha ? Original : Original | 0xff000000U;
    const uint32_t fill = probe.alpha ? Edited : Edited | 0xff000000U;
    bool seen[Width * Height] = {};
    FREBitmapData2 view = {};
    for (unsigned i = 0; i < Width * Height; ++i)
    {
        CHECK(FRECallObjectMethod(copy, method, 6, args, &out, 0) == FRE_OK);
        CHECK(FREGetObjectAsUint32(out, &next) == FRE_OK && next == seeds[i]);
        args[3] = out;
        seen[order[i]] = true;
        CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
        for (unsigned j = 0; j < Width * Height; ++j)
        {
            CHECK(view.bits32[j] == (seen[j] ? fill : base));
        }
        CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    }
    args[0] = original;
    CHECK(FRENewObjectFromInt32(99, args + 4) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 5, args, 0, 0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    for (unsigned j = 0; j < Width * Height; ++j)
    {
        CHECK(view.bits32[j] == (j % Width ? base : fill));
    }
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRESetObjectProperty(args[2], key("x"), box[2], 0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 5, args, &out, 0) == FRE_OK);
    CHECK(FREGetObjectAsUint32(out, &next) == FRE_OK && !next);
    return true;
}


/* [GC:] EN: Check both the error sentinel and the returned continuation.
 * RU: Проверить контрольное значение при ошибке и состояние продолжения. */
FREObject try_dissolve(FREContext, void *expected, uint32_t argc, FREObject argv[])
{
    FREObject out = argv[0];
    const FREResult result = FRECallObjectMethod(argv[0], key("pixelDissolve"), argc, argv, &out, 0);
    uint32_t next = 0;
    probe.valid = result == *static_cast<FREResult *>(expected) && (result == FRE_OK ?
        FREGetObjectAsUint32(out, &next) == FRE_OK && next == 4 : out == argv[0]);
    return argv[0];
}


/* [GC:] EN: Include the seed token and rejected permutation candidates in
 * the budgets. The source rectangle spans the whole locked bitmap.
 * RU: Учесть токен продолжения и пропуски перестановки в лимитах.
 * Прямоугольник охватывает весь заблокированный растр. */
bool dissolve_budget(FVM_Context *owner, FVM_Value *geometry, FVM_BitmapState &bitmap)
{
    FVM_Value args[6] = {geometry[0], geometry[1], geometry[2]}, out;
    fvm_value_number(args + 3, 0);
    fvm_value_number(args + 4, 1);
    fvm_value_number(args + 5, Edited);
    const unsigned long total = 6U * (sizeof(FREObject) + sizeof(FVM_Value)) + sizeof(FVM_Value) + 24U;
    const unsigned long memory = owner->runtime->config.memory_limit_bytes;
    const unsigned long steps = owner->runtime->config.instruction_limit;
    FREResult expected[] = {FRE_INSUFFICIENT_MEMORY, FRE_ILLEGAL_STATE, FRE_OK};
    for (unsigned i = 0; i < 3; ++i)
    {
        probe.valid = false;
        owner->runtime->config.memory_limit_bytes = total - (i == 0);
        owner->runtime->config.instruction_limit = 10U - (i == 1);
        const FVM_Result rc = fvm_fre_invoke(owner, &probe, try_dissolve, expected + i, 6, args, &out);
        owner->runtime->config.memory_limit_bytes = memory;
        owner->runtime->config.instruction_limit = steps;
        CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
        CHECK(pixel(bitmap, 0) == (i == 2 ? Edited : Original));
        CHECK(pixel(*fvm_bitmap_paint_source(args[0].object), 0) == Original);
    }
    return true;
}
