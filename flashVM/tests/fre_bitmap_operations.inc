/* Copyright (c) 2027 bhgv
 * EN: Exercise clone isolation, overlapping scroll and connected fill.
 * RU: Проверить независимость копии, сдвиг с перекрытием и связную заливку.
 */


/* EN: Paint a vertical barrier on an independent copy. Filling one side
 * must leave the other intact, then scroll each row from the original values.
 * RU: На отдельной копии закрасить вертикальную границу. Заливка остаётся
 * по одну сторону. При сдвиге строки читаются из исходных значений. */
bool operations(FREObject original, FREObject &copy)
{
    FREObject result = original, exception = original;
    FREObject args[3] = {0, 0, 0};
    CHECK(FRECallObjectMethod(original,key("clone"),1,&original,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(result == original && exception == original);
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,&exception) == FRE_OK && copy && original != copy);
    CHECK(FRENewObjectFromInt32(1,args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Edited,args+2) == FRE_OK);
    for (unsigned y = 0; y < Height; ++y)
    {
        CHECK(FRENewObjectFromInt32(y,args+1) == FRE_OK);
        CHECK(FRECallObjectMethod(copy,key("setPixel32"),3,args,0,0) == FRE_OK);
    }
    const uint32_t fill = 0x779944aaU;
    CHECK(FRENewObjectFromInt32(0,args+1) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0,args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(fill,args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("floodFill"),3,args,&result,&exception) == FRE_OK && !result);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&result,0) == FRE_ILLEGAL_STATE);
    const uint32_t alpha = probe.alpha ? 0U : 0xff000000U;
    for (unsigned i = 0; i < Width*Height; i += Width)
    {
        CHECK(view.bits32[i] == (fill|alpha) && view.bits32[i+1] == (Edited|alpha));
        CHECK(view.bits32[i+2] == (Original|alpha));
    }
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1,args) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("scroll"),2,args,&result,&exception) == FRE_OK && !result);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    for (unsigned i = 0; i < Width*Height; i += Width)
    {
        CHECK(view.bits32[i] == (fill|alpha) && view.bits32[i+1] == (fill|alpha));
        CHECK(view.bits32[i+2] == (Edited|alpha));
    }
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRENewObjectFromInt32(-1,args) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("scroll"),2,args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("floodFill"),3,args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("scroll"),3,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(0.25,args) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("scroll"),2,args,&result,0) == FRE_TYPE_MISMATCH);
    return !result && exception == original;
}


/* [GC:] EN: Pass the rooted token back across the native boundary or
 * preserve the old result when the owner's budget is one byte short.
 * RU: Вернуть токен с корнем через нативную границу либо сохранить
 * прежний результат, когда владельцу не хватает байта бюджета. */
FREObject try_clone(FREContext, void *data, uint32_t argc, FREObject argv[])
{
    FREObject result = argc ? argv[0] : 0;
    const bool enough = data != 0;
    const FREResult status = FRECallObjectMethod(result,key("clone"),0,0,&result,0);
    probe.valid = argc == 1 && (enough ? status == FRE_OK && result && result != argv[0] :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0]);
    return result;
}


/* [GC:] EN: Bound both pixel storage and the native retained model, then
 * prove the output can outlive the callback without sharing arrays.
 * RU: Учесть пиксели и нативную модель, проверить независимость массивов
 * возвращённого объекта после завершения обработчика. */
