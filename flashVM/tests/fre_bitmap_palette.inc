/* Copyright (c) 2027 bhgv
 * EN: Exercise paletteMap with sparse FRE arrays, overlap and exact limits.
 * RU: Проверить paletteMap с разреженными массивами, перекрытием и лимитами.
 */


/* [GC:] EN: Check both sides of the temporary memory boundary.
 * RU: Проверить обе стороны границы временной памяти. */
FREObject try_palette(FREContext, void *enough, uint32_t argc, FREObject argv[])
{
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0], key("paletteMap"), argc, argv, &result, 0);
    probe.valid = enough ? status == FRE_OK && !result :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return argv[0];
}


/* [GC:] EN: Reuse the clipped 2 by 2 geometry. Charge 4096 bytes of
 * tables and 16 bytes of pixels in addition to the three argument handles.
 * RU: Использовать отсечённую область 2 на 2. Сверх трёх аргументов
 * учесть 4096 байт таблиц и 16 байт пикселей. */
bool palette_budget(FVM_Context *owner, FVM_Value *args, FVM_BitmapState &bitmap)
{
    const unsigned long total = 3U * (sizeof(FREObject) + sizeof(FVM_Value)) + 4096U + 16U;
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        FVM_Value out;
        probe.valid = false;
        owner->runtime->config.memory_limit_bytes = total - 1U + enough;
        const FVM_Result rc = fvm_fre_invoke(owner, &probe, try_palette, enough ? &probe : 0, 3, args, &out);
        owner->runtime->config.memory_limit_bytes = saved;
        CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
        CHECK(pixel(bitmap, 1) == (enough ? Original : 0x40402010U));
        CHECK(pixel(bitmap, 2) == 0x40402010U);
        CHECK(pixel(*fvm_bitmap_paint_source(args[0].object), 1) == Original);
    }
    return true;
}


/* [GC:] EN: Map two different source pixels one place to the right.
 * Check carry between channels, holes, nulls and the upper index cutoff.
 * RU: Перенести два разных пикселя на одну позицию вправо. Проверить перенос
 * между каналами, пропуски, null и верхнюю границу индексов. */
bool palettes(FREObject original)
{
    const uint8_t *method = key("paletteMap");
    FREObject result = original, exception = original, n[4] = {}, args[7] = {};
    for (unsigned i = 0; i < 4; ++i)
    {
        CHECK(FRENewObjectFromUint32(i, n + i) == FRE_OK);
    }
    CHECK(FRECallObjectMethod(original, key("clone"), 0, 0, args, 0) == FRE_OK);
    FREObject fields[] = {n[0], n[0], n[3], n[1]};
    CHECK(FRENewObject(key("Rectangle"), 4, fields, args + 1, 0) == FRE_OK);
    FREObject dest[] = {n[1], n[0]};
    CHECK(FRENewObject(key("Point"), 2, dest, args + 2, 0) == FRE_OK);
    FREObject write[] = {n[0], n[0], 0};
    CHECK(FRENewObjectFromUint32(0xff010203U, write + 2) == FRE_OK);
    CHECK(FRECallObjectMethod(args[0], key("setPixel32"), 3, write, 0, 0) == FRE_OK);
    write[0] = n[1];
    CHECK(FRENewObjectFromUint32(0xff040506U, write + 2) == FRE_OK);
    CHECK(FRECallObjectMethod(args[0], key("setPixel32"), 3, write, 0, 0) == FRE_OK);
    CHECK(FRENewObject(key("Array"), 0, 0, args + 3, 0) == FRE_OK);
    CHECK(FRENewObject(key("Array"), 0, 0, args + 4, 0) == FRE_OK);
    FREObject word = 0;
    CHECK(FRENewObjectFromUint32(0x000a00ffU, &word) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[3], 1, word) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0x101U, &word) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[4], 2, word) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[3], 256, args[2]) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[4], 5, args[2]) == FRE_OK);
    CHECK(FRECallObjectMethod(args[0], method, 2, args, &result, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(args[0], method, 8, args, &result, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(args[0], method, 7, args, &result, &exception) == FRE_TYPE_MISMATCH);
    CHECK(result == original && exception == original);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(args[0], &view) == FRE_OK);
    CHECK(view.bits32[1] == 0xff040506U);
    CHECK(FREReleaseBitmapData(args[0]) == FRE_OK);
    CHECK(FRESetArrayElementAt(args[4], 5, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(args[0], method, 7, args, &result, &exception) == FRE_OK);
    CHECK(!result && exception == original);
    CHECK(FREAcquireBitmapData2(args[0], &view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff010203U && view.bits32[1] == 0xff0a0203U && view.bits32[2] == 0xff000006U);
    CHECK(FREReleaseBitmapData(args[0]) == FRE_OK);
    CHECK(FRENewObject(key("Array"), 0, 0, args + 6, 0) == FRE_OK);
    CHECK(FRECallObjectMethod(args[0], method, 7, args, 0, 0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(args[0], &view) == FRE_OK);
    CHECK(view.bits32[1] == (probe.alpha ? 0U : 0xff0a0203U));
    CHECK(FREReleaseBitmapData(args[0]) == FRE_OK);
    return true;
}
