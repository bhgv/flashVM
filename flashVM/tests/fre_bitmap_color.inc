/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise the native color constructor and bitmap region callback.
 * RU: Проверить нативный конструктор цвета и обработку области растра.
 */


/* [GC:] EN: Use a clipped two-pixel box, check wrong tokens before a valid
 * call, then verify exact ARGB, alpha policy and unchanged outside pixels.
 * RU: Ограничить область двумя пикселями, проверить неверные аргументы,
 * точный ARGB, политику альфы и сохранность остальных пикселей. */
bool color_images(FREObject original)
{
    FREObject copy = 0, out = original, exception = original;
    FREObject args[2], values[9] = {};
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, &copy, 0) == FRE_OK);
    CHECK(FRENewObjectFromDouble(-0.5, values) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0, values+1) == FRE_OK);
    CHECK(FRENewObjectFromInt32(2, values+2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1, values+3) == FRE_OK);
    CHECK(FRENewObject(key("Rectangle"), 4, values, args, 0) == FRE_OK);
    CHECK(FRENewObject(key("ColorTransform"), 0, 0, args+1, 0) == FRE_OK);
    FREObjectType type;
    CHECK(FREGetObjectType(args[1], &type) == FRE_OK && type == FRE_TYPE_OBJECT);
    const uint8_t *method = key("colorTransform");
    CHECK(FRECallObjectMethod(copy, method, 2, args, 0, 0) == FRE_OK);
    CHECK(FRENewObject(key("flash.geom::ColorTransform"), 9, values, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(key("ColorTransform"), 1, &copy, &out, 0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(copy, method, 1, args, &out, &exception) == FRE_INVALID_ARGUMENT);
    args[1] = args[0];
    CHECK(FRECallObjectMethod(copy, method, 2, args, &out, &exception) == FRE_TYPE_MISMATCH);
    CHECK(out == original && exception == original);
    const double channels[] = {0, 0, 0, 0, 256, 0, -1, 128};
    for (unsigned i = 0; i < 8; ++i)
    {
        CHECK(FRENewObjectFromDouble(channels[i], values+i) == FRE_OK);
    }
    CHECK(FRENewObject(key("flash.geom.ColorTransform"), 8, values, args+1, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy, method, 2, args, &out, &exception) == FRE_OK && !out);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(copy, &view) == FRE_OK);
    const uint32_t expected = probe.alpha ? 0x80ff0000U : 0xffff0000U;
    for (unsigned i = 0; i < Width*Height; ++i)
    {
        CHECK(view.bits32[i] == (i < 2 ? expected : (probe.alpha ? Original : Original | 0xff000000U)));
    }
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    return true;
}


/* [GC:] EN: Preserve the caller's token on a one-byte budget deficit.
 * RU: При нехватке одного байта сохранить исходный токен вызова. */
FREObject try_color(FREContext, void *enough, uint32_t, FREObject [])
{
    FREObject out = reinterpret_cast<FREObject>(&probe);
    const FREResult status = FRENewObject(key("flash.geom::ColorTransform"), 0, 0, &out, 0);
    probe.valid = enough ? status == FRE_OK && out : status == FRE_INSUFFICIENT_MEMORY &&
        out == reinterpret_cast<FREObject>(&probe);
    return enough && probe.valid ? out : 0;
}


/* [GC:] EN: Exercise the exact state, token and rooting budget and return
 * the native instance to the VM to check that its identity survives.
 * RU: Проверить точный бюджет состояния, токена и корня. Вернуть экземпляр
 * в ВМ и убедиться, что он сохранил свой тип. */
bool color_budget(FVM_Context *owner)
{
    const unsigned long memory = owner->runtime->config.memory_limit_bytes;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        probe.valid = false;
        owner->runtime->config.memory_limit_bytes = 11U * sizeof(FVM_Value) - !enough;
        FVM_Value out;
        FVM_Result status = fvm_fre_invoke(owner, &probe, try_color, enough ? &probe : 0, 0, 0, &out);
        owner->runtime->config.memory_limit_bytes = memory;
        CHECK(status == FVM_OK && probe.valid);
        CHECK(!enough || (out.type == FVM_VALUE_OBJECT &&
            out.object->resource_kind == FVM_RESOURCE_COLOR_TRANSFORM));
    }
    return true;
}
