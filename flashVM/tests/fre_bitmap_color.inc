/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise the native color constructor and bitmap region callback.
 * RU: Проверить нативный конструктор цвета и обработку области растра.
 */


/* EN: Inspect the primitive returned by a native field read.
 * RU: Сверить число, прочитанное через встроенное свойство. */
bool color_number(FREObject transform, const char *name, double expected)
{
    FREObject value = 0;
    double number = 0;
    return FREGetObjectProperty(transform, key(name), &value, 0) == FRE_OK &&
        FREGetObjectAsDouble(value, &number) == FRE_OK && number == expected;
}


/* [GC:] EN: Test the eight individual channels, self-concatenation,
 * packed color assignment and the resulting pixels with both alpha policies.
 * RU: Проверить восемь каналов, композицию объекта с собой, задание
 * упакованного цвета и пиксели при обоих режимах прозрачности. */
bool color_members(FREObject bitmap, FREObject args[])
{
    const char *const fields[] = {"redMultiplier","greenMultiplier","blueMultiplier",
        "alphaMultiplier","redOffset","greenOffset","blueOffset","alphaOffset"};
    const double values[] = {2,1,1,1,1,2,3,7};
    FREObject transform = args[1], out = bitmap, exception = bitmap, number = 0;
    for (unsigned i = 0; i < 8; ++i)
    {
        CHECK(color_number(transform, fields[i], i < 4 ? 1 : 0));
        CHECK(FRENewObjectFromDouble(values[i], &number) == FRE_OK);
        CHECK(FRESetObjectProperty(transform, key(fields[i]), number, &exception) == FRE_OK);
        CHECK(color_number(transform, fields[i], values[i]));
    }
    CHECK(color_number(transform, "color", 0x010203));
    CHECK(FREGetObjectProperty(transform, key("rgb"), &out, 0) == FRE_NO_SUCH_NAME);
    CHECK(FREGetObjectProperty(transform, key("color"), 0, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetObjectProperty(transform, key("redOffset"), bitmap, 0) == FRE_TYPE_MISMATCH);
    CHECK(FRESetObjectProperty(transform, key("color"), 0, 0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(transform, key("concat"), 0, 0, &out, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(transform, key("concat"), 1, &bitmap, &out, 0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(transform, key("toString"), 0, 0, &out, 0) == FRE_NO_SUCH_NAME);
    CHECK(out == bitmap && exception == bitmap);
    CHECK(FRECallObjectMethod(transform, key("concat"), 1, &transform, &out, &exception) == FRE_OK);
    CHECK(!out && exception == bitmap && color_number(transform, "redMultiplier", 4));
    CHECK(color_number(transform, "redOffset", 3) && color_number(transform, "alphaOffset", 14));
    CHECK(FRENewObjectFromDouble(0.5, &number) == FRE_OK);
    CHECK(FRESetObjectProperty(transform, key("alphaMultiplier"), number, 0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0xff123456U, &number) == FRE_OK);
    CHECK(FRESetObjectProperty(transform, key("color"), number, 0) == FRE_OK);
    CHECK(color_number(transform, "color", 0x123456));
    CHECK(color_number(transform, "redMultiplier", 0) && color_number(transform, "greenMultiplier", 0));
    CHECK(color_number(transform, "blueMultiplier", 0) && color_number(transform, "alphaMultiplier", 0.5));
    CHECK(color_number(transform, "alphaOffset", 14));
    FREObject factor = 0;
    CHECK(FRENewObject(key("ColorTransform"), 0, 0, &factor, 0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(2, &number) == FRE_OK);
    CHECK(FRESetObjectProperty(factor, key("alphaMultiplier"), number, 0) == FRE_OK);
    CHECK(FRESetObjectProperty(factor, key("alphaOffset"), number, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(factor, key("concat"), 1, &transform, 0, 0) == FRE_OK);
    CHECK(color_number(factor, "alphaMultiplier", 1) && color_number(factor, "alphaOffset", 30));
    CHECK(color_number(transform, "alphaOffset", 14));
    CHECK(FRECallObjectMethod(bitmap, key("colorTransform"), 2, args, 0, 0) == FRE_OK);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(bitmap, &view) == FRE_OK);
    /* EN: At alpha 78, premultiplication rounds (18,52,86) to (6,16,26).
     * RU: При альфе 78 умножение на альфу округляет (18,52,86) до (6,16,26). */
    CHECK(view.bits32[0] == (probe.alpha ? 0x4e143455U : 0xff123456U));
    CHECK(FREGetObjectProperty(transform, key("color"), &out, 0) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(transform, key("color"), number, 0) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(transform, key("concat"), 1, &transform, 0, 0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseBitmapData(bitmap) == FRE_OK);
    return true;
}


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
    CHECK(color_members(copy, args));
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
    if (enough && probe.valid)
    {
        FREObject field = out;
        probe.valid = FREGetObjectProperty(out,key("color"),&field,0) == FRE_INSUFFICIENT_MEMORY &&
            field == out;
    }
    return enough && probe.valid ? out : 0;
}


/* [GC:] EN: Own shadows of either spelling must disable the native route.
 * RU: Затенение любого из имён блокирует встроенную обработку. */
FREObject shadow_color(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = argc ? argv[0] : 0;
    probe.valid = argc == 1 &&
        FREGetObjectProperty(argv[0],key("redOffset"),&out,0) == FRE_NO_SUCH_NAME &&
        FRESetObjectProperty(argv[0],key("color"),0,0) == FRE_NO_SUCH_NAME &&
        FRECallObjectMethod(argv[0],key("concat"),1,argv,&out,0) == FRE_NO_SUCH_NAME &&
        FRESetObjectProperty(argv[0],key("blueOffset"),0,0) == FRE_READ_ONLY &&
        out == argv[0] && color_number(argv[0],"blueOffset",0);
    return 0;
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
        if (enough)
        {
            FVM_ObjectRootScope root(owner, out.object);
            FVM_Value field, ignored;
            fvm_value_number(&field, 123);
            out.object->properties.set("rgb",field);
            out.object->properties.set("redOffset",field);
            out.object->properties.set("concat",field);
            out.object->attributes["blueOffset"] = FVM_PROPERTY_READ_ONLY;
            probe.valid = false;
            CHECK(fvm_fre_invoke(owner, &probe, shadow_color, 0, 1, &out, &ignored) == FVM_OK && probe.valid);
        }
    }
    return true;
}
