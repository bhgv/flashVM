/* Copyright (c) 2027 bhgv
 * [GC:] EN: Optional real generated rig reload through the viewer's native import path.
 * RU: Необязательная проверка повторной загрузки рига штатным нативным загрузчиком.
 */
#ifdef FVM_MODEL_PREVIEW_MODELIO

/* EN: Read a complete fixture into bytes, without storing binary files in Git.
 * RU: Прочитать тестовый файл целиком, не сохраняя двоичные данные в Git. */
bool read_generated(const char *path, Bytes &bytes)
{
    std::ifstream input(path,std::ios::binary | std::ios::ate);
    CHECK(input);
    const std::streamoff size = input.tellg();
    CHECK(size > 0 && size <= 32*1024*1024);
    bytes.resize(static_cast<size_t>(size));
    input.seekg(0);
    return !!input.read(reinterpret_cast<char *>(&bytes[0]),size);
}


/* [GC:] EN: Load the mesh and both animation tables on one rooted bitmap.
 * GC the unretained result arrays after each complete cycle. Alternate binary
 * GLB and the embedded textual glTF conversion without restarting the VM.
 * RU: Загрузить сетку и оба движения на удерживаемом bitmap. Удалять
 * не удержанные массивы после цикла. Чередовать GLB и текстовый glTF
 * без перезапуска ВМ. */
bool generated(FVM_Context &context, const char *glb_path, const char *gltf_path,
    size_t faces, size_t bones)
{
    const size_t budget = 128UL*1024*1024;
    Bytes glb, gltf;
    CHECK(faces && bones && read_generated(glb_path,glb) && read_generated(gltf_path,gltf));
    CHECK(fvm_standard_install(&context) == FVM_OK);
    CHECK(fvm_gc_string_mode(&context,FVM_GC_STRINGS_TRACED) == FVM_OK);
    CHECK(fvm_gc_mode(&context,FVM_GC_SUSPENDED) == FVM_OK);
    FVM_Value image;
    CHECK(fvm_bitmap_create_solid(&context,128,128,true,0xff123456UL,&image) == FVM_OK);
    FVM_ObjectRootScope root(&context,image.object);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(image.object);
    CHECK(bitmap && fvm_gc_collect(&context,0) == FVM_OK);
    unsigned long baseline = 0;
    FVM_GCStringStats baseline_strings;
    CHECK(fvm_gc_object_count(&context,&baseline) == FVM_OK);
    CHECK(fvm_gc_string_stats(&context,&baseline_strings) == FVM_OK);
    for (unsigned int round = 0; round < 8; ++round)
    {
        FVM_PreviewDocument converted;
        const void *data = &glb[0];
        size_t size = glb.size();
        if (round % 2)
        {
            CHECK(converted.load(reinterpret_cast<const char *>(&gltf[0]),gltf.size(),budget));
            data = converted.bytes;
            size = converted.size;
        }
        const uint64_t prior = bitmap->preview_revision;
        {
            FVM_ExecutionWorkScope work(&context);
            FVM_Value answer;
            fvm_value_number(&answer,0);
            CHECK(fvm_avm2::import_glb_skin(context,*bitmap,data,size,budget,work,answer) == FVM_OK);
            CHECK(answer.type == FVM_VALUE_OBJECT && bitmap->skin.faces.size() == faces &&
                bitmap->skin.bones == bones && bitmap->preview_revision != prior);
            const uint64_t revision = bitmap->preview_revision;
            for (size_t clip = 0; clip < 2; ++clip)
            {
                fvm_value_number(&answer,0);
                CHECK(fvm_avm2::import_glb_motion(context,data,size,clip,budget,work,answer) == FVM_OK);
                CHECK(answer.type == FVM_VALUE_OBJECT && answer.object->resource_kind == FVM_RESOURCE_ARRAY &&
                    answer.object->resource_result.number > 0 && bitmap->preview_revision == revision);
            }
        }
        unsigned long reclaimed = 0, remaining = 0;
        FVM_GCStringStats strings;
        CHECK(fvm_gc_collect(&context,&reclaimed) == FVM_OK && reclaimed);
        CHECK(fvm_gc_object_count(&context,&remaining) == FVM_OK && remaining == baseline);
        CHECK(fvm_gc_string_stats(&context,&strings) == FVM_OK &&
            strings.buffers == baseline_strings.buffers && strings.allocated_bytes == baseline_strings.allocated_bytes);
        CHECK(bitmap->skin.faces.size() == faces && bitmap->skin.bones == bones);
        std::printf("Round %u: %s, %lu faces, %lu bones, 2 clips, %lu objects freed, %lu remain\n",
            round+1,round%2 ? "glTF" : "GLB",static_cast<unsigned long>(faces),
            static_cast<unsigned long>(bones),reclaimed,remaining);
    }
    return true;
}
#endif
