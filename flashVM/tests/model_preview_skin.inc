/* Copyright (c) 2027 bhgv
 * [GC:] EN: Decode a single-joint GLB and reject replacement after corruption.
 * RU: Прочитать GLB с одной костью и отклонить замену после порчи данных.
 */


/* [GC:] EN: Add a 1x1 RGB map to the triangle. Require a solid tint only
 * in builds without codecs. A malformed signature never replaces the mesh.
 * RU: Добавить карту RGB 1x1 к треугольнику. Проверить запасной цвет
 * только в сборках без кодеков. Неверная сигнатура не заменяет сетку. */
bool textured_skin(FVM_Context &context, FVM_BitmapState &bitmap, std::string json, Bytes bin)
{
    const unsigned char png[] = {
        137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,
        82,0,0,0,1,0,0,0,1,8,2,0,0,0,144,
        119,83,222,0,0,0,12,73,68,65,84,120,156,99,144,
        104,176,7,0,1,139,0,216,168,24,130,47,0,0,0,
        0,73,69,78,68,174,66,96,130
    };
    json.replace(json.find("196"),3,"289");
    json.insert(json.find("],\"accessors\""),
        ",{\"buffer\":0,\"byteOffset\":196,\"byteLength\":24},"
        "{\"buffer\":0,\"byteOffset\":220,\"byteLength\":69}");
    json.insert(json.find("],\"animations\""),
        ",{\"bufferView\":7,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}");
    json.insert(json.find("\"meshes\""),
        "\"images\":[{\"bufferView\":8,\"mimeType\":\"image/png\"}],\"textures\":[{\"source\":0}],"
        "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],");
    json.insert(json.find("\"attributes\""),"\"material\":0,");
    json.insert(json.find("\"POSITION\""),"\"TEXCOORD_0\":7,");
    bin.resize(220,0);
    bin.insert(bin.end(),png,png+sizeof(png));
    FVM_ExecutionWorkScope work(&context);
    for (unsigned corrupt = 0; corrupt < 2; ++corrupt)
    {
        if (corrupt)
        {
            bin[220] = 0;
        }
        void *data = 0;
        size_t size = 0;
        const size_t budget = 1024U*1024U;
        CHECK(modelio_glb_encode(json.c_str(),json.size(),&bin[0],bin.size(),budget,&data,&size) == MODELIO_GLB_OK);
        const uint64_t revision = bitmap.preview_revision;
        FVM_Value answer;
        fvm_value_number(&answer,0);
        const FVM_Result status = fvm_avm2::import_glb_skin(context,bitmap,data,size,budget,work,answer);
        modelio_glb_free_bytes(data);
        CHECK(status == FVM_OK);
        if (corrupt)
        {
            CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0 && bitmap.preview_revision == revision);
        }
        else
        {
            CHECK(answer.type == FVM_VALUE_OBJECT && bitmap.skin.faces.size() == 1 && bitmap.skin.bones == 1);
#ifdef FVM_HAS_IMAGE_CODECS
            CHECK(bitmap.skin.faces[0].rgb == 0x18803fUL);
#else
            CHECK(bitmap.skin.faces[0].rgb == FVM_SKIN_DEFAULT_RGB);
#endif
        }
    }
    return true;
}


/* [GC:] EN: Borrow the rooted bitmap on its context owner. Check that the
 * first-use indices follow the triangle, then try a bad influence and budget.
 * RU: Заимствовать закреплённый bitmap в его контексте. Сверить индексы по
 * порядку обхода грани. Проверить ошибку веса и нехватку бюджета. */
bool skin_import(FVM_Context &context, FVM_BitmapState &bitmap)
{
    const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":196}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":12},"
        "{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":96,\"byteLength\":64},"
        "{\"buffer\":0,\"byteOffset\":160,\"byteLength\":3},"
        "{\"buffer\":0,\"byteOffset\":164,\"byteLength\":8},"
        "{\"buffer\":0,\"byteOffset\":172,\"byteLength\":24}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5121,\"count\":3,\"type\":\"VEC4\"},"
        "{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"},"
        "{\"bufferView\":3,\"componentType\":5126,\"count\":1,\"type\":\"MAT4\"},"
        "{\"bufferView\":4,\"componentType\":5121,\"count\":3,\"type\":\"SCALAR\"},"
        "{\"bufferView\":5,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[0],\"max\":[1]},"
        "{\"bufferView\":6,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"}],"
        "\"animations\":[{\"samplers\":[{\"input\":5,\"output\":6}],\"channels\":["
        "{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"translation\"}}]}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"JOINTS_0\":1,\"WEIGHTS_0\":2},\"indices\":4}]}],"
        "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"root\"}],\"skins\":[{\"joints\":[1],\"inverseBindMatrices\":3}],"
        "\"scenes\":[{\"nodes\":[1,0]}],\"scene\":0}";
    Bytes bin;
    for (unsigned i = 0; i < 40; ++i)
    {
        const bool unit = i == 3 || i == 7 || i == 12 || i == 16 || i == 20 ||
            (i >= 24 && (i-24)%5 == 0);
        word(bin,unit ? 0x3f800000U : 0U);
    }
    word(bin,0x00010002U);
    for (unsigned i = 0; i < 8; ++i)
    {
        word(bin,i == 1 || i == 5 ? 0x3f800000U : 0U);
    }
    void *data = 0;
    size_t size = 0;
    CHECK(modelio_glb_encode(json,sizeof(json)-1,&bin[0],bin.size(),65536,&data,&size) == MODELIO_GLB_OK);
    Bytes glb(static_cast<unsigned char *>(data),static_cast<unsigned char *>(data)+size);
    modelio_glb_free_bytes(data);
    FVM_ExecutionWorkScope work(&context);
    FVM_Value answer;
    fvm_value_number(&answer,0);
    CHECK(fvm_avm2::import_glb_skin(context,bitmap,&glb[0],size,65536,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_OBJECT && bitmap.skin.faces.size() == 1 && bitmap.skin.bones == 1);
    CHECK(bitmap.skin.points.size() == 3 && bitmap.skin.points[0].rest[1] > 0);
    CHECK(bitmap.skin.faces[0].indices[0] == 0 && bitmap.skin.points[0].links[1] == 1);
    const uint64_t revision = bitmap.preview_revision;
    fvm_value_number(&answer,0);
    CHECK(fvm_avm2::import_glb_skin(context,bitmap,&glb[0],size,1,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0 && bitmap.preview_revision == revision);
    CHECK(fvm_avm2::import_glb_motion(context,&glb[0],size,0,1,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0);
    CHECK(fvm_avm2::import_glb_motion(context,&glb[0],size,1,65536,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0);
    CHECK(fvm_avm2::import_glb_motion(context,&glb[0],size,0,65536,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_OBJECT && answer.object->resource_kind == FVM_RESOURCE_ARRAY);
    CHECK(answer.object->resource_result.number == 21 && bitmap.preview_revision == revision);
    fvm_value_number(&answer,0);
    glb[size-bin.size()+171] = 0;
    CHECK(fvm_avm2::import_glb_motion(context,&glb[0],size,0,65536,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0 && bitmap.preview_revision == revision);
    glb[size-bin.size()+171] = 63;
    glb[size-bin.size()+36] = 1;
    CHECK(fvm_avm2::import_glb_skin(context,bitmap,&glb[0],size,65536,work,answer) == FVM_OK);
    CHECK(answer.type == FVM_VALUE_NUMBER && answer.number == 0 && bitmap.preview_revision == revision);
    return textured_skin(context,bitmap,json,bin);
}
