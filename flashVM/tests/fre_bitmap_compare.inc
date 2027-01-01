/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify numeric and image outcomes of the owner-local compare intrinsic.
 * RU: Сверить числа и изображения, возвращаемые встроенным compare у владельца.
 */


/* [GC:] EN: Check both size codes, object identity, and independent RGBA channels.
 * RU: Проверить коды размеров, тождество объектов и независимые каналы RGBA. */
bool comparisons(FREObject original)
{
    const uint8_t *method = key("compare");
    FREObject result = original, exception = original, args[3] = {}, other = 0;
    CHECK(FRENewObjectFromInt32(1, args) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1, args + 1) == FRE_OK);
    CHECK(FRECallObjectMethod(original, method, 0, 0, &result, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(original, method, 2, args, &result, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(original, method, 1, args, &result, &exception) == FRE_TYPE_MISMATCH);
    CHECK(result == original && exception == original);
    CHECK(FRECallObjectMethod(original, method, 1, &original, 0, 0) == FRE_OK);
    int32_t code = 1;
    CHECK(FRECallObjectMethod(original, method, 1, &original, &result, 0) == FRE_OK);
    CHECK(FREGetObjectAsInt32(result, &code) == FRE_OK && code == 0);
    for (unsigned i = 0; i < 2; ++i)
    {
        CHECK(FRENewObject(key("BitmapData"), 2, args, &other, 0) == FRE_OK);
        CHECK(FRECallObjectMethod(original, method, 1, &other, &result, 0) == FRE_OK);
        CHECK(FREGetObjectAsInt32(result, &code) == FRE_OK && code == (i ? -4 : -3));
        CHECK(FRENewObjectFromInt32(Width, args) == FRE_OK);
    }
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, &other, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(original, method, 1, &other, &result, 0) == FRE_OK);
    CHECK(FREGetObjectAsInt32(result, &code) == FRE_OK && code == 0);
    CHECK(FRENewObjectFromInt32(0, args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0xff41220dU, args + 2) == FRE_OK);
    CHECK(FRECallObjectMethod(other, key("setPixel32"), 3, args, 0, 0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(2, args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0x91402010U, args + 2) == FRE_OK);
    CHECK(FRECallObjectMethod(other, key("setPixel32"), 3, args, 0, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(original, method, 1, &other, &result, 0) == FRE_OK);
    CHECK(result && result != original && result != other);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(result, &view) == FRE_OK);
    CHECK(view.width == Width && view.height == Height && view.hasAlpha);
    CHECK(view.bits32[0] == 0 && view.bits32[3] == 0xfffffe03U && view.bits32[4] == 0);
    CHECK(view.bits32[5] == (probe.alpha ? 0xefffffffU : 0U));
    CHECK(FREReleaseBitmapData(result) == FRE_OK);
    return true;
}


/* [GC:] EN: Return the live result after the callback, preserving the old token on failure.
 * RU: Вернуть живой результат из вызова, сохранив прежний токен при ошибке. */
FREObject try_compare(FREContext, void *data, uint32_t argc, FREObject argv[])
{
    if (argc != 2)
    {
        return 0;
    }
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0], key("compare"), 1, argv + 1, &result, 0);
    probe.valid = data ? status == FRE_OK && result && result != argv[0] :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return result;
}


/* [GC:] EN: A work interruption must not publish the temporary difference buffer.
 * RU: При исчерпании работы не публиковать временный буфер разницы. */
FREObject interrupted_compare(FREContext, void *, uint32_t argc, FREObject argv[])
{
    if (argc != 2)
    {
        return 0;
    }
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0], key("compare"), 1, argv + 1, &result, 0);
    probe.valid = status == FRE_ILLEGAL_STATE && result == argv[0];
    return result;
}


/* [GC:] EN: Place the only mismatch in the short tail after a 4096-byte block.
 * RU: Поместить единственное отличие в короткий хвост после блока в 4096 байт. */
bool compare_budget(FVM_Context *owner)
{
    const unsigned width = 1025;
    const unsigned long base = 2U * (sizeof(FREObject) + sizeof(FVM_Value));
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    FVM_Value operands[2], out;
    CHECK(fvm_bitmap_create_solid(owner, width, 1, true, Original, operands) == FVM_OK);
    FVM_ObjectRootScope first(owner, operands[0].object);
    CHECK(fvm_bitmap_create_solid(owner, width, 1, true, Original, operands + 1) == FVM_OK);
    FVM_ObjectRootScope second(owner, operands[1].object);
    FVM_BitmapState *right = fvm_bitmap_pixels(operands[1].object);
    CHECK(right);
    const unsigned long steps = owner->runtime->config.instruction_limit;
    right->pixels[0] = 0x41;
    probe.valid = false;
    owner->runtime->config.instruction_limit = 1;
    const FVM_Result stopped = fvm_fre_invoke(owner, &probe, interrupted_compare, 0, 2, operands, &out);
    owner->runtime->config.instruction_limit = steps;
    CHECK(stopped == FVM_OK && probe.valid && out.type == FVM_VALUE_OBJECT && out.object == operands[0].object);
    CHECK(right->pixels[0] == 0x41 && pixel(*fvm_bitmap_pixels(operands[0].object), 0) == Original);
    right->pixels[0] = 0x40;
    for (unsigned different = 0; different < 2; ++different)
    {
        const unsigned long cost = different ? 2U * sizeof(FVM_Value) + width * 4U : sizeof(FVM_Value);
        if (different)
        {
            right->pixels[(width - 1) * 4] = 0x41;
        }
        for (unsigned exact = 0; exact < 2; ++exact)
        {
            owner->runtime->config.memory_limit_bytes = base + cost - 1U + exact;
            probe.valid = false;
            const FVM_Result rc = fvm_fre_invoke(owner, &probe, try_compare, exact ? &probe : 0, 2, operands, &out);
            owner->runtime->config.memory_limit_bytes = saved;
            CHECK(rc == FVM_OK && probe.valid);
            if (!exact)
            {
                CHECK(out.type == FVM_VALUE_OBJECT && out.object == operands[0].object);
            }
            else if (!different)
            {
                CHECK(out.type == FVM_VALUE_NUMBER && out.number == 0);
            }
            else
            {
                CHECK(out.type == FVM_VALUE_OBJECT && out.object != operands[1].object);
                FVM_BitmapState *delta = fvm_bitmap_pixels(out.object);
                right->pixels[(width - 1) * 4] = 0;
                CHECK(delta && pixel(*delta, 0) == 0 && pixel(*delta, width - 2) == 0);
                CHECK(pixel(*delta, width - 1) == 0xffff0000U);
            }
        }
    }
    return true;
}
