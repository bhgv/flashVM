/* Copyright (c) 2027 bhgv
 * EN: Pixel hit tests from a live SWF51 extension.
 * RU: Пересечение пикселей из активного расширения SWF51.
 */


/* [GC:] EN: Check a Boolean result and an unchanged exception output.
 * RU: Проверить логический результат и неизменный выход исключения. */
bool hit_result(FREObject target, uint32_t argc, FREObject *args, bool expected)
{
    FREObject result = 0, exception = target;
    uint32_t yes = 0;
    CHECK(FRECallObjectMethod(target, key("hitTest"), argc, args, &result, &exception) == FRE_OK);
    CHECK(result && exception == target);
    CHECK(FREGetObjectAsBool(result, &yes) == FRE_OK && yes == (expected ? 1U : 0U));
    return true;
}


/* [GC:] EN: Exercise boundaries, translation, alpha and clipped overlap
 * without changing the source bitmap or running a guest getter.
 * RU: Проверить границы, смещение, альфу и отсечение без изменения
 * исходного растра и вызовов геттеров гостя. */
bool hit_tests(FREObject original)
{
    FREObject args[5] = {}, fields[4] = {}, result = original, exception = original;
    const uint8_t *method = key("hitTest");
    CHECK(FRENewObjectFromInt32(-1, fields) == FRE_OK);
    CHECK(FRENewObjectFromDouble(1.75, fields + 1) == FRE_OK);
    CHECK(FRENewObjectFromInt32(2, fields + 2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1, fields + 3) == FRE_OK);
    CHECK(FRENewObject(key("Point"), 2, fields, args, 0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(128, args + 1) == FRE_OK);
    args[2] = args[0];
    CHECK(hit_result(original, 3, args, true));
    CHECK(FRENewObjectFromUint32(129, args + 1) == FRE_OK);
    CHECK(hit_result(original, 3, args, !probe.alpha));
    CHECK(FRENewObjectFromUint32(0xffffffffU, args + 1) == FRE_OK);
    CHECK(hit_result(original, 3, args, !probe.alpha));
    CHECK(FRENewObjectFromUint32(0, args + 1) == FRE_OK);
    CHECK(FRENewObject(key("Point"), 2, fields + 2, args + 2, 0) == FRE_OK);
    CHECK(hit_result(original, 3, args, false));
    CHECK(FRENewObjectFromInt32(-2, fields) == FRE_OK);
    CHECK(FRENewObject(key("Rectangle"), 4, fields, args + 2, 0) == FRE_OK);
    CHECK(hit_result(original, 3, args, true));
    CHECK(FRESetObjectProperty(args[2], key("width"), fields[3], 0) == FRE_OK);
    CHECK(hit_result(original, 3, args, false));
    CHECK(FRECallObjectMethod(original, method, 2, args, &result, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(original, method, 6, args, &result, 0) == FRE_INVALID_ARGUMENT);
    args[2] = original;
    CHECK(FRECallObjectMethod(original, method, 3, args, &result, &exception) == FRE_INVALID_ARGUMENT);
    args[3] = fields[1];
    CHECK(FRECallObjectMethod(original, method, 4, args, &result, 0) == FRE_TYPE_MISMATCH);
    CHECK(result == original && exception == original);
    CHECK(FRENewObject(key("Point"), 2, fields, args + 3, 0) == FRE_OK);
    CHECK(hit_result(original, 4, args, true));
    CHECK(FRENewObjectFromUint32(129, args + 4) == FRE_OK);
    CHECK(hit_result(original, 5, args, !probe.alpha));
    CHECK(FRESetObjectProperty(args[3], key("x"), fields[2], 0) == FRE_OK);
    CHECK(hit_result(original, 4, args, false));
    CHECK(FRECallObjectMethod(original, method, 5, args, 0, 0) == FRE_OK);
    FREObject empty = 0, init[4] = {fields[3], fields[3], 0, args[1]};
    CHECK(FRENewObjectFromBool(1, init + 2) == FRE_OK);
    CHECK(FRENewObject(key("BitmapData"), 4, init, &empty, 0) == FRE_OK);
    args[2] = args[0];
    CHECK(hit_result(empty, 3, args, false));
    args[2] = empty;
    args[3] = args[0];
    CHECK(hit_result(original, 4, args, false));
    args[4] = args[1];
    CHECK(hit_result(original, 5, args, true));
    args[1] = fields[0];
    CHECK(FRECallObjectMethod(original, method, 4, args, &result, 0) == FRE_TYPE_MISMATCH);
    return true;
}