bool clone_budget(FVM_Context *owner, FVM_Value &input, FVM_BitmapState &bitmap)
{
    FVM_Value out;
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    const unsigned long base = sizeof(FREObject)+3U*sizeof(FVM_Value)+Width*Height*4U;
    for (unsigned scenario = 0; scenario < 3; ++scenario)
    {
        if (scenario)
        {
            FvmPreviewVertex vertex = {};
            vertex.position[0] = 1;
            bitmap.preview_vertices.resize(3);
            bitmap.preview_vertices[0] = vertex;
            bitmap.preview_corner_points.resize(3);
            bitmap.preview_first_corners.resize(3);
            bitmap.preview_projection.resize(3);
            bitmap.preview_revision = 7;
        }
        if (scenario == 2)
        {
            bitmap.skin.bones = 1;
            bitmap.skin.points.resize(3);
            bitmap.skin.faces.resize(1);
            bitmap.skin.points[1].rest[0] = 4;
            bitmap.skin.faces[0].indices[1] = 1;
        }
        const unsigned long total = base + (scenario ? 3U*(sizeof(FvmPreviewVertex)+
            2U*sizeof(uint32_t)+sizeof(FvmPreviewProjected)) : 0U) +
            (scenario == 2 ? 3U*sizeof(FvmSkinPoint)+sizeof(FvmSkinFace) : 0U);
        for (unsigned i = 0; i < 2; ++i)
        {
            owner->runtime->config.memory_limit_bytes = total-1U+i;
            const FVM_Result rc = fvm_fre_invoke(owner,&probe,try_clone,i ? &probe : 0,1,&input,&out);
            owner->runtime->config.memory_limit_bytes = saved;
            CHECK(rc == FVM_OK && probe.valid && out.type == FVM_VALUE_OBJECT);
            CHECK((out.object != input.object) == (i != 0));
        }
        FVM_BitmapState *copy = fvm_bitmap_pixels(out.object);
        CHECK(copy && copy->pixels.begin() != bitmap.pixels.begin() && !copy->locked_picture);
        CHECK(copy->preview_revision == bitmap.preview_revision);
        if (scenario == 2)
        {
            CHECK(copy->skin.bones == 1 && copy->skin.points.size() == 3 && copy->skin.faces.size() == 1);
            bitmap.skin.points[1].rest[0] = 0;
            bitmap.skin.faces[0].indices[1] = 0;
            CHECK(copy->skin.points[1].rest[0] == 4 && copy->skin.faces[0].indices[1] == 1);
            bitmap.skin.reset();
        }
        if (scenario)
        {
            CHECK(copy->preview_vertices.size() == 3 && copy->preview_vertices.begin() != bitmap.preview_vertices.begin());
            CHECK(copy->preview_vertices[0].position[0] == 1 && copy->preview_projection.size() == 3);
            CHECK(copy->preview_corner_points.size() == 3 && copy->preview_first_corners.size() == 3);
            bitmap.preview_vertices.clear();
            bitmap.preview_corner_points.clear();
            bitmap.preview_first_corners.clear();
            bitmap.preview_projection.clear();
            bitmap.preview_revision = 0;
        }
    }
    return true;
}


/* EN: Use only input tokens so the remaining bytes are precisely scratch.
 * RU: Использовать только входные токены, оставив весь остаток под буфер. */
FREObject try_edit(FREContext, void *data, uint32_t argc, FREObject argv[])
{
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0],key(argc == 4 ? "floodFill" : "scroll"),
        argc-1U,argv+1,&result,0);
    probe.valid = data ? status == FRE_OK && !result :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return argv[0];
}


/* [GC:] EN: Reject one missing byte before a stage update. At the exact
 * limit mutate a locked bitmap and keep the old display snapshot intact.
 * RU: При нехватке байта отказать до обновления сцены. Ровно в пределах
 * лимита изменить заблокированный растр с сохранением старого снимка. */
bool scratch_budget(FVM_Context *owner)
{
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    const unsigned long count = Width*Height;
    for (unsigned argc = 3; argc <= 4; ++argc)
    {
        FVM_Value args[4], out;
        CHECK(image(owner,true,args[0]) == FVM_OK);
        FVM_ObjectRootScope root(owner,args[0].object);
        FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[0].object);
        CHECK(bitmap && fvm_bitmap_lock_picture(*args[0].object,true) == FVM_OK);
        bitmap->pixels[0] = 0xff;
        const uint32_t red = pixel(*bitmap,0);
        fvm_value_number(args+1,1);
        fvm_value_number(args+2,0);
        fvm_value_number(args+3,Edited);
        int requested = 0;
        CHECK(fvm_stage_take_update(owner,&requested) == FVM_OK);
        const unsigned long total = argc*(sizeof(FREObject)+sizeof(FVM_Value)) + 4U*count +
            (argc == 4 ? (count+7U)/8U+2U*count*sizeof(size_t) : 0U);
        for (unsigned enough = 0; enough <= 1; ++enough)
        {
            owner->runtime->config.memory_limit_bytes = total-1U+enough;
            const FVM_Result rc = fvm_fre_invoke(owner,&probe,try_edit,enough ? &probe : 0,argc,args,&out);
            owner->runtime->config.memory_limit_bytes = saved;
            CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
            CHECK(pixel(*bitmap,1) == (enough ? (argc == 4 ? Edited : red) : Original));
            CHECK(pixel(*fvm_bitmap_paint_source(args[0].object),1) == Original);
            CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && !requested);
        }
        CHECK(fvm_bitmap_lock_picture(*args[0].object,false) == FVM_OK);
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && requested);
    }
    return true;
}
